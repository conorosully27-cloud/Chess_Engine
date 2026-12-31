# Training Engine 2's network with bullet

[bullet](https://github.com/jw1912/bullet) is the GPU trainer most top
engines use: much faster than `scripts/nnue/train.py` on the same GPU. This
folder holds the pieces that connect it to Engine 2:

| Piece | What | Needs a GPU? |
|---|---|---|
| `src/bin/convert.rs` | our datagen records -> bullet's records, last 1% of each file to a validation file | no |
| `bullet-utils shuffle` | bullet reads data in order, so the training file is shuffled once | no |
| `src/bin/train.rs` | 7.3 / 8.x's recipe on bullet (4 mirrored king buckets, factoriser, bucket decay 1, SCReLU, 8 output buckets, power-2.5 loss, result weight 0.4, cosine LR 1e-3 -> 1e-5) | **yes** (CUDA) |
| `../nnue/bullet_to_e2nn.py` | a checkpoint's `raw.bin` -> an engine network file (fine output, or version 4 from `--arch pairwise`; optional `--scale`) | no |

Checked in the cloud (no GPU there, so not the training itself):
- **convert:** on 200,000 positions, the inputs bullet computes from the
  converted records (both sides, king buckets and mirroring), the scores,
  results and output buckets are identical to `train.py`'s. bullet-utils
  validates and shuffles the files.
- **bullet_to_e2nn.py:** given a known net in `raw.bin`'s layout it writes a
  byte-identical file to `export.py --fine-output`, with and without `--scale`.
- **train.rs:** type-checks against bullet (pinned to commit `d8a6bee`).

**Pairwise (`train --arch pairwise`):** the first layer as above but its
units clipped, not squared; on each side unit i is multiplied by unit
i + hidden/2, and the 2 x 768 products go through 16 and then 32 clipped
units to the output, each layer one set per output bucket. This is the
engine's existing extra-layer path (network file version 4, activation 3,
`src/nnue.cpp`), so the engine needs no change. bullet_to_e2nn.py tells the
two layouts apart by size. Checked in the cloud: a checkpoint in this layout
(8.6's first layer, random extra layers) converts, loads, and the engine's
evaluations match a float forward pass of the same graph to 1.2 cp on
average (max 9) over 197 middlegame positions; search speed about 8.6's.
Warm start from an engine net's first layer only:
`e2nn_to_bullet.py nets/engine-8.6.nnue init-ft.bin --ft-only`, then
`train --arch pairwise --init-from init-ft.bin ...`.

Not in bullet (yet): train.py's moving average of the weights (`--ema`,
about 0.1% validation on CPU tests) and a validation loss (use `diagnose.py`
on exported nets instead). No warm start from a train.py checkpoint yet:
bullet runs start from scratch or resume a bullet checkpoint.

## One-time setup on Windows

1. Install Rust: https://rustup.rs (accept the defaults).
2. Install the NVIDIA CUDA Toolkit (12.x or newer):
   https://developer.nvidia.com/cuda-downloads. It sets `CUDA_PATH`; check
   with `echo $env:CUDA_PATH` in a new PowerShell.
3. Build, from `engine-2\scripts\bullet` (the first build downloads bullet
   and takes a few minutes):
   ```
   cargo build -r --bin convert
   cargo build -r --features cuda --bin train
   cargo install --git https://github.com/jw1912/bullet --rev d8a6bee bullet-utils
   ```

## A run

All from `engine-2\scripts\bullet`. Paths are examples.

1. **Convert** every data file into one training file and one validation file
   (32 bytes a position, so 5B positions is 160 GB; keep the originals):
   ```
   .\target\release\convert.exe D:\bullet\train.bin D:\bullet\val.bin (Get-ChildItem C:\Users\conor\nnue-data\Training\*.bin).FullName
   ```
2. **Shuffle** it (uses temporary files about the size of the input):
   ```
   bullet-utils shuffle --input D:\bullet\train.bin --output D:\bullet\train-shuffled.bin --mem-used-mb 8192
   ```
3. **Train.** Length is counted in superbatches of 100M positions, not in
   epochs: v15 (7.3) saw about 13B positions in all, so 130 superbatches is
   the same amount of training whatever the data size.
   ```
   .\target\release\train.exe --data D:\bullet\train-shuffled.bin --out D:\bullet\run1 --hidden 1536 --superbatches 130
   ```
   A checkpoint is saved every 10 superbatches (`--save-rate`) as
   `D:\bullet\run1\e2-<N>`. To continue after a stop:
   `--resume D:\bullet\run1\e2-<N>` with the same other options.
4. **Export** the final checkpoint, check its scale against the current
   release, and re-export on that scale (as for 7.3 and 8.x):
   ```
   cd ..\..
   python scripts/nnue/bullet_to_e2nn.py D:\bullet\run1\e2-130\raw.bin nets\candidate.nnue --hidden 1536
   python scripts/nnue/diagnose.py <some data>.bin --net nets/engine-8.3.nnue --net nets/candidate.nnue
   python scripts/nnue/bullet_to_e2nn.py D:\bullet\run1\e2-130\raw.bin nets\candidate.nnue --hidden 1536 --scale <F>
   ```
5. Build the engine with it (`-DENGINE_NET=nets/candidate.nnue`) and SPRT it
   against the release.

**First run to do:** a short one (`--superbatches 2 --save-rate 1`) to see
the speed (bullet prints positions per second) and that the exported net
loads (`build\engine2.exe bench`, and diagnose.py shows a sane scale).
