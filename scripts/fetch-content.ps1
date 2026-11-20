<#
.SYNOPSIS
    Fetches the Kantus sound content and drum content into the content root.

.DESCRIPTION
    Downloads the content listed in section 6 of MASTER_M_SERIES.md from official
    pages and GitHub repositories, expands archives, and prints a summary.

    The script is idempotent: anything already present (by marker file or by size)
    is skipped. It never deletes files in the content root. The only files it
    overwrites are its own "*.part" downloads and archive members it is asked to
    expand again.

    No accounts, no secrets, no forms. Every URL below is public.

.PARAMETER Root
    Content root. Defaults to %USERPROFILE%\Documents\Kantus\Content.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts/fetch-content.ps1

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts/fetch-content.ps1 -Root D:\KantusContent
#>
[CmdletBinding()]
param(
    [string]$Root = (Join-Path $env:USERPROFILE 'Documents\Kantus\Content')
)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'

$UserAgent = 'Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/124.0.0.0 Safari/537.36'
$TempRoot = Join-Path ([IO.Path]::GetTempPath()) 'kantus-content'
New-Item -ItemType Directory -Force -Path $TempRoot | Out-Null
New-Item -ItemType Directory -Force -Path $Root | Out-Null

$script:Results = New-Object 'System.Collections.Generic.List[object]'

function Add-Result {
    param(
        [string]$Item,
        [string]$Url,
        [string]$Path,
        [string]$Status,
        [string]$Note = ''
    )
    $bytes = 0
    $files = 0
    if ($Path -and (Test-Path -LiteralPath $Path)) {
        $entry = Get-Item -LiteralPath $Path -Force
        if ($entry.PSIsContainer) {
            $all = Get-ChildItem -LiteralPath $Path -Recurse -File -Force -ErrorAction SilentlyContinue
            $files = $all.Count
            if ($files -gt 0) { $bytes = [int64]($all | Measure-Object -Property Length -Sum).Sum }
        }
        else {
            $files = 1
            $bytes = [int64]$entry.Length
        }
    }
    $script:Results.Add([pscustomobject]@{
            Item   = $Item
            Url    = $Url
            Path   = $Path
            Status = $Status
            Files  = $files
            Bytes  = $bytes
            Note   = $Note
        })
}

function Measure-PathBytes {
    param([string]$Path)
    if (-not (Test-Path -LiteralPath $Path)) { return 0 }
    $entry = Get-Item -LiteralPath $Path -Force
    if (-not $entry.PSIsContainer) { return [int64]$entry.Length }
    $all = Get-ChildItem -LiteralPath $Path -Recurse -File -Force -ErrorAction SilentlyContinue
    if (-not $all) { return 0 }
    return [int64]($all | Measure-Object -Property Length -Sum).Sum
}

function Invoke-ContentDownload {
    param(
        [string]$Url,
        [string]$Path,
        [int64]$MinBytes = 1
    )
    if ((Test-Path -LiteralPath $Path) -and ((Get-Item -LiteralPath $Path).Length -ge $MinBytes)) {
        return 'skipped'
    }
    $parent = Split-Path -Parent $Path
    if ($parent) { New-Item -ItemType Directory -Force -Path $parent | Out-Null }

    $part = "$Path.part"
    if (Test-Path -LiteralPath $part) { Remove-Item -LiteralPath $part -Force }

    Write-Host ("  downloading {0}" -f $Url)
    Invoke-WebRequest -Uri $Url -OutFile $part -Headers @{ 'User-Agent' = $UserAgent } -UseBasicParsing -TimeoutSec 3600

    $length = (Get-Item -LiteralPath $part).Length
    if ($length -lt $MinBytes) {
        throw ("download too small: {0} is {1} bytes, expected at least {2}" -f $Url, $length, $MinBytes)
    }
    Move-Item -LiteralPath $part -Destination $Path -Force
    return 'fetched'
}

