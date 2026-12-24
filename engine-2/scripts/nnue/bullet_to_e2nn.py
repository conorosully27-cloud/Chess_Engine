"""Turns a bullet checkpoint (scripts/bullet, `train` binary) into an Engine 2
network file (version 3: king buckets, SCReLU, 8 output buckets, fine output
weights, as train.py's export() would write it; or version 4 from a
`train --arch pairwise` run):

    python scripts/nnue/bullet_to_e2nn.py <out>/e2-<N>/raw.bin out.nnue --hidden 1536 [--scale F]

raw.bin holds bullet's float weights in the order of the save format in
scripts/bullet/src/bin/train.rs, each matrix column-major:
    l0w  hidden x (768 x K)   the buckets' own first-layer weights (K = 4 or 8,
                              found from the file size, or --king-buckets)
    l0f  hidden x 768         the shared (factoriser) weights
    l0b  hidden
    l1w  8 x (2 x hidden)     output weights, side to move's units first
    l1b  8
Column-major means l0w is stored input by input (768 x 4 rows of hidden
numbers), which is the engine's layout already, and l1w input by input,
which is transposed here.

A `--arch pairwise` run has, after l0b, in place of l1w and l1b:
    p1w  (8 x 16) x hidden    first extra layer (inputs: hidden / 2 products
                              of each side, side to move first)
    p1b  8 x 16
    p2w  (8 x 32) x 16, p2b  8 x 32
    p3w  8 x 32, p3b  8
each layer's outputs bucket by bucket (rows b x size .. b x size + size - 1
are output bucket b's). Which of the two a file holds is found from its
size. Written as network file version 4 with activation 3 (train.py's
export_layers with --pairwise): the first extra layer's weights x256 in
16 bits, its bias in the engine's units, the rest as floats.

--scale F multiplies the output layer before rounding, as export.py --scale
does: diagnose.py --net <reference> --net <this> prints the F that puts the
net on the reference's scale.
"""
import argparse
import struct

import numpy as np

from train import INPUTS, KING_MAPS, L1_IN, L1_Q, QA, QB_FINE

OUTPUT_BUCKETS = 8
L1, L2 = 16, 32  # the engine's extra-layer sizes (src/nnue.cpp)


def head_sizes(hidden, pairwise):
    """The weights after the first layer, as train.rs saves them."""
    if pairwise:
        b = OUTPUT_BUCKETS
        return {"p1w": b * L1 * hidden, "p1b": b * L1, "p2w": b * L2 * L1, "p2b": b * L2, "p3w": b * L2, "p3b": b}
    return {"l1w": OUTPUT_BUCKETS * 2 * hidden, "l1b": OUTPUT_BUCKETS}


def read_raw(path, hidden, king_buckets=None):
    raw = np.fromfile(path, dtype="<f4")
    # The layout: plain or pairwise, and the king buckets, from the size.
    fits = []
    for pairwise in (False, True):
        rest = hidden * INPUTS + hidden + sum(head_sizes(hidden, pairwise).values())
        kb, extra = divmod(raw.size - rest, hidden * INPUTS)
        if not extra and kb in KING_MAPS and kb > 1 and (king_buckets is None or kb == king_buckets):
            fits.append((pairwise, kb))
    if len(fits) != 1:
        raise SystemExit(f"{path}: {raw.size} floats fit no layout for --hidden {hidden}"
                         f"{f' and {king_buckets} king buckets' if king_buckets else ''} (is --hidden right?)")
    pairwise, king_buckets = fits[0]
    sizes = {"l0w": hidden * INPUTS * king_buckets, "l0f": hidden * INPUTS, "l0b": hidden,
             **head_sizes(hidden, pairwise)}
    out, pos = {}, 0
    for name, n in sizes.items():
        out[name] = raw[pos:pos + n]
        pos += n
    w = {
        "own": out["l0w"].reshape(INPUTS * king_buckets, hidden),
        "shared": out["l0f"].reshape(INPUTS, hidden),
        "bias": out["l0b"],
        "king_buckets": king_buckets,
        "pairwise": pairwise,
    }
    if pairwise:
        b = OUTPUT_BUCKETS
        # Column-major (rows x inputs): input by input; row r is bucket r // size.
        w["w1"] = out["p1w"].reshape(hidden, b, L1).transpose(1, 2, 0)  # (8, 16, hidden)
        w["b1"] = out["p1b"].reshape(b, L1)
        w["w2"] = out["p2w"].reshape(L1, b, L2).transpose(1, 2, 0)      # (8, 32, 16)
        w["b2"] = out["p2b"].reshape(b, L2)
        w["w3"] = out["p3w"].reshape(L2, b).T                           # (8, 32)
        w["b3"] = out["p3b"]
    else:
        w["out_w"] = out["l1w"].reshape(2 * hidden, OUTPUT_BUCKETS).T   # (8, 2 x hidden)
        w["out_b"] = out["l1b"]
    return w


