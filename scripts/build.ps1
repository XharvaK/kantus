param(
    [ValidateSet("RelWithDebInfo", "Debug", "Release")]
    [string]$Config = "RelWithDebInfo",
    [switch]$Reconfigure,
    # Extra -D cache entries, e.g. -CMakeOptions "-DKANTUS_ENABLE_ARA=ON".
    [string[]]$CMakeOptions = @()
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$BuildDir = Join-Path $Root "build"

$vcvars = "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if (-not (Test-Path $vcvars)) {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        $vsPath = & $vswhere -latest -products * -property installationPath
        if ($vsPath) {
            $candidate = Join-Path $vsPath "VC\Auxiliary\Build\vcvars64.bat"
            if (Test-Path $candidate) { $vcvars = $candidate }
        }
    }
}
if (-not (Test-Path $vcvars)) {
    throw "Could not locate vcvars64.bat."
}

$envLines = cmd.exe /c "`"$vcvars`" >nul 2>&1 && set"
if ($LASTEXITCODE -ne 0) {
    throw "Failed to initialize MSVC x64 build environment via vcvars64.bat"
}
foreach ($line in $envLines) {
    $idx = $line.IndexOf('=')
    if ($idx -gt 0) {
        $k = $line.Substring(0, $idx)
        $v = $line.Substring($idx + 1)
        Set-Item -Path "Env:$k" -Value $v
    }
}

$userPath = [Environment]::GetEnvironmentVariable("Path", "User")
$machinePath = [Environment]::GetEnvironmentVariable("Path", "Machine")
$extraPaths = @(
    "C:\Program Files\CMake\bin",
    "$env:LOCALAPPDATA\Microsoft\WinGet\Links"
) + ($userPath -split ';' | Where-Object { $_ }) + ($machinePath -split ';' | Where-Object { $_ })
foreach ($p in $extraPaths) {
    if ((Test-Path $p) -and ($env:PATH -notlike "*$p*")) {
        $env:PATH = "$env:PATH;$p"
    }
}

$cache = Join-Path $BuildDir "CMakeCache.txt"
$needConfigure = $Reconfigure -or -not (Test-Path $cache)
if (-not $needConfigure -and (Test-Path $cache)) {
    $match = Select-String -Path $cache -Pattern "^CMAKE_BUILD_TYPE:STRING=(.*)$" -ErrorAction SilentlyContinue
    if (-not $match -or $match.Matches[0].Groups[1].Value -ne $Config) {
        $needConfigure = $true
    }
}

if ($needConfigure) {
    Write-Host "Configuring Kantus ($Config)..."
    $cmakeArgs = @(
        "-S", $Root,
        "-B", $BuildDir,
        "-G", "Ninja",
        "-DCMAKE_BUILD_TYPE=$Config",
        "-DCMAKE_POLICY_VERSION_MINIMUM=3.5"
    ) + $CMakeOptions
    & cmake @cmakeArgs
    if ($LASTEXITCODE -ne 0) {
        throw "CMake configure failed."
    }
}

Write-Host "Building Kantus ($Config)..."
cmake --build $BuildDir --parallel
if ($LASTEXITCODE -ne 0) {
    throw "Build failed."
}
Write-Host "Build succeeded."
