# Two 40+0.4 SPRTs [0, 5] at once on the laptop, splitting the 20+0.2 SPSA's
# 13 values (average of its last 1,000 pairs) to find which part lost:
#   lmr:  LMR_BASE, LMR_DIV, LMR_HISTORY only           (bench 1098645)
#   rest: the other 10 (pruning margins, extensions)    (bench 1001913)
# each against 7.6 (bench 1213141), 6 games at a time each. Windows
# PowerShell, from engine-2\ on the claude/clever-hamilton-9d52iy branch:
#   powershell -ExecutionPolicy Bypass -File scripts\tune\laptop-sprt-76-split.ps1 [-Workers 6]
# Both matches run in the background; this window can be closed once they start.
# Scores: ~\sprt-76-split\lmr.log and ~\sprt-76-split\rest.log.
# Interrupted? cd ~\sprt-76-split\run-lmr (or run-rest), then
#   fastchess -config file=config.json
param([int]$Workers = 6)
$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..\..")
$here = (Get-Location).Path
$dir = Join-Path $HOME "sprt-76-split"
New-Item -ItemType Directory -Force $dir | Out-Null

if (-not $env:FASTCHESS) {
  $fc = Get-ChildItem (Join-Path $HOME "fastchess-bin") -Recurse -Filter fastchess.exe -ErrorAction SilentlyContinue | Select-Object -First 1
  if (-not $fc) { throw "fastchess.exe not found: set `$env:FASTCHESS to its full path" }
  $env:FASTCHESS = $fc.FullName
}

$sets = [ordered]@{
  lmr  = [ordered]@{ LMR_BASE = 126; LMR_DIV = 339; LMR_HISTORY = 6446 }
  rest = [ordered]@{ RFP_MARGIN = 61; FUT_MARGIN = 80; LMP_SCALE = 79; SEE_CAPTURE_MARGIN = 80;
                     NULL_EVAL_DIV = 22; HIST_PRUNE_MARGIN = 4916; SINGULAR_MARGIN = 12;
                     DOUBLE_EXT_MARGIN = 11; PROBCUT_MARGIN = 139; RESEARCH_DEEPER_CP = 46 }
}
$expect = @{ base = 1213141; lmr = 1098645; rest = 1001913 }

$pin = Join-Path $HOME "spsa-76-20s\commit.txt"
if (Test-Path $pin) { $commit = (Get-Content $pin).Trim() }
else { git fetch origin main; $commit = (git rev-parse origin/main).Trim() }
Write-Host "7.6 commit: $commit"
$net = (Resolve-Path "nets\engine-7.3.nnue").Path

function New-Tree($name) {
  $wt = Join-Path $dir $name
  if (Test-Path $wt) { git worktree remove --force $wt | Out-Null }
  git worktree add --detach --force $wt $commit | Out-Null
  if ($LASTEXITCODE) { throw "git worktree add failed for $commit" }
  return $wt
}
function Compile($wt, $exe) {
  $src = Join-Path $wt "engine-2"
  cmake -S $src -B (Join-Path $src "build") -G Ninja "-DENGINE_NET=$net" -DCMAKE_BUILD_TYPE=Release | Out-Null
  if ($LASTEXITCODE) { throw "cmake configure failed in $src" }
  cmake --build (Join-Path $src "build") | Out-Null
  if ($LASTEXITCODE) { throw "build failed in $src" }
  Copy-Item (Join-Path $src "build\engine2.exe") $exe -Force
}
function Bench($exe, $want, $label) {
  $line = & $exe bench | Select-String "Nodes searched"
  $got = [int](($line -split ":")[1].Trim())
  Write-Host "$label bench $got (expect $want)"
  if ($got -ne $want) { throw "$label bench is $got, expected ${want} - stopping" }
}

$base = Join-Path $dir "engine2-7.6.exe"
Compile (New-Tree "wt-base") $base
Bench $base $expect.base "7.6"
$exes = @{}
foreach ($name in $sets.Keys) {
  $wt = New-Tree "wt-$name"
  $search = Join-Path $wt "engine-2\src\search.cpp"
  $text = Get-Content -Raw $search
  foreach ($n in $sets[$name].Keys) {
    if ($text -notmatch "TUNE_PARAM\($n, -?\d+,") { throw "could not find $n" }
    $text = $text -replace "TUNE_PARAM\($n, -?\d+,", "TUNE_PARAM($n, $($sets[$name][$n]),"
  }
  Set-Content -NoNewline -Encoding ascii $search $text
  $exe = Join-Path $dir "engine2-7.6-$name.exe"
  Compile $wt $exe
  Bench $exe $expect[$name] $name
  $exes[$name] = $exe
}

$book = Join-Path $dir "openings.epd"
Get-Content (Join-Path $here "scripts\8moves_v3.epd") | Where-Object { $_ -and -not $_.StartsWith("#") } | Set-Content -Encoding ascii $book

foreach ($name in $sets.Keys) {
  $run = Join-Path $dir "run-$name"
  New-Item -ItemType Directory -Force $run | Out-Null
  $fcArgs = @("-engine", "cmd=$($exes[$name])", "name=engine2-7.6-$name",
            "-engine", "cmd=$base", "name=engine2-7.6",
            "-each", "tc=40+0.4", "-openings", "file=$book", "format=epd", "order=random",
            "-rounds", "10000", "-repeat", "-concurrency", "$Workers", "-recover",
            "-sprt", "elo0=0", "elo1=5", "alpha=0.05", "beta=0.05", "model=logistic",
            "-resign", "movecount=3", "score=600", "twosided=true",
            "-draw", "movenumber=34", "movecount=8", "score=20",
            "-pgnout", "file=$dir\$name.pgn")
  Start-Process -FilePath $env:FASTCHESS -ArgumentList $fcArgs -WorkingDirectory $run -WindowStyle Hidden `
    -RedirectStandardOutput (Join-Path $dir "$name.log") -RedirectStandardError (Join-Path $dir "$name.err")
  Write-Host "started $name ($Workers games at a time): $dir\$name.log"
}
Write-Host "Both SPRTs running in the background. To stop them: Get-Process fastchess | Stop-Process"
