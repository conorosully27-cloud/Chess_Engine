"""Turns a bullet checkpoint (scripts/bullet, `train` binary) into an Engine 2
network file (version 3: king buckets, SCReLU, 8 output buckets, fine output
weights), as train.py's export() would write it:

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

--scale F multiplies the output layer before rounding, as export.py --scale
does: diagnose.py --net <reference> --net <this> prints the F that puts the
net on the reference's scale.
"""
import argparse
import struct

import numpy as np

from train import INPUTS, KING_MAPS, QA, QB_FINE

OUTPUT_BUCKETS = 8


def read_raw(path, hidden, king_buckets=None):
    raw = np.fromfile(path, dtype="<f4")
    rest = hidden * INPUTS + hidden + OUTPUT_BUCKETS * 2 * hidden + OUTPUT_BUCKETS
    if king_buckets is None:
        king_buckets, extra = divmod(raw.size - rest, hidden * INPUTS)
        if extra or king_buckets not in KING_MAPS:
            raise SystemExit(f"{path}: {raw.size} floats fit no king-bucket count for --hidden {hidden} "
                             f"(is --hidden right?)")
    sizes = {"l0w": hidden * INPUTS * king_buckets, "l0f": hidden * INPUTS, "l0b": hidden,
             "l1w": OUTPUT_BUCKETS * 2 * hidden, "l1b": OUTPUT_BUCKETS}
    if raw.size != sum(sizes.values()):
        raise SystemExit(f"{path}: {raw.size} floats, expected {sum(sizes.values())} for --hidden {hidden} "
                         f"and {king_buckets} king buckets")
    out, pos = {}, 0
    for name, n in sizes.items():
        out[name] = raw[pos:pos + n]
        pos += n
    return {
        "own": out["l0w"].reshape(INPUTS * king_buckets, hidden),
        "shared": out["l0f"].reshape(INPUTS, hidden),
        "bias": out["l0b"],
        "out_w": out["l1w"].reshape(2 * hidden, OUTPUT_BUCKETS).T,  # (8, 2 x hidden)
        "out_b": out["l1b"],
        "king_buckets": king_buckets,
    }


def write_e2nn(w, path, scale=1.0):
    hidden = w["bias"].size
    kb = w["king_buckets"]
    folded = (w["own"].reshape(kb, INPUTS, hidden) + w["shared"]).reshape(-1, hidden).astype(np.float32)
    ft_w = np.round(folded * np.float32(QA))
    if np.abs(ft_w).max() > 32767 / 33:
        raise SystemExit("first-layer weights too large for the engine's 16-bit sums")
    ft_b = np.round(w["bias"].astype(np.float32) * np.float32(QA))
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
    print(f"{args.out}: {args.hidden} hidden units, {w['king_buckets']} king buckets, 8 output buckets, fine output"
          f"{f', evaluations x{args.scale}' if args.scale != 1.0 else ''}")


if __name__ == "__main__":
    main()