function Get-ContentRepo {
    param(
        [string]$Url,
        [string]$Dest,
        [string]$Marker
    )
    if ($Marker -and (Test-Path -LiteralPath $Marker)) { return 'skipped' }
    if (Test-Path -LiteralPath $Dest) {
        if (Test-Path -LiteralPath (Join-Path $Dest '.git')) { return 'skipped' }
        throw ("destination exists but is not a git clone, leaving it alone: {0}" -f $Dest)
    }
    if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
        throw 'git is not installed; cannot clone GitHub content'
    }
    $parent = Split-Path -Parent $Dest
    if ($parent) { New-Item -ItemType Directory -Force -Path $parent | Out-Null }
    Write-Host ("  cloning {0}" -f $Url)
    git clone --depth 1 --single-branch $Url $Dest | Out-Null
    if ($LASTEXITCODE -ne 0) { throw ("git clone failed with exit code {0}: {1}" -f $LASTEXITCODE, $Url) }
    return 'fetched'
}

function Expand-ZipContent {
    param(
        [string]$Zip,
        [string]$Dest,
        [string]$Marker
    )
    if ($Marker -and (Test-Path -LiteralPath $Marker)) { return 'skipped' }
    New-Item -ItemType Directory -Force -Path $Dest | Out-Null
    Write-Host ("  expanding {0}" -f (Split-Path -Leaf $Zip))
    Expand-Archive -LiteralPath $Zip -DestinationPath $Dest -Force
    return 'expanded'
}

function Expand-TarContent {
    param(
        [string]$Archive,
        [string]$Dest
    )
    New-Item -ItemType Directory -Force -Path $Dest | Out-Null
    Write-Host ("  extracting {0}" -f (Split-Path -Leaf $Archive))
    # bsdtar ships with Windows 10 1803 and later. Exit code 1 means some members
    # were skipped (for example macOS "Icon`r" resource forks); the caller checks
    # the payload after extraction.
    $output = & tar.exe -xf $Archive -C $Dest 2>&1
    $code = $LASTEXITCODE
    if ($code -ne 0) {
        $output | Select-Object -First 10 | ForEach-Object { Write-Host ("    tar: {0}" -f $_) }
    }
    return $code
}

function Get-MidiCount {
    param([string]$Path)
    if (-not (Test-Path -LiteralPath $Path)) { return 0 }
    return (Get-ChildItem -LiteralPath $Path -Recurse -File -Filter '*.mid' -ErrorAction SilentlyContinue).Count
}

function Invoke-ItemStep {
    param(
        [string]$Item,
        [string]$Url,
        [scriptblock]$Action
    )
    Write-Host ("[{0}]" -f $Item)
    try {
        $outcome = & $Action
        $status = $outcome.Status
        $note = $outcome.Note
        Add-Result -Item $Item -Url $Url -Path $outcome.Path -Status $status -Note $note
        Write-Host ("  {0}" -f $status)
    }
    catch {
        Add-Result -Item $Item -Url $Url -Path '' -Status 'failed' -Note $_.Exception.Message
        Write-Host ("  FAILED: {0}" -f $_.Exception.Message) -ForegroundColor Red
    }
}

# ---------------------------------------------------------------------------
# 1. Pianos
# ---------------------------------------------------------------------------

Invoke-ItemStep -Item 'Salamander Grand Piano (SFZ)' -Url 'https://github.com/sfzinstruments/SalamanderGrandPiano' -Action {
    $dest = Join-Path $Root 'Pianos\SalamanderGrandPiano'
    $marker = Join-Path $dest 'Salamander Grand Piano V3.sfz'
    $status = Get-ContentRepo -Url 'https://github.com/sfzinstruments/SalamanderGrandPiano.git' -Dest $dest -Marker $marker
    @{ Status = $status; Path = $dest; Note = '16 velocity layers, FLAC, 88 keys. Clone includes .git; content is about 750 MB.' }
}

Invoke-ItemStep -Item 'Splendid Grand Piano (SFZ)' -Url 'https://github.com/sfzinstruments/SplendidGrandPiano' -Action {
    $dest = Join-Path $Root 'Pianos\SplendidGrandPiano'
    $marker = Join-Path $dest 'Splendid Grand Piano.sfz'
    $status = Get-ContentRepo -Url 'https://github.com/sfzinstruments/SplendidGrandPiano.git' -Dest $dest -Marker $marker
    @{ Status = $status; Path = $dest; Note = '4 velocity layers, FLAC. Clone includes .git.' }
}

