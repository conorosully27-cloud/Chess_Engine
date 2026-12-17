# 20+0.2 SPSA of the quadratic history bonus curve (Phase 2 #3c) on top of
# 8.9: HIST_BONUS_QUAD, HIST_BONUS_MUL, HIST_BONUS_SUB, HIST_BONUS_MAX
# (src/search.cpp: hist_bonus). The start values are a quadratic fitted to
# 8.9's linear bonus, so the tune begins at about 8.9's strength.
# 20+0.2 rather than 8+0.08: the quadratic term mostly changes the bonus at
# depth 8 and above, which 8+0.08 rarely reaches.
#
# Windows PowerShell, from engine-2\ in any checkout of the repo:
#   powershell -ExecutionPolicy Bypass -File scripts\tune\laptop-spsa-89-bonus-20s.ps1 [-Workers 16] [-Pairs 5000]
# Each worker plays one pair at a time (2 games, 1 core), so -Workers 16
# uses 16 cores. About 550-600 pairs/h on 16 cores: 5,000 pairs ~ 9 h.
# Interrupted? Run the same command again: it resumes from
# ~\spsa-89-bonus-20s\state.json with the same engine (the branch commit is
# pinned in commit.txt on the first run).
# When it ends, take the average of the last ~1,000 pairs in log.txt and
# SPRT those values against 8.9 at 40+0.4.
param([int]$Workers = 16, [int]$Pairs = 5000)
$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..\..")
$dir = Join-Path $HOME "spsa-89-bonus-20s"
New-Item -ItemType Directory -Force $dir | Out-Null

if (-not $env:FASTCHESS) {
  $fc = Get-ChildItem (Join-Path $HOME "fastchess-bin") -Recurse -Filter fastchess.exe -ErrorAction SilentlyContinue | Select-Object -First 1
  if (-not $fc) { throw "fastchess.exe not found: set `$env:FASTCHESS to its full path" }
  $env:FASTCHESS = $fc.FullName
}
Write-Host "fastchess: $env:FASTCHESS"

# The engine: a tuning build of the bonus-curve branch, in a worktree (your checkout is not touched).
$branch = "phase2-hist-bonus-curve"
$engine = Join-Path $dir "engine2.exe"
$pin = Join-Path $dir "commit.txt"
if (-not (Test-Path $pin)) {
  git fetch origin $branch
  if ($LASTEXITCODE) { throw "git fetch failed" }
  git rev-parse "origin/$branch" | Set-Content -Encoding ascii $pin
}
$commit = (Get-Content $pin).Trim()
$wt = Join-Path $dir "wt"
if (-not (Test-Path $engine)) {
  if (Test-Path $wt) { git worktree remove --force $wt | Out-Null }
  git worktree add --detach --force $wt $commit | Out-Null
  if ($LASTEXITCODE) { throw "git worktree add failed for $commit" }
  $src = Join-Path $wt "engine-2"
  cmake -S $src -B (Join-Path $src "build-tune") -G Ninja -DENGINE_TUNE=ON -DCMAKE_BUILD_TYPE=Release | Out-Null
  if ($LASTEXITCODE) { throw "cmake configure failed" }
  cmake --build (Join-Path $src "build-tune") | Out-Null
  if ($LASTEXITCODE) { throw "build failed" }
  Copy-Item (Join-Path $src "build-tune\engine2.exe") $engine -Force
}
Write-Host "engine: tuning build of $commit, bench (expect 1014938):"
& $engine bench | Select-String "Nodes searched"

$params = "HIST_BONUS_QUAD,HIST_BONUS_MUL,HIST_BONUS_SUB,HIST_BONUS_MAX"
$py = if (Get-Command py -ErrorAction SilentlyContinue) { "py" } else { "python" }
$log = Join-Path $dir "log.txt"
Write-Host "SPSA: $Pairs pairs at 20+0.2, $Workers games at a time; progress in $log (leave this window open)"
# Use the pinned worktree's spsa.py (it knows HIST_BONUS_QUAD's step size).
& $py (Join-Path $wt "engine-2\scripts\tune\spsa.py") --engine $engine --pairs $Pairs --tc 20+0.2 --workers $Workers `
  --params $params --r-end 0.02 --c-scale 2 --report 50 --state (Join-Path $dir "state.json") *>> $log
