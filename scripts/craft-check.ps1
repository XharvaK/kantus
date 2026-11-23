# Runs the Kantus craft check over the screenshot fixtures at each size and appearance.
# Each run walks the live component tree of every view and writes JSON Lines. The
# per-run files are joined into OutDir\craft-<w>x<h>-<appearance>.jsonl, a table of fails
# and warns per check and view is printed, and OutDir\craft-summary.json is written.
# With -Baseline and -Current, the two screenshot folders are compared into OutDir\diff.
# Exit code 1 when any fail line exists or a run did not finish.
#
# Example:
#   powershell -ExecutionPolicy Bypass -File scripts/craft-check.ps1 -OutDir ..\Kantus_Reports\craft
#   powershell -ExecutionPolicy Bypass -File scripts/craft-check.ps1 -OutDir craft -Views arrange,mixer -Sizes 1440x900 -Appearances dark
#   powershell -ExecutionPolicy Bypass -File scripts/craft-check.ps1 -OutDir craft -Baseline shots_before -Current shots_after
param(
    [Parameter(Mandatory = $true)]
    [string]$OutDir,
    [string]$Exe = "",
    [string[]]$Views = @(),
    [string[]]$Sizes = @("1440x900", "1024x680"),
    [string[]]$Appearances = @("dark", "light"),
    [string]$Baseline = "",
    [string]$Current = "",
    [int]$TimeoutSeconds = 120
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
if ($Exe -eq "") {
    $Exe = Join-Path $Root "build\Kantus_artefacts\RelWithDebInfo\Kantus.exe"
}
if (-not (Test-Path $Exe)) {
    throw "Kantus.exe not found at $Exe. Build first with scripts/build.ps1."
}
if (($Baseline -eq "") -ne ($Current -eq "")) {
    throw "-Baseline and -Current must be given together."
}

# Allow -Views a,b,c and -Sizes/-Appearances as comma-joined arguments.
$Views = @($Views | ForEach-Object { $_ -split ',' } | Where-Object { $_ -ne "" })
$Sizes = @($Sizes | ForEach-Object { $_ -split ',' } | Where-Object { $_ -ne "" })
$Appearances = @($Appearances | ForEach-Object { $_ -split ',' } | Where-Object { $_ -ne "" })

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$OutDir = (Resolve-Path $OutDir).Path
$PartsDir = Join-Path $OutDir "parts"
if (Test-Path $PartsDir) { Remove-Item $PartsDir -Recurse -Force }
New-Item -ItemType Directory -Force -Path $PartsDir | Out-Null

$runs = New-Object System.Collections.Generic.List[object]

function Invoke-Craft([string[]]$argList, [string]$file, [string]$label) {
    $fullArgs = @("--craft-check") + $argList + @("--out", "`"$file`"")
    $sw = [Diagnostics.Stopwatch]::StartNew()
    $proc = Start-Process -FilePath $Exe -ArgumentList $fullArgs -PassThru -WindowStyle Hidden
    $finished = $proc.WaitForExit($TimeoutSeconds * 1000)
    if (-not $finished) {
        try { $proc.Kill() } catch {}
        $code = -1
    } else {
        $code = $proc.ExitCode
    }
    $sw.Stop()
    # Exit 0 means clean, 1 means the run found fails. Both leave a complete file.
    $ok = (($code -eq 0) -or ($code -eq 1)) -and (Test-Path $file)
    $status = if ($ok) { "ok " } else { "FAIL" }
    Write-Host ("{0} {1,-28} exit {2,3} {3} ms" -f $status, $label, $code, [int]$sw.ElapsedMilliseconds)
    $runs.Add([pscustomobject]@{ label = $label; exit = $code; ok = $ok; ms = [int]$sw.ElapsedMilliseconds })
    return $ok
}

$combinedFiles = @()
$failedRuns = 0
foreach ($size in $Sizes) {
    $parts = $size -split 'x'
    $w = [int]$parts[0]
    $h = [int]$parts[1]
    foreach ($appearance in $Appearances) {
        $tag = "{0}x{1}-{2}" -f $w, $h, $appearance
        $combined = Join-Path $OutDir ("craft-" + $tag + ".jsonl")
        $sizeArgs = @("--width", "$w", "--height", "$h", "--appearance", $appearance)
        $partFiles = @()

        if ($Views.Count -eq 0) {
            $part = Join-Path $PartsDir ("craft-" + $tag + "-all.jsonl")
            $partFiles += $part
            if (-not (Invoke-Craft (@("--all-views") + $sizeArgs) $part ("all views " + $tag))) { $failedRuns++ }
        } else {
            foreach ($view in $Views) {
                $part = Join-Path $PartsDir ("craft-{0}-{1}.jsonl" -f $tag, $view)
                $partFiles += $part
                if (-not (Invoke-Craft (@("--view", $view) + $sizeArgs) $part ("{0} {1}" -f $view, $tag))) { $failedRuns++ }
            }
        }

        $lines = @()
        foreach ($part in $partFiles) {
            if (Test-Path $part) { $lines += Get-Content -Path $part -Encoding UTF8 }
        }
        Set-Content -Path $combined -Value $lines -Encoding UTF8
        $combinedFiles += $combined
    }
}

# Tally fails and warns per check and per view, and the components checked.
$rows = @{}
$checkTotals = @{}
$viewTotals = @{}
$totalFails = 0
$totalWarns = 0
$totalChecked = 0
foreach ($file in $combinedFiles) {
    foreach ($line in Get-Content -Path $file -Encoding UTF8) {
        if ($line.Trim() -eq "") { continue }
        $row = $line | ConvertFrom-Json
        if ($row.summary) {
            $totalChecked += [int]$row.checked
            if (-not $viewTotals.ContainsKey($row.view)) {
                $viewTotals[$row.view] = [pscustomobject]@{ View = $row.view; Fails = 0; Warns = 0; Checked = 0 }
            }
            $viewTotals[$row.view].Checked += [int]$row.checked
            continue
        }

        $isFail = ($row.severity -eq "fail")
        if ($isFail) { $totalFails++ } else { $totalWarns++ }

        $key = "{0}|{1}" -f $row.check, $row.view
        if (-not $rows.ContainsKey($key)) {
            $rows[$key] = [pscustomobject]@{ Check = $row.check; View = $row.view; Fails = 0; Warns = 0 }
        }
        if ($isFail) { $rows[$key].Fails++ } else { $rows[$key].Warns++ }

        if (-not $checkTotals.ContainsKey($row.check)) {
            $checkTotals[$row.check] = [pscustomobject]@{ Check = $row.check; Fails = 0; Warns = 0 }
        }
        if ($isFail) { $checkTotals[$row.check].Fails++ } else { $checkTotals[$row.check].Warns++ }

        if (-not $viewTotals.ContainsKey($row.view)) {
            $viewTotals[$row.view] = [pscustomobject]@{ View = $row.view; Fails = 0; Warns = 0; Checked = 0 }
        }
        if ($isFail) { $viewTotals[$row.view].Fails++ } else { $viewTotals[$row.view].Warns++ }
    }
}

Write-Host ""
if ($rows.Count -eq 0) {
    Write-Host "No fails or warns."
} else {
    $rows.Values | Sort-Object Check, View | Format-Table Check, View, Fails, Warns -AutoSize
}
Write-Host ("Craft check: {0} fails, {1} warns, {2} components checked, {3} run(s) did not finish." -f $totalFails, $totalWarns, $totalChecked, $failedRuns)

# Screenshot diff against an earlier folder of PNGs.
$diffRows = @()
$diffDir = ""
if ($Baseline -ne "") {
    $baselinePath = (Resolve-Path $Baseline).Path
    $currentPath = (Resolve-Path $Current).Path
    $diffDir = Join-Path $OutDir "diff"
    New-Item -ItemType Directory -Force -Path $diffDir | Out-Null
    $diffOut = Join-Path $diffDir "craft-diff.jsonl"
    $diffImages = Join-Path $diffDir "images"
    $diffArgs = @("--craft-diff", "`"$baselinePath`"", "`"$currentPath`"", "--diff-out", "`"$diffImages`"", "--out", "`"$diffOut`"")
    $proc = Start-Process -FilePath $Exe -ArgumentList $diffArgs -PassThru -WindowStyle Hidden
    if (-not $proc.WaitForExit($TimeoutSeconds * 1000)) {
        try { $proc.Kill() } catch {}
        Write-Host "FAIL screenshot diff did not finish."
        $failedRuns++
    } elseif ($proc.ExitCode -ne 0) {
        Write-Host ("FAIL screenshot diff exit {0}." -f $proc.ExitCode)
        $failedRuns++
    } elseif (Test-Path $diffOut) {
        foreach ($line in Get-Content -Path $diffOut -Encoding UTF8) {
            if ($line.Trim() -eq "") { continue }
            $diffRows += ($line | ConvertFrom-Json)
        }
        Write-Host ""
        Write-Host ("Screenshot diff: {0} files, {1} changed or missing. Images: {2}" -f $diffRows.Count, @($diffRows | Where-Object { $_.status -ne "same" }).Count, $diffImages)
        $changed = @($diffRows | Where-Object { $_.status -ne "same" })
        if ($changed.Count -gt 0) {
            $changed | Select-Object file, status, ratio | Format-Table -AutoSize
        }
    }
}

$byCheck = @($checkTotals.Values | Sort-Object Check)
$byView = @($viewTotals.Values | Sort-Object View)
# Windows PowerShell 5.1 rejects a $(if ...) subexpression inside an ordered hashtable literal.
$viewsText = "all"
if ($Views.Count -gt 0) { $viewsText = $Views -join "," }
$summary = [ordered]@{
    generated = (Get-Date).ToString("s")
    sizes = $Sizes
    appearances = $Appearances
    views = $viewsText
    fails = $totalFails
    warns = $totalWarns
    checked = $totalChecked
    runsNotFinished = $failedRuns
    byCheck = $byCheck
    byView = $byView
    # Windows PowerShell 5.1 throws "Argument types do not match" for @() over a
    # List[object] of PSCustomObjects, so hand over a plain array.
    runs = $runs.ToArray()
    diffDir = $diffDir
    changedFiles = @($diffRows | Where-Object { $_.status -ne "same" })
}
$summaryPath = Join-Path $OutDir "craft-summary.json"
($summary | ConvertTo-Json -Depth 6) | Set-Content -Path $summaryPath -Encoding UTF8
Write-Host ("Summary: {0}" -f $summaryPath)

if (($totalFails -gt 0) -or ($failedRuns -gt 0)) { exit 1 }
exit 0