# ---------------------------------------------------------------------------
# 2. Drums: AVL Drumkits (two kits of the five offered)
# ---------------------------------------------------------------------------

$avlKits = @(
    @{ Zip = 'BLACK_PEARL_2023_repack.zip'; Sfz = 'BLACK_PEARL_2023_repack\Black_Pearl_2023_repack.sfz' },
    @{ Zip = 'RED_ZEPPELIN_2023_repack.zip'; Sfz = 'RED_ZEPPELIN_2023_repack\Red_Zeppelin_2023_repack.sfz' }
)
foreach ($kit in $avlKits) {
    $itemName = 'AVL Drumkit ' + [IO.Path]::GetFileNameWithoutExtension($kit.Zip)
    $itemUrl = 'https://www.bandshed.net/sounds/AVLDrumkits_SFZ/' + $kit.Zip
    $zipName = $kit.Zip
    $sfzRel = $kit.Sfz
    Invoke-ItemStep -Item $itemName -Url $itemUrl -Action {
        $destRoot = Join-Path $Root 'Drums\AVLDrumkits'
        $kitDir = Join-Path $destRoot ([IO.Path]::GetFileNameWithoutExtension($zipName))
        $zip = Join-Path $TempRoot $zipName
        $marker = Join-Path $destRoot $sfzRel
        if (Test-Path -LiteralPath $marker) {
            return @{ Status = 'skipped'; Path = $kitDir; Note = 'kit already extracted' }
        }
        Invoke-ContentDownload -Url $itemUrl -Path $zip -MinBytes 1000000 | Out-Null
        # The zip already carries its own kit folder, so expand into the parent.
        Expand-ZipContent -Zip $zip -Dest $destRoot -Marker $marker | Out-Null
        if (-not (Test-Path -LiteralPath $marker)) { throw ("expected SFZ missing after extract: {0}" -f $marker) }
        @{ Status = 'fetched'; Path = $kitDir; Note = 'one of the five AVL SFZ kits' }
    }
}

# ---------------------------------------------------------------------------
# 3. Drums: Salamander Drumkit (archive.org, tar.bz2, about 370 MB)
# ---------------------------------------------------------------------------

Invoke-ItemStep -Item 'Salamander Drumkit (SFZ)' -Url 'https://archive.org/download/SalamanderDrumkit/' -Action {
    $dest = Join-Path $Root 'Drums\SalamanderDrumkit'
    $archive = Join-Path $TempRoot 'salamanderDrumkit.tar.bz2'
    $existing = @(Get-ChildItem -LiteralPath $dest -Recurse -File -Filter '*.sfz' -ErrorAction SilentlyContinue)
    if ($existing.Count -gt 0) {
        return @{ Status = 'skipped'; Path = $dest; Note = ('kit already extracted ({0} SFZ files)' -f $existing.Count) }
    }
    Invoke-ContentDownload -Url 'https://archive.org/download/SalamanderDrumkit/salamanderDrumkit.tar.bz2' -Path $archive -MinBytes 100000000 | Out-Null
    $code = Expand-TarContent -Archive $archive -Dest $dest
    $sfz = @(Get-ChildItem -LiteralPath $dest -Recurse -File -Filter '*.sfz' -ErrorAction SilentlyContinue)
    if ($sfz.Count -eq 0) { throw ("no SFZ found after extraction (tar exit {0})" -f $code) }
    @{ Status = 'fetched'; Path = $dest; Note = ('archive.org item; {0} SFZ files' -f $sfz.Count) }
}

# ---------------------------------------------------------------------------
# 4. Drums: Fischer TR-808 samples and SFZ maps
# ---------------------------------------------------------------------------

Invoke-ItemStep -Item 'TR-808 Fischer samples (116 WAV)' -Url 'https://github.com/tidalcycles/sounds-tr808-fischer' -Action {
    $dest = Join-Path $Root 'Drums\TR808_Fischer\samples-tr808-fischer'
    $marker = Join-Path $dest 'bd8\BD0000.WAV'
    $status = Get-ContentRepo -Url 'https://github.com/tidalcycles/sounds-tr808-fischer.git' -Dest $dest -Marker $marker
    @{ Status = $status; Path = $dest; Note = 'Tidal sample set, 16-bit WAV' }
}

