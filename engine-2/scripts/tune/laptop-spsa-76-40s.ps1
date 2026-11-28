# 40+0.4 SPSA of 14 fresh values on 7.6 (main): history-update sizes and
# gravities, capture-LMR, aspiration, quiet SEE, improving-RFP and futility
# base. None of these were in the 20s tune. Windows PowerShell, from
# engine-2\ on the claude/clever-hamilton-9d52iy branch:
#   powershell -ExecutionPolicy Bypass -File scripts\tune\laptop-spsa-76-40s.ps1 [-Workers 14] [-Pairs 5000]
# Stop the two split SPRTs first, or lower -Workers. Interrupted? Run the same
# command again: it resumes from ~\spsa-76-40s\state.json with the same engine
# (the 7.6 commit is pinned in commit.txt on the first run).
# When it ends, test the average of the last 1,000 pairs (log.txt).
param([int]$Workers = 12, [int]$Pairs = 6000)
$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..\..")
$dir = Join-Path $HOME "spsa-76-40s"
New-Item -ItemType Directory -Force $dir | Out-Null

if (-not $env:FASTCHESS) {
  $fc = Get-ChildItem (Join-Path $HOME "fastchess-bin") -Recurse -Filter fastchess.exe -ErrorAction SilentlyContinue | Select-Object -First 1
  if (-not $fc) { throw "fastchess.exe not found: set `$env:FASTCHESS to its full path" }
  $env:FASTCHESS = $fc.FullName
}
Write-Host "fastchess: $env:FASTCHESS"

# The engine: a tuning build of 7.6, in a worktree (your checkout is not touched).
$engine = Join-Path $dir "engine2.exe"
$pin = Join-Path $dir "commit.txt"
if (-not (Test-Path $pin)) {
  git fetch origin main
  if ($LASTEXITCODE) { throw "git fetch failed" }
  git rev-parse origin/main | Set-Content -Encoding ascii $pin
}
$commit = (Get-Content $pin).Trim()
if (-not (Test-Path $engine)) {
  $wt = Join-Path $dir "wt"
  if (Test-Path $wt) { git worktree remove --force $wt | Out-Null }
  git worktree add --detach --force $wt $commit | Out-Null
  if ($LASTEXITCODE) { throw "git worktree add failed for $commit" }
  $src = Join-Path $wt "engine-2"
  $net = (Resolve-Path "nets\engine-7.3.nnue").Path
  cmake -S $src -B (Join-Path $src "build-tune") -G Ninja -DENGINE_TUNE=ON "-DENGINE_NET=$net" -DCMAKE_BUILD_TYPE=Release | Out-Null
  if ($LASTEXITCODE) { throw "cmake configure failed" }
  cmake --build (Join-Path $src "build-tune") | Out-Null
  if ($LASTEXITCODE) { throw "build failed" }
  Copy-Item (Join-Path $src "build-tune\engine2.exe") $engine -Force
}
Write-Host "engine: 7.6 tuning build of $commit, bench (expect 1213141):"
& $engine bench | Select-String "Nodes searched"

$params = "HIST_BONUS_MUL,HIST_BONUS_SUB,HIST_BONUS_MAX,HIST_GRAVITY,CONT_HIST_GRAVITY,CAPT_HIST_GRAVITY," +
          "CAPT_LMR_BASE,CAPT_LMR_HISTORY,ASP_DELTA,SEE_QUIET_MARGIN,IMPROVING_RFP,FUT_BASE,LMP_BASE,NULL_DEEP_DIV"
$py = if (Get-Command py -ErrorAction SilentlyContinue) { "py" } else { "python" }
$log = Join-Path $dir "log.txt"
Write-Host "SPSA: $Pairs pairs at 40+0.4, $Workers games at a time; progress in $log (leave this window open)"
& $py scripts\tune\spsa.py --engine $engine --pairs $Pairs --tc 40+0.4 --workers $Workers `
  --params $params --r-end 0.02 --c-scale 2 --state (Join-Path $dir "state.json") *>> $log