def first_layer(w):
    hidden = w["bias"].size
    kb = w["king_buckets"]
    folded = (w["own"].reshape(kb, INPUTS, hidden) + w["shared"]).reshape(-1, hidden).astype(np.float32)
    ft_w = np.round(folded * np.float32(QA))
    if np.abs(ft_w).max() > 32767 / 33:
        raise SystemExit("first-layer weights too large for the engine's 16-bit sums")
    ft_b = np.round(w["bias"].astype(np.float32) * np.float32(QA))
    return ft_w, ft_b


def write_e2nn_pairwise(w, path, scale=1.0):
    """Version 4, activation 3 (train.py's export_layers with --pairwise)."""
    hidden = w["bias"].size
    kb = w["king_buckets"]
    ft_w, ft_b = first_layer(w)
    w1 = np.round(w["w1"].astype(np.float64) * L1_Q)
    if np.abs(w1).max() > 253:
        raise SystemExit("first extra layer's weights past the engine's limit (253 / 256)")
    b1 = np.round(w["b1"].astype(np.float64) * L1_IN * L1_Q)
    f32 = lambda a: np.ascontiguousarray(a, dtype="<f4").tobytes()
    with open(path, "wb") as f:
        # version 4, hidden, activation 3 (pairwise), output buckets, king buckets, mirror
        f.write(b"E2NN" + struct.pack("<IIIIII", 4, hidden, 3, OUTPUT_BUCKETS, kb, 1))
        f.write(bytes(KING_MAPS[kb]))
        f.write(struct.pack("<II", L1, L2))
        f.write(ft_w.astype("<i2").tobytes())
        f.write(ft_b.astype("<i2").tobytes())
        f.write(w1.astype("<i2").tobytes())
        f.write(b1.astype("<i4").tobytes())
        f.write(f32(w["w2"]))
        f.write(f32(w["b2"]))
        # The output in units of SCALE centipawns, as bullet's eval_scale 400.
        f.write(f32(w["w3"].astype(np.float64) * scale))
        f.write(f32(w["b3"].astype(np.float64) * scale))


def write_e2nn(w, path, scale=1.0):
    if w["pairwise"]:
        return write_e2nn_pairwise(w, path, scale)
    hidden = w["bias"].size
    kb = w["king_buckets"]
    ft_w, ft_b = first_layer(w)
    out_w = np.round((w["out_w"].astype(np.float32) * np.float32(scale)) * np.float32(QB_FINE))
    if np.abs(out_w).max() > 32767:
        raise SystemExit("output weights too large for 16 bits")
    out_b = np.round(w["out_b"].astype(np.float64) * scale * QA * QB_FINE)
    with open(path, "wb") as f:
        # version 3, hidden, activation 2 (SCReLU, fine output), output buckets, king buckets, mirror
        f.write(b"E2NN" + struct.pack("<IIIIII", 3, hidden, 2, OUTPUT_BUCKETS, kb, 1))
        f.write(bytes(KING_MAPS[kb]))
        f.write(ft_w.astype("<i2").tobytes())
        f.write(ft_b.astype("<i2").tobytes())
        f.write(out_w.astype("<i2").tobytes())
        f.write(out_b.astype("<i4").tobytes())


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("raw", help="a bullet checkpoint's raw.bin")
    ap.add_argument("out", help="the engine network file to write")
    ap.add_argument("--hidden", type=int, default=1536)
    ap.add_argument("--scale", type=float, default=1.0, metavar="F", help="multiply every evaluation by F")
    ap.add_argument("--king-buckets", type=int, choices=sorted(KING_MAPS), help="default: from the file size")
    args = ap.parse_args()
    w = read_raw(args.raw, args.hidden, args.king_buckets)
    write_e2nn(w, args.out, args.scale)
    head = "pairwise -> 16 -> 32 -> 1 (version 4)" if w["pairwise"] else "fine output"
    print(f"{args.out}: {args.hidden} hidden units, {w['king_buckets']} king buckets, 8 output buckets, {head}"
          f"{f', evaluations x{args.scale}' if args.scale != 1.0 else ''}")


if __name__ == "__main__":
    main()
