# Run v16-1536: 7.3's recipe (run v15) with 1536 hidden units instead of
# 1024, on the same data, so the hidden size is the only difference.
#
# On the laptop, from engine-2 (after `git pull`):
#   powershell -ExecutionPolicy Bypass -File scripts/nnue/run_1536.ps1
#
# 1. Trains 20 epochs (resumable: run the same command again after a stop;
#    it continues from the last finished epoch). Everything the trainer
#    prints also goes to <Out>/train.log, which a Remote Control session can
#    read while you are out.
# 2. Measures the finished net's scale against 7.3's (diagnose.py) and
#    re-exports it on 7.3's scale with fine output, as 7.3 itself was, so an
#    SPRT tests the network and not a shift in the search's margins.
# 3. Builds an engine with 1536 units and that net built in (build-1536),
#    and runs bench. A 1536 build loads only 1536-unit nets, so the SPRT
#    opponent is a normal build (8.0 = 7.3's net):
#      build-1536\engine2.exe  vs  build\engine2.exe
#
# Expect about 1.5x the time per epoch of v15 (roughly 26 h for 20 epochs
# at v15's speed) and about 0.75x the nodes/s in play: the bigger net has
# to evaluate better by more than that costs. Test the final epoch only:
# v15's epochs 5-15 were all at or below 7.2, the gain came at the end.
param(
  [string]$Data = "C:/Users/conor/nnue-data/Training/*.bin",
  [string]$Out = "C:/Users/conor/nnue-nets/v16-1536",
  [int]$Epochs = 20,
  [switch]$SkipTraining
)

$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$engine2 = (Resolve-Path (Join-Path $here "../..")).Path
New-Item -ItemType Directory -Force -Path $Out | Out-Null
$log = Join-Path $Out "train.log"
$checkpoint = Join-Path $Out "checkpoint.pt"
$net = Join-Path $Out "net-$Epochs.nnue"
$inv = [Globalization.CultureInfo]::InvariantCulture

# Native programs' stderr must not stop the script (Windows PowerShell
# turns redirected stderr lines into errors).
$ErrorActionPreference = "Continue"

function Fail($message) {
  Write-Host "ERROR: $message" -ForegroundColor Red
  exit 1
}

# --- 1. Train ---------------------------------------------------------------
if (-not $SkipTraining) {
  $trainArgs = @(
    $Data, "--out", $Out, "--epochs", "$Epochs",
    "--hidden", "1536",
    "--wdl", "0.4", "--screlu", "--output-buckets", "8",
    "--lr-end", "0.01", "--ema", "0.25", "--fine-output",
    "--king-buckets", "4", "--factorize", "--bucket-decay", "1",
    "--loss-power", "2.5"
  )
  if (Test-Path $checkpoint) {
    Write-Host "Resuming from $checkpoint"
    $trainArgs += @("--resume", $checkpoint)
  }
  "=== $(Get-Date -Format s) train.py $($trainArgs -join ' ')" | Out-File -FilePath $log -Append -Encoding utf8
  python -u (Join-Path $here "train.py") @trainArgs 2>&1 | ForEach-Object { "$_" } | Tee-Object -FilePath $log -Append
  if ($LASTEXITCODE -ne 0) { Fail "training stopped (exit code $LASTEXITCODE); run the script again to resume" }
}
if (-not (Test-Path $net)) { Fail "$net not found: training has not finished all $Epochs epochs" }

# --- 2. Put it on 7.3's scale -----------------------------------------------
$sample = Get-ChildItem -Path $Data | Sort-Object Name | Select-Object -Last 1
if (-not $sample) { Fail "no data files match $Data" }
$reference = Join-Path $engine2 "nets/engine-7.3.nnue"
Write-Host "Scale check against 7.3 on $($sample.Name) ..."
$report = python (Join-Path $here "diagnose.py") $sample.FullName --net $reference --net $net 2>&1 | ForEach-Object { "$_" } | Out-String
$report | Out-File -FilePath (Join-Path $Out "diagnose.txt") -Encoding utf8
Write-Host $report
$match = [regex]::Match($report, "F = ([0-9.]+)")
if (-not $match.Success) { Fail "diagnose.py printed no scale factor (see $Out\diagnose.txt)" }
$scale = [double]::Parse($match.Groups[1].Value, $inv)
# v15 needed 1.061. Far outside 0.8-1.25 means something else is wrong
# (an unfinished or broken net): look before testing it.
if ($scale -lt 0.8 -or $scale -gt 1.25) { Write-Host "WARNING: scale factor $scale is unusually far from 1" -ForegroundColor Yellow }
$scaled = Join-Path $Out "net-$Epochs-on-7.3-scale.nnue"
python (Join-Path $here "export.py") $checkpoint $scaled --fine-output --scale $scale.ToString($inv)
if ($LASTEXITCODE -ne 0 -or -not (Test-Path $scaled)) { Fail "export.py failed" }
Write-Host "Scaled net (x$($scale.ToString($inv))): $scaled"

# --- 3. Build the 1536-unit engine --------------------------------------------
$build = Join-Path $engine2 "build-1536"
cmake -S $engine2 -B $build -G Ninja -DCMAKE_BUILD_TYPE=Release -DENGINE_NNUE_HIDDEN=1536 "-DENGINE_NET=$scaled"
if ($LASTEXITCODE -ne 0) { Fail "cmake configure failed" }
cmake --build $build
if ($LASTEXITCODE -ne 0) { Fail "build failed" }
& (Join-Path $build "engine2.exe") bench
Write-Host ""
Write-Host "Done. SPRT: $build\engine2.exe (1536) vs $engine2\build\engine2.exe (8.0, 7.3's net)."
Write-Host "Rebuild build\ first (cmake --build build) so both have the same code."
