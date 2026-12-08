# Compile-checks single source files without touching the build folder.
#
#   powershell -ExecutionPolicy Bypass -File scripts/check-compile.ps1 src/dsp/StudioDrivePlugin.cpp [more files]
#
# Reads each file's exact compiler command from the Ninja build (build/build.ninja must exist; run
# scripts/build.ps1 once first) and reruns it with /Zs: a full syntax and semantic check that writes
# no object, no PDB and no Ninja log. Several workers can therefore check files at the same time
# while another process builds. It does not link: a full build still has the last word.
param(
    [Parameter(Mandatory = $true, ValueFromRemainingArguments = $true)]
    [string[]]$Files
)

$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$BuildDir = Join-Path $Root 'build'
if (-not (Test-Path (Join-Path $BuildDir 'build.ninja'))) { throw 'build/build.ninja is missing; run scripts/build.ps1 once first.' }

$vcvars = 'C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat'
if (-not (Test-Path $vcvars)) {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        $vsPath = & $vswhere -latest -products * -property installationPath
        if ($vsPath) { $vcvars = Join-Path $vsPath 'VC\Auxiliary\Build\vcvars64.bat' }
    }
}
if (-not (Test-Path $vcvars)) { throw 'Could not locate vcvars64.bat.' }
foreach ($line in (cmd.exe /c "`"$vcvars`" >nul 2>&1 && set")) {
    $idx = $line.IndexOf('=')
    if ($idx -gt 0) { Set-Item -Path ("Env:" + $line.Substring(0, $idx)) -Value $line.Substring($idx + 1) }
}

$ninja = (Get-Command ninja -ErrorAction SilentlyContinue).Source
if (-not $ninja) { $ninja = Join-Path $env:LOCALAPPDATA 'Microsoft\WinGet\Links\ninja.exe' }
if (-not (Test-Path $ninja)) {
    $found = Get-ChildItem (Join-Path $env:LOCALAPPDATA 'Microsoft\WinGet\Packages') -Recurse -Filter ninja.exe -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($found) { $ninja = $found.FullName } else { throw 'ninja.exe not found.' }
}

# 'ninja -t compdb' only reads build.ninja; it takes no lock and writes nothing.
$db = (& $ninja -C $BuildDir -t compdb) -join "`n" | ConvertFrom-Json

$failed = 0
foreach ($f in $Files) {
    $full = [IO.Path]::GetFullPath((Join-Path $Root $f)).Replace('\', '/').ToLowerInvariant()
    $entry = $db | Where-Object { $_.file.Replace('\', '/').ToLowerInvariant() -eq $full } | Select-Object -First 1
    if ($null -eq $entry) {
        Write-Host ("NOT IN BUILD: {0} (a new file must be added to CMakeLists.txt and the build reconfigured)" -f $f) -ForegroundColor Yellow
        $failed++
        continue
    }
    $cmd = [string]$entry.command
    # Drop the sccache wrapper, the object and PDB outputs; add /Zs (check only, write nothing).
    $cmd = $cmd -replace '^\S*sccache\.exe\s+', ''
    $cmd = $cmd -replace '\s/Fo\S+', '' -replace '\s/Fd\S+', '' -replace '\s/showIncludes', ''
    # With KANTUS_PCH the command uses the built precompiled header (/Yu, /Fp). Drop both and keep the
    # forced include (/FI), so the check parses the header itself and needs no prior build of the .pch.
    $cmd = $cmd -replace '\s/Yu\S*', '' -replace '\s/Fp\S+', ''
    $cmd = $cmd -replace '\s-c\s', ' /Zs -c '
    Write-Host ("== {0}" -f $f)
    Push-Location $entry.directory
    try {
        $out = cmd.exe /c $cmd 2>&1
        $code = $LASTEXITCODE
    } finally { Pop-Location }
    $out | Where-Object { $_ -match ': (fatal )?error |: warning C4(244|267|305|456|457|458|459|700|701|703|715|834)' } | Select-Object -First 60 | ForEach-Object { Write-Host $_ }
    if ($code -ne 0) { Write-Host ("FAILED ({0})" -f $code) -ForegroundColor Red; $failed++ } else { Write-Host 'ok' }
}
if ($failed -gt 0) { exit 1 }
exit 0
