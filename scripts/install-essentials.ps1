#Requires -Version 5.1
<#
.SYNOPSIS
    Installs the Kantus Essentials free plugin pack from official sources only.

.DESCRIPTION
    Downloads the latest Windows x64 VST3 release archive from the official GitHub
    (or Codeberg) project for the items that publish binaries, copies the .vst3
    bundles into the VST3 root, and opens the official product page for the items
    that need an account or a form.

    Rules:
      * Official project pages and official release assets only. No mirrors.
      * Every item is skipped when it is already present under -Root, so running
        the script twice installs nothing twice.
      * Downloads and extraction happen in one throwaway temp folder, which is
        deleted at the end. Nothing outside that folder is ever removed.
      * Nothing is downloaded for an item whose VST3 is already installed.

.PARAMETER Root
    VST3 install root. Defaults to C:\Program Files\Common Files\VST3.

.PARAMETER Only
    Optional item ids, names, or the word "scan". Examples:
        -Only Surge,Vital
        -Only "Surge XT"
        -Only scan        # list what is installed, download nothing

.PARAMETER DryRun
    Report what would happen. Nothing is downloaded, copied, or opened.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\install-essentials.ps1

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\install-essentials.ps1 -Only scan
#>
[CmdletBinding()]
param(
    [string]$Root = 'C:\Program Files\Common Files\VST3',
    [switch]$UserSpace,
    [string[]]$Only,
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'

try {
    [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
} catch {
    # Older hosts without Tls12 still work with their default protocol.
}

# ---------------------------------------------------------------------------
# The pack. Keep this list in step with essentialsItems() in
# src/ui/EssentialsWindow.cpp (same names, same plugin hints).
#   Provider 'github' : latest release asset that is a Windows x64 zip.
#   Provider 'codeberg': same, through the official Codeberg release API.
#   Provider 'manual' : official page needs an account or a form.
# Hints are case insensitive wildcards matched against entries in -Root.
# An item counts as installed only when every hint matches an entry.
# ---------------------------------------------------------------------------
$Items = @(
    @{
        Id = 'surge-xt'
        Name = 'Surge XT'
        Role = 'Stock synth (Alchemy class), also drum hits'
        Page = 'https://surge-synthesizer.github.io/'
        Hints = @('Surge XT.vst3')
        Provider = 'github'
        Repo = 'surge-synthesizer/surge'
        Releases = 'https://github.com/surge-synthesizer/surge/releases'
        Prefer = 'pluginsonly'
    },
    @{
        Id = 'shortcircuit-xt'
        Name = 'Shortcircuit XT'
        Role = 'Deep sampler and drum kit host (SFZ, SF2, WAV)'
        Page = 'https://github.com/surge-synthesizer/shortcircuit-xt'
        Hints = @('Shortcircuit XT.vst3')
        Provider = 'github'
        Repo = 'surge-synthesizer/shortcircuit-xt'
        Releases = 'https://github.com/surge-synthesizer/shortcircuit-xt/releases'
        Prefer = ''
    },
    @{
        Id = 'vital'
        Name = 'Vital'
        Role = 'Wavetable synth'
        Page = 'https://vital.audio/'
        Hints = @('Vital.vst3')
        Provider = 'manual'
        Releases = 'https://vital.audio/'
    },
    @{
        Id = 'dexed'
        Name = 'Dexed'
        Role = 'FM synth (DX7)'
        Page = 'https://asb2m10.github.io/dexed/'
        Hints = @('Dexed.vst3')
        Provider = 'github'
        Repo = 'asb2m10/dexed'
        Releases = 'https://github.com/asb2m10/dexed/releases'
        Prefer = ''
    },
    @{
        Id = 'ob-xf'
        Name = 'OB-Xf'
        Role = 'Analog poly synth (OB-Xd family)'
        Page = 'https://github.com/surge-synthesizer/OB-Xf'
        Hints = @('OB-Xf.vst3')
        Provider = 'github'
        Repo = 'surge-synthesizer/OB-Xf'
        Releases = 'https://github.com/surge-synthesizer/OB-Xf/releases'
        Prefer = ''
    },
    @{
        Id = 'airwindows'
        Name = 'Airwindows'
        Role = 'Large effect set'
        Page = 'https://www.airwindows.com/consolidated/'
        Hints = @('Airwindows*.vst3')
        Provider = 'manual'
        Releases = 'https://github.com/airwindows/airwindows/releases'
    },
    @{
        Id = 'dragonfly-reverb'
        Name = 'Dragonfly Reverb'
        Role = 'Algorithmic reverbs (hall, room, plate, early)'
        Page = 'https://michaelwillis.github.io/dragonfly-reverb/'
        Hints = @('Dragonfly*.vst3')
        Provider = 'github'
        Repo = 'michaelwillis/dragonfly-reverb'
        Releases = 'https://github.com/michaelwillis/dragonfly-reverb/releases'
        Prefer = ''
    },
    @{
        Id = 'valhalla-free'
        Name = 'Valhalla Free'
        Role = 'Supermassive, Freq Echo, Space Modulator'
        Page = 'https://valhalladsp.com/shop/reverb/valhalla-supermassive/'
        Hints = @('ValhallaSupermassive*.vst3', 'ValhallaFreqEcho*.vst3', 'ValhallaSpaceModulator*.vst3')
        Provider = 'manual'
        Releases = 'https://valhalladsp.com/shop/reverb/valhalla-supermassive/'
    },
    @{
        Id = 'tal-free'
        Name = 'TAL Free'
        Role = 'NoiseMaker, Reverb-4, Chorus-LX, Vocoder'
        Page = 'https://tal-software.com/products/tal-noisemaker'
        Hints = @('TAL-NoiseMaker*.vst3', 'TAL-Reverb-4*.vst3', 'TAL-Chorus-LX*.vst3', 'TAL-Vocoder*.vst3')
        Provider = 'manual'
        Releases = 'https://tal-software.com/products/tal-noisemaker'
    },
    @{
        Id = 'geonkick'
        Name = 'Geonkick'
        Role = 'Percussion synth (kicks, snares, hats)'
        Page = 'https://quamplex.com/geonkick/'
        Hints = @('Geonkick.vst3')
        Provider = 'manual'
        Releases = 'https://codeberg.org/quamplex/geonkick/releases'
    },
    @{
        Id = 'mt-power-drum-kit-2'
        Name = 'MT Power Drum Kit 2'
        Role = 'Acoustic drum VST3 with grooves'
        Page = 'https://www.powerdrumkit.com/'
        Hints = @('MT*PowerDrumKit*.vst3')
        Provider = 'manual'
        Releases = 'https://www.powerdrumkit.com/'
    }
)

# ---------------------------------------------------------------------------
# Small helpers
# ---------------------------------------------------------------------------

function Write-Headline {
    param([string]$Text)
    Write-Host ''
    Write-Host $Text
    Write-Host ('-' * $Text.Length)
}

function Get-HintMatches {
    param([string]$InstallRoot, [string]$Pattern)

    if (-not (Test-Path -LiteralPath $InstallRoot)) {
        return @()
    }

    return @(Get-ChildItem -LiteralPath $InstallRoot -Force -ErrorAction SilentlyContinue |
             Where-Object { $_.Name -like $Pattern } |
             Select-Object -ExpandProperty Name)
}

function Test-ItemInstalled {
    param([hashtable]$Item, [string]$InstallRoot)

    if (-not (Test-Path -LiteralPath $InstallRoot)) {
        return $false
    }

    foreach ($hint in $Item.Hints) {
        if (@(Get-HintMatches -InstallRoot $InstallRoot -Pattern $hint).Count -eq 0) {
            return $false
        }
    }

    return $true
}

function Test-IsElevated {
    try {
        $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
        $principal = New-Object Security.Principal.WindowsPrincipal($identity)
        return $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
    } catch {
        return $false
    }
}

function Resolve-SelectedItems {
    param([hashtable[]]$AllItems, [string[]]$Names)

    if (-not $Names -or $Names.Count -eq 0) {
        return $AllItems
    }

    $selected = New-Object System.Collections.ArrayList
    foreach ($raw in $Names) {
        foreach ($piece in ($raw -split ',')) {
            $name = $piece.Trim()
            if ($name -eq '') {
                continue
            }

            $match = @($AllItems | Where-Object { $_.Id -ieq $name -or $_.Name -ieq $name })
            if ($match.Count -eq 0) {
                $match = @($AllItems | Where-Object { $_.Id -like "*$name*" -or $_.Name -like "*$name*" })
            }
            if ($match.Count -eq 0) {
                $valid = ($AllItems | ForEach-Object { $_.Id }) -join ', '
                throw "Unknown item '$name'. Valid ids: $valid"
            }

            foreach ($entry in $match) {
                if (-not $selected.Contains($entry)) {
                    [void]$selected.Add($entry)
                }
            }
        }
    }

    return @($selected)
}

# ---------------------------------------------------------------------------
# Release asset lookup
# ---------------------------------------------------------------------------

function Get-AssetScore {
    param([string]$Name, [string]$Prefer)

    $n = $Name.ToLowerInvariant()

    if ($n -notmatch '\.zip$') { return -1 }
    if ($n -match 'arm64|aarch64|armhf|macos|mac-|osx|linux|source|src|assets|sha256|md5|win32|i686|32bit') { return -1 }
    if ($n -notmatch 'win64|windows|win-|-win\.zip$') { return -1 }

    $score = 10
    if ($n -match 'win64|windows') { $score += 10 }
    if ($Prefer -ne '' -and $n.Contains($Prefer.ToLowerInvariant())) { $score += 50 }
    if ($n -match 'juce7|portable|installer') { $score -= 20 }

    return $score
}

function Find-ReleaseAsset {
    param([hashtable]$Item)

    $apiUri = if ($Item.Provider -eq 'codeberg') {
        "https://codeberg.org/api/v1/repos/$($Item.Repo)/releases?limit=5"
    } else {
        "https://api.github.com/repos/$($Item.Repo)/releases?per_page=5"
    }

    $headers = @{
        'User-Agent' = 'Kantus-Essentials-Script'
        'Accept'     = 'application/json'
    }

    $releases = Invoke-RestMethod -Uri $apiUri -Headers $headers -UseBasicParsing -TimeoutSec 60
    if ($null -eq $releases) {
        return $null
    }

    foreach ($release in @($releases)) {
        if ($release.draft -eq $true) {
            continue
        }

        $candidates = @()
        foreach ($asset in @($release.assets)) {
            $score = Get-AssetScore -Name $asset.name -Prefer $Item.Prefer
            if ($score -ge 0) {
                $candidates += [pscustomobject]@{
                    Name  = [string]$asset.name
                    Url   = [string]$asset.browser_download_url
                    Size  = [int64]$asset.size
                    Score = $score
                }
            }
        }

        if ($candidates.Count -gt 0) {
            return ($candidates | Sort-Object -Property @{ Expression = 'Score'; Descending = $true },
                                                          @{ Expression = { $_.Name.Length } } |
                    Select-Object -First 1)
        }
    }

    return $null
}

# ---------------------------------------------------------------------------
# Download and install
# ---------------------------------------------------------------------------

function Find-Vst3Bundles {
    param([string]$Path)

    $all = @(Get-ChildItem -LiteralPath $Path -Recurse -Force -ErrorAction SilentlyContinue |
             Where-Object { $_.Name -like '*.vst3' })

    # Keep only the outermost bundles; anything inside a bundle is its payload.
    $outer = @()
    foreach ($entry in ($all | Sort-Object { $_.FullName.Length })) {
        $nested = $false
        foreach ($parent in $outer) {
            if ($entry.FullName.StartsWith($parent.FullName + [IO.Path]::DirectorySeparatorChar,
                                          [StringComparison]::OrdinalIgnoreCase)) {
                $nested = $true
                break
            }
        }
        if (-not $nested) {
            $outer += $entry
        }
    }

    return $outer
}

function Install-ReleaseItem {
    param([hashtable]$Item, [string]$InstallRoot)

    $asset = Find-ReleaseAsset -Item $Item
    if ($null -eq $asset) {
        throw "no Windows x64 VST3 zip asset in the latest official release"
    }

    $temp = Join-Path ([IO.Path]::GetTempPath()) ('KantusEssentials_' + [guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $temp -Force | Out-Null

    try {
        $part = Join-Path $temp ($asset.Name + '.part')
        Write-Host ('  downloading {0} ({1:N1} MB)' -f $asset.Name, ($asset.Size / 1MB))
        Invoke-WebRequest -Uri $asset.Url -OutFile $part -UseBasicParsing -TimeoutSec 1800

        $length = (Get-Item -LiteralPath $part).Length
        if ($asset.Size -gt 0 -and $length -ne $asset.Size) {
            throw "download size mismatch: got $length bytes, expected $($asset.Size)"
        }
        if ($length -le 0) {
            throw 'download is empty'
        }

        $zip = Join-Path $temp $asset.Name
        Move-Item -LiteralPath $part -Destination $zip -Force

        $extract = Join-Path $temp 'extract'
        Expand-Archive -LiteralPath $zip -DestinationPath $extract -Force

        $bundles = @(Find-Vst3Bundles -Path $extract)
        if ($bundles.Count -eq 0) {
            throw "no .vst3 bundle inside $($asset.Name)"
        }

        if (-not (Test-Path -LiteralPath $InstallRoot)) {
            New-Item -ItemType Directory -Path $InstallRoot -Force | Out-Null
        }

        $copied = @()
        foreach ($bundle in $bundles) {
            $destination = Join-Path $InstallRoot $bundle.Name
            if (Test-Path -LiteralPath $destination) {
                Write-Host "  keeping existing $($bundle.Name)"
                continue
            }
            Copy-Item -LiteralPath $bundle.FullName -Destination $InstallRoot -Recurse -Force
            Write-Host "  copied $($bundle.Name)"
            $copied += $bundle.Name
        }

        if ($copied.Count -eq 0) {
            return 'bundles were already present'
        }

        return ($copied -join ', ')
    } finally {
        if (Test-Path -LiteralPath $temp) {
            Remove-Item -LiteralPath $temp -Recurse -Force -ErrorAction SilentlyContinue
        }
    }
}

# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------

if ($UserSpace -and -not $PSBoundParameters.ContainsKey('Root')) {
    $Root = Join-Path $env:LOCALAPPDATA 'Kantus\Plugins\VST3'
    if (-not $DryRun -and -not (Test-Path -LiteralPath $Root)) {
        New-Item -ItemType Directory -Force -Path $Root | Out-Null
    }
}

$Root = [IO.Path]::GetFullPath($Root)

$scanOnly = $false
if ($Only -and @($Only).Count -eq 1 -and $Only[0].Trim() -ieq 'scan') {
    $scanOnly = $true
    $Only = @()
}

$selected = @(Resolve-SelectedItems -AllItems $Items -Names $Only)

$modeText = 'install'
if ($DryRun) {
    $modeText = 'dry run (nothing is downloaded, copied, or opened)'
} elseif ($scanOnly) {
    $modeText = 'scan only'
} elseif ($UserSpace) {
    $modeText = 'user-space install (no elevation)'
}

Write-Host ''
Write-Host 'Kantus Essentials'
Write-Host ('Root  : {0}' -f $Root)
Write-Host ('Mode  : {0}' -f $modeText)
Write-Host ('Items : {0} of {1}' -f $selected.Count, $Items.Count)

if (-not $UserSpace -and -not $DryRun -and -not $scanOnly -and -not (Test-IsElevated)) {
    Write-Host ''
    Write-Host 'Note: this shell is not elevated. Writing to the VST3 root can fail.'
    Write-Host '      If a copy fails, run this script again from an elevated terminal.'
}

if ($scanOnly) {
    Write-Headline 'Installed plugins found under the root'
    $found = 0
    foreach ($item in $selected) {
        if (Test-ItemInstalled -Item $item -InstallRoot $Root) {
            $found++
            Write-Host ('  [x] {0}' -f $item.Name)
        } else {
            Write-Host ('  [ ] {0}' -f $item.Name)
        }
    }
    Write-Host ('{0} of {1} items installed.' -f $found, $selected.Count)
} else {
    $results = @()

    foreach ($item in $selected) {
        Write-Headline $item.Name
        Write-Host ('  {0}' -f $item.Role)

        if (Test-ItemInstalled -Item $item -InstallRoot $Root) {
            Write-Host '  already installed, skipping'
            $results += [pscustomobject]@{ Item = $item.Name; State = 'Already installed'; Detail = 'found under the root' }
            continue
        }

        if ($DryRun) {
            if ($item.Provider -eq 'manual') {
                $results += [pscustomobject]@{ Item = $item.Name; State = 'Would open page'; Detail = $item.Page }
            } else {
                $results += [pscustomobject]@{ Item = $item.Name; State = 'Would install'; Detail = 'latest official Windows x64 release' }
            }
            Write-Host '  dry run, nothing done'
            continue
        }

        if ($item.Provider -eq 'manual') {
            try {
                Start-Process -FilePath $item.Page | Out-Null
                Write-Host '  opened the official page in the browser'
                Write-Host '  download manually, then re-run -Only scan'
                $results += [pscustomobject]@{ Item = $item.Name; State = 'Manual'; Detail = $item.Page }
            } catch {
                Write-Host ('  could not open the page: {0}' -f $_.Exception.Message)
                $results += [pscustomobject]@{ Item = $item.Name; State = 'Manual'; Detail = $item.Page }
            }
            continue
        }

        try {
            $detail = Install-ReleaseItem -Item $item -InstallRoot $Root
            if (Test-ItemInstalled -Item $item -InstallRoot $Root) {
                $results += [pscustomobject]@{ Item = $item.Name; State = 'Installed'; Detail = $detail }
            } else {
                Write-Host '  copied files, but the expected VST3 name was not found'
                $results += [pscustomobject]@{ Item = $item.Name; State = 'Check manually'; Detail = "$detail; expected $($item.Hints -join ' or ')" }
            }
        } catch {
            Write-Host ('  automatic install failed: {0}' -f $_.Exception.Message)
            Write-Host '  falling back to the official page'
            try {
                Start-Process -FilePath $item.Releases | Out-Null
            } catch {
                Write-Host ('  could not open the release page: {0}' -f $_.Exception.Message)
            }
            Write-Host '  download manually, then re-run -Only scan'
            $results += [pscustomobject]@{ Item = $item.Name; State = 'Manual'; Detail = $item.Releases }
        }
    }

    Write-Headline 'Summary'
    $results | Format-Table -Property Item, State, Detail -AutoSize -Wrap |
        Out-String -Width 140 | Write-Host

    $installedNow = @($results | Where-Object { $_.State -eq 'Installed' }).Count
    $alreadyThere = @($results | Where-Object { $_.State -eq 'Already installed' }).Count
    $manual = @($results | Where-Object { $_.State -eq 'Manual' -or $_.State -eq 'Check manually' }).Count

    if ($DryRun) {
        $wouldInstall = @($results | Where-Object { $_.State -eq 'Would install' }).Count
        $wouldOpen = @($results | Where-Object { $_.State -eq 'Would open page' }).Count
        Write-Host ('{0} would install, {1} would open a page, {2} already present.' -f $wouldInstall, $wouldOpen, $alreadyThere)
        Write-Host 'Dry run finished: nothing was downloaded, copied, or opened.'
    } else {
        Write-Host ('{0} newly installed, {1} already present, {2} waiting for a manual download.' -f $installedNow, $alreadyThere, $manual)
    }
}

Write-Headline 'Scan'
Write-Host 'This script does not scan. Kantus rescans VST3 plugins on launch,'
Write-Host 'or use Rescan in the app. To list what this script can see:'
Write-Host '  powershell -ExecutionPolicy Bypass -File scripts\install-essentials.ps1 -Only scan'
Write-Host ''

exit 0
