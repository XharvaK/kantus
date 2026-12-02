param(
    [switch]$DryRun,
    [switch]$Force
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$OrtDir = Join-Path $Root "third_party\onnxruntime"
$OrtIncDir = Join-Path $OrtDir "include"
$OrtLibDir = Join-Path $OrtDir "lib"
$ModelsDir = Join-Path $Root "resources\models"

$OrtNugetUrl = "https://api.nuget.org/v3-flatcontainer/microsoft.ml.onnxruntime.directml/1.20.1/microsoft.ml.onnxruntime.directml.1.20.1.nupkg"
$OrtVersion = "1.20.1-directml"

$Models = @(
    @{
        Name = "swift_f0.onnx"
        Role = "Monophonic vocal/hum F0 pitch & confidence (16 kHz, 16 ms hop)"
        License = "MIT (lars76/swift-f0-training)"
        Url = "https://github.com/lars76/swift-f0-training/raw/main/runs/seed1/model.onnx"
    },
    @{
        Name = "basic_pitch.onnx"
        Role = "Polyphonic note, onset & pitch-contour posteriorgrams (22050 Hz)"
        License = "Apache-2.0 (Spotify Basic Pitch)"
        Url = "https://huggingface.co/AEmotionStudio/basic-pitch-onnx-models/resolve/main/nmp.onnx"
    },
    @{
        Name = "beat_this_logmel.onnx"
        Role = "Beat This! 128-bin log-Mel spectrogram extractor (22050 Hz)"
        License = "MIT (CPJKU Beat This!)"
        Url = "https://huggingface.co/nilsbc/beat-this-onnx/resolve/main/logmel.onnx"
    },
    @{
        Name = "beat_this_small0.onnx"
        Role = "Beat This! small0 beat & downbeat tracker (50 fps)"
        License = "MIT (CPJKU Beat This!)"
        Url = "https://huggingface.co/nilsbc/beat-this-onnx/resolve/main/beat_this_small0.onnx"
    }
)

if ($DryRun) {
    Write-Host "ONNX Runtime ($OrtVersion): $OrtNugetUrl -> $OrtDir"
    foreach ($m in $Models) {
        Write-Host "$($m.Name) [$($m.License)]: $($m.Url) -> $ModelsDir"
    }
    exit 0
}

New-Item -ItemType Directory -Force -Path $OrtIncDir | Out-Null
New-Item -ItemType Directory -Force -Path $OrtLibDir | Out-Null
New-Item -ItemType Directory -Force -Path $ModelsDir | Out-Null

$OrtDllPath = Join-Path $OrtLibDir "onnxruntime.dll"
$OrtHeaderPath = Join-Path $OrtIncDir "onnxruntime_c_api.h"

if ($Force -or -not (Test-Path $OrtDllPath) -or -not (Test-Path $OrtHeaderPath)) {
    Write-Host "Fetching ONNX Runtime DirectML $OrtVersion..."
    $TmpZip = Join-Path ([System.IO.Path]::GetTempPath()) "kantus_ort_directml_$OrtVersion.zip"
    $TmpExtract = Join-Path ([System.IO.Path]::GetTempPath()) "kantus_ort_directml_extract"
    if (Test-Path $TmpExtract) { Remove-Item -Recurse -Force $TmpExtract }
    Invoke-WebRequest -Uri $OrtNugetUrl -OutFile $TmpZip -UseBasicParsing -MaximumRedirection 5
    Expand-Archive -Path $TmpZip -DestinationPath $TmpExtract -Force

    $ExtractedHeaders = Join-Path $TmpExtract "build\native\include"
    if (-not (Test-Path $ExtractedHeaders)) {
        throw "Expected headers directory missing in NuGet package: $ExtractedHeaders"
    }
    Copy-Item -Path (Join-Path $ExtractedHeaders "*") -Destination $OrtIncDir -Recurse -Force

    $ExtractedNative = Join-Path $TmpExtract "runtimes\win-x64\native"
    if (-not (Test-Path $ExtractedNative)) {
        throw "Expected native win-x64 directory missing in NuGet package: $ExtractedNative"
    }
    Copy-Item -Path (Join-Path $ExtractedNative "*.dll") -Destination $OrtLibDir -Force
    Get-ChildItem -Path $ExtractedNative -Filter "*.lib" -ErrorAction SilentlyContinue | ForEach-Object {
        Copy-Item -Path $_.FullName -Destination $OrtLibDir -Force
    }

    Remove-Item -Force $TmpZip -ErrorAction SilentlyContinue
    Remove-Item -Recurse -Force $TmpExtract -ErrorAction SilentlyContinue
    Write-Host "Installed ONNX Runtime DirectML headers & binaries to $OrtDir"
} else {
    Write-Host "ONNX Runtime DirectML already installed at $OrtDir"
}

$ManifestEntries = @()
foreach ($m in $Models) {
    $Dest = Join-Path $ModelsDir $m.Name
    if ($Force -or -not (Test-Path $Dest) -or ((Get-Item $Dest).Length -eq 0)) {
        Write-Host "Downloading $($m.Name)..."
        Invoke-WebRequest -Uri $m.Url -OutFile $Dest -UseBasicParsing -MaximumRedirection 5
    } else {
        Write-Host "$($m.Name) already present ($((Get-Item $Dest).Length) bytes)"
    }
    $Info = Get-Item $Dest
    $Hash = (Get-FileHash -Path $Dest -Algorithm SHA256).Hash.ToLowerInvariant()
    $ManifestEntries += [PSCustomObject]@{
        name = $m.Name
        role = $m.Role
        license = $m.License
        url = $m.Url
        bytes = $Info.Length
        sha256 = $Hash
    }
}

$Manifest = [PSCustomObject]@{
    runtime = $OrtVersion
    models = $ManifestEntries
}
$ManifestPath = Join-Path $ModelsDir "manifest.json"
$Manifest | ConvertTo-Json -Depth 4 | Set-Content -Path $ManifestPath -Encoding UTF8
Write-Host "Wrote $ManifestPath"
