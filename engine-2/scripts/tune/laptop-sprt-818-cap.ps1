# 40+0.4 SPRT [0, 5] on the laptop: 8.18 with the correction error cap
# (CORR_ERROR_CAP_CP 150) against 8.18. The same test as the cloud run
# (~/matches/cap-818.log there). Windows PowerShell, from engine-2\ on the
# claude/wizardly-bohr-rqa245 branch:
#   powershell -ExecutionPolicy Bypass -File scripts\tune\laptop-sprt-818-cap.ps1 [-Workers 16]
# Both engines are built from this checkout with the cap set to 0 and 150;
# with it at 0 the search is 8.18's exactly (bench 912657). It stops if a bench is wrong.
# Interrupted? Run it again with -Resume.
param([int]$Workers = 16, [switch]$Resume)
$ErrorActionPreference = "Stop"
$here = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$dir = Join-Path $HOME "sprt-818-cap"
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

function Compile($cap, $bench, $exe) {
  $src = Join-Path $dir "src-$cap"
  if (Test-Path $src) { Remove-Item -Recurse -Force $src }
  New-Item -ItemType Directory $src | Out-Null
  foreach ($item in "CMakeLists.txt", "cmake", "src", "tests", "nets", "third_party") {
    $from = Join-Path $here $item
    if (Test-Path $from) { Copy-Item -Recurse $from $src }
  }
  $search = Join-Path (Join-Path $src "src") "search.cpp"
  $text = Get-Content -Raw $search
  $pattern = "TUNE_PARAM\(CORR_ERROR_CAP_CP, \d+,"
  if ($text -notmatch $pattern) { throw "CORR_ERROR_CAP_CP not found: wrong branch?" }
  Set-Content -NoNewline -Encoding ascii $search ($text -replace $pattern, "TUNE_PARAM(CORR_ERROR_CAP_CP, $cap,")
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
$base = Join-Path $dir "engine2-8.18.exe"
$cand = Join-Path $dir "cap-818.exe"
Compile 0 912657 $base
Compile 150 871280 $cand

$book = Join-Path $dir "openings.epd"
Get-Content (Join-Path $here "scripts/8moves_v3.epd") | Where-Object { $_ -and -not $_.StartsWith("#") } | Set-Content -Encoding ascii $book
Set-Location $run
Write-Host "SPRT starting, $Workers games at a time; log in $log (leave this window open)"
$ErrorActionPreference = "Continue"  # fastchess's stderr must not stop the script
& $env:FASTCHESS -engine "cmd=$cand" name=cap-818 -engine "cmd=$base" name=engine2-8.18 `
  -each tc=40+0.4 -openings "file=$book" format=epd order=random `
  -rounds 20000 -repeat -concurrency $Workers -recover `
  -sprt elo0=0 elo1=5 alpha=0.05 beta=0.05 model=logistic `
  -resign movecount=3 score=600 twosided=true -draw movenumber=34 movecount=8 score=20 `
  -pgnout "file=$dir/games.pgn" *>> $log