Invoke-ItemStep -Item 'TR-808 Fischer SFZ maps' -Url 'https://github.com/jlearman/sounds-tr808-fischer' -Action {
    $dest = Join-Path $Root 'Drums\TR808_Fischer\sfz-tr808-fischer'
    $marker = Join-Path $dest 'TR808.sfz'
    $status = Get-ContentRepo -Url 'https://github.com/jlearman/sounds-tr808-fischer.git' -Dest $dest -Marker $marker
    @{ Status = $status; Path = $dest; Note = 'SFZ maps over the same WAV folders (TR808.sfz, TR808_xfades.sfz)' }
}

# ---------------------------------------------------------------------------
# 5. GM: GeneralUser GS SoundFont
# ---------------------------------------------------------------------------

Invoke-ItemStep -Item 'GeneralUser GS SoundFont' -Url 'https://schristiancollins.com/generaluser.php' -Action {
    $dest = Join-Path $Root 'GM\GeneralUserGS'
    $sf2 = Join-Path $dest 'GeneralUser-GS.sf2'
    # The project page is a JavaScript app behind Cloudflare. The author's own
    # documentation links this repository, which holds the released .sf2.
    $url = 'https://raw.githubusercontent.com/mrbumpy409/GeneralUser-GS/main/GeneralUser-GS.sf2'
    $status = Invoke-ContentDownload -Url $url -Path $sf2 -MinBytes 30000000
    @{ Status = $status; Path = $dest; Note = 'v2.0.3. The download link lives in the page content; the page itself renders only in JavaScript.' }
}

# ---------------------------------------------------------------------------
# 6. Groove: Magenta Groove MIDI Dataset
# ---------------------------------------------------------------------------

Invoke-ItemStep -Item 'Magenta Groove MIDI dataset' -Url 'https://storage.googleapis.com/magentadata/datasets/groove/groove-v1.0.0-midionly.zip' -Action {
    $dest = Join-Path $Root 'Groove'
    $zip = Join-Path $TempRoot 'groove-v1.0.0-midionly.zip'
    $midi = Get-MidiCount -Path $dest
    if ($midi -ge 1000) {
        return @{ Status = 'skipped'; Path = $dest; Note = ('{0} MIDI files already extracted' -f $midi) }
    }
    Invoke-ContentDownload -Url 'https://storage.googleapis.com/magentadata/datasets/groove/groove-v1.0.0-midionly.zip' -Path $zip -MinBytes 3000000 | Out-Null
    $code = Expand-TarContent -Archive $zip -Dest $dest
    $after = Get-MidiCount -Path $dest
    if ($after -lt 1000) { throw ("only {0} MIDI files after extraction (tar exit {1})" -f $after, $code) }
    @{ Status = 'fetched'; Path = $dest; Note = ('{0} MIDI files; macOS Icon files skipped by tar, harmless' -f $after) }
}

# ---------------------------------------------------------------------------
# Summary
# ---------------------------------------------------------------------------

Write-Host ''
Write-Host '================ Content summary ================'
Write-Host 'MB is on disk and includes .git for the git clones.'
$script:Results |
    Select-Object Item, Status,
        @{ Name = 'Files'; Expression = { $_.Files } },
        @{ Name = 'MB'; Expression = { [Math]::Round($_.Bytes / 1MB, 1) } },
        Path |
    Format-Table -AutoSize | Out-String -Width 220 | Write-Host

$totalBytes = [int64]($script:Results | Measure-Object -Property Bytes -Sum).Sum
$failed = @($script:Results | Where-Object { $_.Status -eq 'failed' })
$midiTotal = Get-MidiCount -Path (Join-Path $Root 'Groove')

Write-Host ("Total: {0:N0} bytes ({1:N1} MB) across {2} items" -f $totalBytes, ($totalBytes / 1MB), $script:Results.Count)
Write-Host ("MIDI files under Groove: {0}" -f $midiTotal)
if ($failed.Count -gt 0) {
    Write-Host ("FAILED items: {0}" -f $failed.Count) -ForegroundColor Red
    foreach ($f in $failed) { Write-Host ("  {0}: {1}" -f $f.Item, $f.Note) -ForegroundColor Red }
    exit 1
}
Write-Host 'All items present.'
exit 0
