"""Turns an engine network file into starting weights for a bullet run
(scripts/bullet `train --init-from`), the reverse of bullet_to_e2nn.py:

    python scripts/nnue/e2nn_to_bullet.py nets/engine-8.3.nnue init.bin [--king-buckets 8]

Takes version-3 files with fine output (SCReLU, x1024 output weights), as
8.x's are. The weights are the file's, put back to floats (first layer /255,
output layer /1024), so the warm-started run begins exactly where the
engine's net is.

The file has each bucket's first layer folded (own + shared, as the engine
adds them); here they are split again: the shared (factoriser) weights are
the mean over the buckets and each bucket keeps its difference from that
mean, which bucket decay then treats like a trained run's own weights.

--king-buckets 8 from a 4-bucket net starts each of the 8 buckets as the
4-bucket net's bucket for the same king squares (train.py's KING_MAPS), so
the new net begins as the old one and the buckets then learn apart.

--ft-only writes the first layer alone (l0w, l0f, l0b): the start for a
`train --arch pairwise` run, whose layers after the first are new.

Output: bullet's weights.bin format (per weight: its name, a newline, the
count as a little-endian u64, then the f32 values), with the layouts
bullet_to_e2nn.py reads from raw.bin.
"""
import argparse
import struct

import numpy as np

from train import INPUTS, KING_MAPS, QA, QB_FINE

OUTPUT_BUCKETS = 8
# train.rs's AdamW clips (OWN_CLIP, SHARED_CLIP)
OWN_CLIP, SHARED_CLIP = 1.9, 1.98


def read_e2nn(path):
    b = open(path, "rb").read()
    magic, version, hidden, activation, buckets, kb, mirror = struct.unpack_from("<4sIIIIII", b, 0)
    if magic != b"E2NN" or version != 3 or activation != 2 or buckets != OUTPUT_BUCKETS or not mirror:
        raise SystemExit(f"{path}: needs a version-3 network with fine output, 8 output buckets and mirroring "
                         f"(got version {version}, activation {activation}, {buckets} output buckets)")
    king_map = list(b[28:92])
    if king_map != KING_MAPS.get(kb):
        raise SystemExit(f"{path}: king map differs from train.py's KING_MAPS[{kb}]")
    pos = 92
    rows = INPUTS * kb
    ft = np.frombuffer(b, "<i2", rows * hidden, pos).reshape(kb, INPUTS, hidden).astype(np.float64) / QA
    pos += rows * hidden * 2
    fb = np.frombuffer(b, "<i2", hidden, pos).astype(np.float64) / QA
    pos += hidden * 2
    ow = np.frombuffer(b, "<i2", buckets * 2 * hidden, pos).reshape(buckets, 2 * hidden).astype(np.float64) / QB_FINE
    pos += buckets * 2 * hidden * 2
    ob = np.frombuffer(b, "<i4", buckets, pos).astype(np.float64) / (QA * QB_FINE)
    if pos + buckets * 4 != len(b):
        raise SystemExit(f"{path}: unexpected file size")
    return hidden, kb, ft, fb, ow, ob


def expand(ft, kb_from, kb_to):
    """Each new bucket takes the old bucket that covers the same king squares."""
    if kb_to == kb_from:
        return ft
    old, new = KING_MAPS[kb_from], KING_MAPS[kb_to]
    parent = []
    for bucket in range(kb_to):
        owners = {old[sq] for sq in range(64) if new[sq] == bucket}
        if len(owners) != 1:
            raise SystemExit(f"{kb_to} king buckets do not each sit inside one of the {kb_from}")
        parent.append(owners.pop())
    return ft[parent]


def write_weights(path, named):
    with open(path, "wb") as f:
        for name, values in named:
            values = np.ascontiguousarray(values, dtype="<f4").ravel()
            f.write(name.encode("ascii") + b"\n" + struct.pack("<Q", values.size))
            f.write(values.tobytes())


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("net", help="an engine network file (e.g. nets/engine-8.3.nnue)")
    ap.add_argument("out", help="the weights file for train --init-from")
    ap.add_argument("--king-buckets", type=int, choices=sorted(k for k in KING_MAPS if k > 1),
                    help="king buckets of the new run (default: the net's)")
    ap.add_argument("--ft-only", action="store_true",
                    help="only the first layer (for train --arch pairwise, which starts its other layers fresh)")
    args = ap.parse_args()

    hidden, kb, ft, fb, ow, ob = read_e2nn(args.net)
    kb_to = args.king_buckets or kb
    ft = expand(ft, kb, kb_to)
    # A trained net's shared weights sit at the trainer's clip, and rounding
    # can put their mean a hair past it: the excess goes to the own weights,
    # so every sum is kept exactly.
    shared = np.clip(ft.mean(axis=0), -SHARED_CLIP, SHARED_CLIP)
    own = ft - shared
    clipped = (np.abs(own) > OWN_CLIP).sum()
    if clipped:
        print(f"note: {clipped} own weights are beyond the trainer's clip and will be clipped on the first step")
    named = [
        ("l0w", own.reshape(INPUTS * kb_to, hidden)),  # column-major (hidden x rows): input by input
        ("l0f", shared),
        ("l0b", fb),
    ]
    if not args.ft_only:
        named += [
            ("l1w", ow.T),                              # column-major (8 x 2 hidden): input by input
            ("l1b", ob),
        ]
    write_weights(args.out, named)
    print(f"{args.out}: {hidden} hidden units, {kb_to} king buckets (from {kb}), "
          f"own weights up to {np.abs(own).max():.2f}, shared up to {np.abs(shared).max():.2f}")


if __name__ == "__main__":
    main()
