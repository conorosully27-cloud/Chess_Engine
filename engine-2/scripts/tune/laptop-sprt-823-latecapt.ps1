# 40+0.4 SPRT [0, 5] on the laptop: late-capture reductions (LATE_CAPT_LMR 3)
# on 8.23, against 8.23. Shows fastchess live in this window and keeps a log.
# Windows PowerShell, from engine-2\ on the claude/swarm-tm-corr branch:
#   powershell -ExecutionPolicy Bypass -File scripts\tune\laptop-sprt-823-latecapt.ps1 [-Workers 16]
# Both engines are built from this checkout: the base with LATE_CAPT_LMR 0
# (8.23 exactly, bench 747093), the candidate with LATE_CAPT_LMR 3 (bench
# 725162). It stops if a bench is wrong. Interrupted? Run again with -Resume.
param([int]$Workers = 16, [switch]$Resume)
$ErrorActionPreference = "Stop"
$here = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$dir = Join-Path $HOME "sprt-823-latecapt"
$run = Join-Path $dir "run"
$log = Join-Path $dir "sprt.log"
New-Item -ItemType Directory -Force $run | Out-Null

if (-not $env:FASTCHESS) {
  $fc = Get-ChildItem (Join-Path $HOME "fastchess-bin") -Recurse -Filter fastchess.exe -ErrorAction SilentlyContinue | Select-Object -First 1
  if (-not $fc) { $fc = Get-Command fastchess.exe -ErrorAction SilentlyContinue | ForEach-Object { Get-Item $_.Source } }
  if (-not $fc) { throw "fastchess.exe not found: set `$env:FASTCHESS to its full path" }
  $env:FASTCHESS = $fc.FullName
}

# Runs fastchess, printing each line here as it comes and appending it to the log.
function Watch($fcArgs) {
  $ErrorActionPreference = "Continue"  # fastchess's stderr must not stop the script
  & $env:FASTCHESS @fcArgs 2>&1 | ForEach-Object {
    $line = "$_"
    Write-Host $line
    Add-Content -Encoding ascii $log $line
  }
}

if ($Resume) {
  if (-not (Test-Path (Join-Path $run "config.json"))) { throw "nothing to resume in $run" }
  Set-Location $run
  Write-Host "Resuming; also logged to $log (leave this window open)"
  Watch @("-config", "file=config.json")
  return
}
if (Test-Path (Join-Path $run "config.json")) { throw "a run already exists in $run : use -Resume, or move $dir away to start again" }

function Compile($tag, $value, $bench, $exe) {
  $src = Join-Path $dir "src-$tag"
  if (Test-Path $src) { Remove-Item -Recurse -Force $src }
  New-Item -ItemType Directory $src | Out-Null
  foreach ($item in "CMakeLists.txt", "cmake", "src", "tests", "nets", "third_party") {
    $from = Join-Path $here $item
    if (Test-Path $from) { Copy-Item -Recurse $from $src }
  }
  $search = Join-Path (Join-Path $src "src") "search.cpp"
  $text = Get-Content -Raw $search
  $pattern = "TUNE_PARAM\(LATE_CAPT_LMR, -?\d+,"
  if ($text -notmatch $pattern) { throw "LATE_CAPT_LMR not found: wrong branch?" }
  $text = $text -replace $pattern, "TUNE_PARAM(LATE_CAPT_LMR, $value,"
  Set-Content -NoNewline -Encoding ascii $search $text
  $build = Join-Path $src "build"
  Write-Host "Building $tag..."
  cmake -S $src -B $build -G Ninja -DCMAKE_BUILD_TYPE=Release | Out-Null
  if ($LASTEXITCODE) { throw "cmake configure failed in $src" }
  cmake --build $build --target engine2 | Out-Null
  if ($LASTEXITCODE) { throw "build failed in $src" }
  Copy-Item (Join-Path $build "engine2.exe") $exe -Force
  $line = & $exe bench | Select-String "Nodes searched"
  Write-Host "$(Split-Path -Leaf $exe): $line (expect $bench)"
  if ("$line" -notmatch ":\s*$bench\s*$") { throw "wrong bench: not starting" }
}
$base = Join-Path $dir "engine2-8.23.exe"
$cand = Join-Path $dir "latecapt-823.exe"
Compile "base" 0 747093 $base
Compile "cand" 3 725162 $cand

$book = Join-Path $dir "openings.epd"
Get-Content (Join-Path $here "scripts/8moves_v3.epd") | Where-Object { $_ -and -not $_.StartsWith("#") } | Set-Content -Encoding ascii $book
Set-Location $run
Write-Host "SPRT starting, $Workers games at a time; also logged to $log (leave this window open)"
Watch @(
  "-engine", "cmd=$cand", "name=latecapt-823",
  "-engine", "cmd=$base", "name=engine2-8.23",
  "-each", "tc=40+0.4",
  "-openings", "file=$book", "format=epd", "order=random",
  "-rounds", "20000", "-repeat", "-concurrency", "$Workers", "-recover",
  "-sprt", "elo0=0", "elo1=5", "alpha=0.05", "beta=0.05", "model=logistic",
  "-resign", "movecount=3", "score=600", "twosided=true",
  "-draw", "movenumber=34", "movecount=8", "score=20",
  "-autosaveinterval", "10",
  "-pgnout", "file=$dir/games.pgn")
