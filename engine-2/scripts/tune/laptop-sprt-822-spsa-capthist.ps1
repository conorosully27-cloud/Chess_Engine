# 40+0.4 SPRT [0, 5] on the laptop: 8.22 with the owner's 14 SPSA values
# plus capture-history pruning (CAPT_HIST_PRUNE 3000), against 8.22.
# Windows PowerShell, from engine-2\ on the claude/swarm-counter branch:
#   powershell -ExecutionPolicy Bypass -File scripts\tune\laptop-sprt-822-spsa-capthist.ps1 [-Workers 16]
# Both engines are built from this checkout: the base with every switch of
# this branch off (8.22 exactly, bench 798629), the candidate with the values
# below (bench 712366). It stops if a bench is wrong. Interrupted? -Resume.
param([int]$Workers = 16, [switch]$Resume)
$ErrorActionPreference = "Stop"
$here = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$dir = Join-Path $HOME "sprt-822-spsa-capthist"
$run = Join-Path $dir "run"
$log = Join-Path $dir "sprt.log"
New-Item -ItemType Directory -Force $run | Out-Null

if (-not $env:FASTCHESS) {
  $fc = Get-ChildItem (Join-Path $HOME "fastchess-bin") -Recurse -Filter fastchess.exe -ErrorAction SilentlyContinue | Select-Object -First 1
  if (-not $fc) { throw "fastchess.exe not found: set `$env:FASTCHESS to its full path" }
  $env:FASTCHESS = $fc.FullName
}

if ($Resume) {
  if (-not (Test-Path (Join-Path $run "config.json"))) { throw "nothing to resume in $run" }
  Set-Location $run
  Write-Host "Resuming; log in $log (leave this window open)"
  $ErrorActionPreference = "Continue"  # fastchess's stderr must not stop the script
  & $env:FASTCHESS -config file=config.json *>> $log
  return
}
if (Test-Path (Join-Path $run "config.json")) { throw "a run already exists in $run : use -Resume, or move $dir away to start again" }

function Compile($tag, $on, $bench, $exe) {
  $src = Join-Path $dir "src-$tag"
  if (Test-Path $src) { Remove-Item -Recurse -Force $src }
  New-Item -ItemType Directory $src | Out-Null
  foreach ($item in "CMakeLists.txt", "cmake", "src", "tests", "nets", "third_party") {
    $from = Join-Path $here $item
    if (Test-Path $from) { Copy-Item -Recurse $from $src }
  }
  $search = Join-Path (Join-Path $src "src") "search.cpp"
  $text = Get-Content -Raw $search
  foreach ($name in $on.Keys) {
    $pattern = "TUNE_PARAM\($name, -?\d+,"
    if ($text -notmatch $pattern) { throw "$name not found: wrong branch?" }
    $text = $text -replace $pattern, "TUNE_PARAM($name, $($on[$name]),"
  }
  Set-Content -NoNewline -Encoding ascii $search $text
  $build = Join-Path $src "build"
  cmake -S $src -B $build -G Ninja -DCMAKE_BUILD_TYPE=Release | Out-Null
  if ($LASTEXITCODE) { throw "cmake configure failed in $src" }
  cmake --build $build --target engine2 | Out-Null
  if ($LASTEXITCODE) { throw "build failed in $src" }
  Copy-Item (Join-Path $build "engine2.exe") $exe -Force
  $line = & $exe bench | Select-String "Nodes searched"
  Write-Host "$(Split-Path -Leaf $exe): $line (expect $bench)"
  if ("$line" -notmatch ":\s*$bench\s*$") { throw "wrong bench: not starting" }
}
$base = Join-Path $dir "engine2-8.22.exe"
$cand = Join-Path $dir "spsa-capthist-822.exe"
$off = @{ CAPT_HIST_PRUNE = 0; FUT_IMPROVING = 0 }
$tuned = @{ CAPT_HIST_PRUNE = 3000; FUT_IMPROVING = 0;
  RFP_MARGIN = 82; FUT_BASE = 11; FUT_MARGIN = 88; LMP_SCALE = 65; IMPROVING_RFP = 56;
  SEE_QUIET_MARGIN = 8; SEE_CAPTURE_MARGIN = 69; LMR_BASE = 63; LMR_DIV = 274; LMR_HISTORY = 5450;
  NULL_EVAL_DIV = 63; HIST_PRUNE_MARGIN = 7471; SINGULAR_MARGIN = 13; PROBCUT_MARGIN = 166 }
Compile "base" $off 798629 $base
Compile "cand" $tuned 712366 $cand

$book = Join-Path $dir "openings.epd"
Get-Content (Join-Path $here "scripts/8moves_v3.epd") | Where-Object { $_ -and -not $_.StartsWith("#") } | Set-Content -Encoding ascii $book
Set-Location $run
Write-Host "SPRT starting, $Workers games at a time; log in $log (leave this window open)"
$ErrorActionPreference = "Continue"  # fastchess's stderr must not stop the script
& $env:FASTCHESS -engine "cmd=$cand" name=spsa-capthist-822 -engine "cmd=$base" name=engine2-8.22 `
  -each tc=40+0.4 -openings "file=$book" format=epd order=random `
  -rounds 20000 -repeat -concurrency $Workers -recover `
  -sprt elo0=0 elo1=5 alpha=0.05 beta=0.05 model=logistic `
  -resign movecount=3 score=600 twosided=true -draw movenumber=34 movecount=8 score=20 `
  -pgnout "file=$dir/games.pgn" *>> $log
