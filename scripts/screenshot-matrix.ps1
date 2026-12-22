# Renders the Kantus screenshot matrix: every --view fixture at each size and
# appearance, plus every top-level menu. Writes PNGs and a manifest.jsonl with one
# line per shot (view, size, appearance, scale, file, exit code, milliseconds) so a
# later run can be diffed against this one.
#
# Example:
#   powershell -ExecutionPolicy Bypass -File scripts/screenshot-matrix.ps1 -OutDir ..\Kantus_Reports\ux_audit\shots
#   powershell -ExecutionPolicy Bypass -File scripts/screenshot-matrix.ps1 -OutDir shots -Views arrange,mixer -Scale 2
#   powershell -ExecutionPolicy Bypass -File scripts/screenshot-matrix.ps1 -OutDir shots-dev -Dev
#
# Renders are deterministic, so two runs compare pixel for pixel with screenshot-diff.py.
param(
    [Parameter(Mandatory = $true)]
    [string]$OutDir,
    [string]$Exe = "",
    [string[]]$Views = @(),
    [string[]]$Sizes = @("1440x900", "1024x680"),
    [string[]]$Appearances = @("dark", "light"),
    [double]$Scale = 1.0,
    [switch]$SkipMenus,
    [switch]$Dev,
    [int]$TimeoutSeconds = 90
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
if ($Exe -eq "") {
    $buildDir = if ($Dev) { "build-dev" } else { "build" }
    $Exe = Join-Path $Root "$buildDir\Kantus_artefacts\RelWithDebInfo\Kantus.exe"
}
if (-not (Test-Path $Exe)) {
    throw "Kantus.exe not found at $Exe. Build first with scripts/build.ps1."
}

# Keep in step with MainComponent::configureForScreenshotView.
$AllViews = @(
    "arrange", "arrange34", "empty", "tempo", "cycle", "punch", "markers", "comments",
    "automation", "snapshots", "tools", "headers", "takes", "takes-expanded", "takes-menu",
    "region", "region-midi", "chords", "mixer", "eq", "pianoroll", "pianoroll-empty",
    "library", "library-v2", "library-empty", "smart-controls", "lists", "lists-regions", "lists-marker",
    "lists-tempo", "lists-signature", "palette", "ask", "ask-listening", "ask-next", "ask-working", "ask-answer", "ask-deletion", "ask-before", "customize", "controlbar-all",
    "lcd-beatstime", "lcd-beats", "lcd-time", "lcd-custom", "settings", "bounce", "history",
    "focus", "tooltip", "alert", "arrange-default", "input-meter", "library-sf2", "composer",
    "new-tracks", "hum-to-band", "hum-fine-tune", "convert-audio", "convert-audio-notes", "studio-filter", "synth-editor",
    "komites", "komites-all-settings", "komites-frozen", "komites-states", "komites-pill", "komites-settings", "komites-jam"
)
$Menus = @("File", "Edit", "Track", "Navigate", "Record", "Magenta", "Mix", "View", "Window", "Help")

if ($Views.Count -eq 0) { $Views = $AllViews }
# Allow -Views a,b,c as one comma-joined argument, and the same for -Sizes and -Appearances.
$Views = $Views | ForEach-Object { $_ -split ',' } | Where-Object { $_ -ne "" }
$Sizes = $Sizes | ForEach-Object { $_ -split ',' } | Where-Object { $_ -ne "" }
$Appearances = $Appearances | ForEach-Object { $_ -split ',' } | Where-Object { $_ -ne "" }

if ($Sizes.Count -eq 0) { throw "-Sizes needs at least one WIDTHxHEIGHT value, e.g. 1440x900." }
if ($Appearances.Count -eq 0) { throw "-Appearances needs at least one value, e.g. dark." }

foreach ($size in $Sizes) {
    if ($size -notmatch '^\d+x\d+$') {
        throw "Invalid -Sizes value '$size'. Use WIDTHxHEIGHT, e.g. 1440x900."
    }
}

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$OutDir = (Resolve-Path $OutDir).Path
$Manifest = Join-Path $OutDir "manifest.jsonl"
if (Test-Path $Manifest) { Remove-Item $Manifest }

$scaleTag = if ($Scale -ne 1.0) { "_x" + $Scale } else { "" }

function Invoke-Shot([string]$view, [int]$w, [int]$h, [string]$appearance, [string]$menu, [string]$file) {
    $argList = @("--screenshot", "`"$file`"", "--view", $view, "--width", $w, "--height", $h,
                 "--appearance", $appearance, "--scale", $Scale)
    if ($menu -ne "") { $argList += @("--menu", $menu) }
    $sw = [Diagnostics.Stopwatch]::StartNew()
    $proc = Start-Process -FilePath $Exe -ArgumentList $argList -PassThru -WindowStyle Hidden
    $finished = $proc.WaitForExit($TimeoutSeconds * 1000)
    if (-not $finished) {
        try { $proc.Kill() } catch {}
        $code = -1
    } else {
        $code = $proc.ExitCode
    }
    $sw.Stop()
    $ok = ($code -eq 0) -and (Test-Path $file)
    $entry = [ordered]@{
        view = $view; menu = $menu; width = $w; height = $h; appearance = $appearance;
        scale = $Scale; file = [IO.Path]::GetFileName($file); exit = $code; ok = $ok;
        ms = [int]$sw.ElapsedMilliseconds
    }
    ($entry | ConvertTo-Json -Compress) | Add-Content -Path $Manifest -Encoding UTF8
    $status = if ($ok) { "ok " } else { "FAIL" }
    Write-Host ("{0} {1,-16} {2}x{3} {4,-6} {5}" -f $status, ($view + $(if ($menu) { ":" + $menu } else { "" })), $w, $h, $appearance, $sw.ElapsedMilliseconds)
    return $ok
}

$failures = 0
$total = 0
foreach ($size in $Sizes) {
    $parts = $size -split 'x'
    $w = [int]$parts[0]; $h = [int]$parts[1]
    foreach ($appearance in $Appearances) {
        foreach ($view in $Views) {
            $file = Join-Path $OutDir ("{0}_{1}_{2}{3}.png" -f $view, $w, $appearance, $scaleTag)
            $total++
            if (-not (Invoke-Shot $view $w $h $appearance "" $file)) { $failures++ }
        }
    }
}

if (-not $SkipMenus) {
    $parts = $Sizes[0] -split 'x'
    $w = [int]$parts[0]; $h = [int]$parts[1]
    foreach ($menu in $Menus) {
        $file = Join-Path $OutDir ("menu-{0}_{1}_{2}{3}.png" -f $menu.ToLower(), $w, $Appearances[0], $scaleTag)
        $total++
        if (-not (Invoke-Shot "menu" $w $h $Appearances[0] $menu $file)) { $failures++ }
    }
}

Write-Host ("Screenshot matrix: {0} shots, {1} failed. Manifest: {2}" -f $total, $failures, $Manifest)
if ($failures -gt 0) { exit 1 }
exit 0
