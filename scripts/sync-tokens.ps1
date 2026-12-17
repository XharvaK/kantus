param(
    # Default: $env:NORMA_ROOT, else the Norma checkout beside this repository.
    [string]$NormaRoot = ""
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
if ($NormaRoot -eq "") {
    $NormaRoot = if ($env:NORMA_ROOT) { $env:NORMA_ROOT } else { Join-Path (Split-Path -Parent $Root) "Norma" }
}
$SrcDir = Join-Path $NormaRoot "norma\tokens\build\cpp"
$DstDir = Join-Path $Root "src\ui\tokens"

if (-not (Test-Path $SrcDir)) {
    throw "Norma C++ token directory not found at '$SrcDir'. Run 'npm run tokens' in Norma first."
}

New-Item -ItemType Directory -Force -Path $DstDir | Out-Null
foreach ($file in @("norma_core.hpp", "kantus.hpp")) {
    $src = Join-Path $SrcDir $file
    $dst = Join-Path $DstDir $file
    if (-not (Test-Path $src)) {
        throw "Missing generated token header: $src"
    }
    Copy-Item -Force $src $dst
    Write-Host "Synced $file -> $dst"
}
