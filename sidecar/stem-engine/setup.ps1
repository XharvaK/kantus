# Creates the stem-engine virtual environment and installs the CUDA PyTorch
# build followed by the sidecar requirements. No secrets, no network ports.
#
#   powershell -ExecutionPolicy Bypass -File .\setup.ps1
#   powershell -ExecutionPolicy Bypass -File .\setup.ps1 -TorchIndex https://download.pytorch.org/whl/cu126
#
# Python is not bundled with Kantus; install Python 3.10 or newer first.

param(
    [string]$Python = "py",
    [string]$VenvPath = ".venv",
    [string]$TorchIndex = "https://download.pytorch.org/whl/cu124",
    [switch]$NoTorch
)

$ErrorActionPreference = "Stop"
$scriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $scriptRoot

function Invoke-Python {
    param([string[]]$Arguments)
    & $script:venvPython @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "Python command failed with exit code $LASTEXITCODE`: $($Arguments -join ' ')"
    }
}

Write-Host "== Kantus stem engine setup ==" -ForegroundColor Cyan
Write-Host "Folder: $scriptRoot"

$venvPython = Join-Path $scriptRoot (Join-Path $VenvPath "Scripts\python.exe")

if (-not (Test-Path $venvPython)) {
    Write-Host "Creating virtual environment in $VenvPath ..."
    if ($Python -eq "py") {
        & py -3 -m venv $VenvPath
    } elseif ($Python -eq "python") {
        & python -m venv $VenvPath
    } else {
        & $Python -m venv $VenvPath
    }
    if ($LASTEXITCODE -ne 0) {
        throw "Could not create the virtual environment. Install Python 3.10+ and retry, or pass -Python <path-to-python.exe>."
    }
}

if (-not (Test-Path $venvPython)) {
    throw "Virtual environment creation reported success but $venvPython is missing."
}

# Resolve again for the helper closure after creation.
$venvPython = (Resolve-Path $venvPython).Path

Write-Host "Upgrading pip ..."
Invoke-Python @("-m", "pip", "install", "--upgrade", "pip", "setuptools", "wheel")

if (-not $NoTorch) {
    Write-Host "Installing the CUDA build of PyTorch from $TorchIndex ..." -ForegroundColor Cyan
    Invoke-Python @("-m", "pip", "install", "torch", "--index-url", $TorchIndex)
}

Write-Host "Installing sidecar requirements ..." -ForegroundColor Cyan
Invoke-Python @("-m", "pip", "install", "-r", (Join-Path $scriptRoot "requirements.txt"))

Write-Host "Verifying imports and CUDA availability ..." -ForegroundColor Cyan
Invoke-Python @(
    "-c",
    "import torch, demucs, soundfile, numpy; print('torch', torch.__version__); print('cuda available:', torch.cuda.is_available()); print('device:', torch.cuda.get_device_name(0) if torch.cuda.is_available() else 'CPU')"
)

Write-Host "Running the no-torch selftest ..." -ForegroundColor Cyan
Invoke-Python @((Join-Path $scriptRoot "stem_engine.py"), "--selftest")

Write-Host ""
Write-Host "Done. Point Kantus at:" -ForegroundColor Green
Write-Host "  Python: $venvPython"
Write-Host "  Script: $(Join-Path $scriptRoot 'stem_engine.py')"
if (-not (Get-Command ffmpeg -ErrorAction SilentlyContinue)) {
    Write-Host "Note: ffmpeg was not found on PATH. Demucs reads WAV natively; MP3/M4A inputs need ffmpeg." -ForegroundColor Yellow
}
