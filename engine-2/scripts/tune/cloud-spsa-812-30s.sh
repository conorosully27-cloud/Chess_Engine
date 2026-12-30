#!/usr/bin/env bash
# 30+0.3 SPSA of 14 pruning and extension values on 8.12 (cloud, 4 cores).
# Run from engine-2/: scripts/tune/cloud-spsa-812-30s.sh [workers]
# Interrupted? Run it again: it resumes from ~/spsa-812-30s/state.json.
set -e
cd "$(dirname "$0")/../.."
WORKERS=${1:-4}
DIR=~/spsa-812-30s
mkdir -p "$DIR"
if [ ! -x "$DIR/engine2" ]; then
  cmake -S . -B build-tune -DENGINE_TUNE=ON -DCMAKE_BUILD_TYPE=Release >/dev/null
  cmake --build build-tune -j --target engine2 >/dev/null
  cp build-tune/engine2 "$DIR/engine2"
fi
echo bench | "$DIR/engine2" | grep "Nodes searched"   # expect 882458
exec python3 scripts/tune/spsa.py --engine "$DIR/engine2" --pairs 6000 --tc 30+0.3 --workers "$WORKERS" \
  --params RFP_MARGIN,IMPROVING_RFP,FUT_BASE,FUT_MARGIN,LMP_SCALE,SEE_QUIET_MARGIN,SEE_CAPTURE_MARGIN,PROBCUT_MARGIN,NULL_EVAL_DIV,SINGULAR_MARGIN,DOUBLE_EXT_MARGIN,CAP_FUT_BASE,CAP_FUT_MARGIN,TRIPLE_EXT_MARGIN \
  --r-end 0.005 --c-scale 2 --report 20 \
  --state "$DIR/state.json" >> "$DIR/log.txt" 2>&1 < /dev/null
