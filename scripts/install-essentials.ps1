#Requires -Version 5.1
<#
.SYNOPSIS
    Installs the Kantus Essentials free plugin pack from official sources only.

.DESCRIPTION
    Items with a public binary release (GitHub or Codeberg) are downloaded and copied into the
    VST3 root. Items that need an account, a form or a manual installer are guided: the script
    opens the vendor's official page, the Owner downloads and installs it, and Kantus detects
    the install afterwards.

    Rules:
      * Official project pages and official release assets only. No mirrors.
      * Every item is skipped when it is already present under -Root, so running the script
        twice installs nothing twice.
      * Downloads and extraction happen in one throwaway temp folder, which is deleted at the
        end. Nothing outside that folder is ever removed.
      * Nothing is downloaded for an item whose VST3 is already installed.
      * No purchases. Accounts only where access is free.

.PARAMETER Root
    VST3 install root. Defaults to C:\Program Files\Common Files\VST3.

.PARAMETER Only
    Optional item ids, names, or the word "scan". Examples:
        -Only Surge,Vital
        -Only "Surge XT"
        -Only scan        # list what is installed, download nothing

.PARAMETER DryRun
    Report what would happen. Nothing is downloaded, copied, or opened. No network access.

.PARAMETER Nightly
    Use the Surge XT nightly build from surge-synthesizer/surge instead of stable 1.3.4.
    Ignored by every other item.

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
    [switch]$DryRun,
    [switch]$NoBrowser,
    [switch]$Nightly
)

$ErrorActionPreference = 'Stop'

try {
    [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
} catch {
    # Older hosts without Tls12 still work with their default protocol.
}

# ---------------------------------------------------------------------------
# The pack. Keep this list in step with essentialsItems() in
# src/ui/EssentialsWindow.cpp (same names, same hints, same kind).
#
#   Kind 'auto'   : a public official binary release. Provider picks the source:
#                     github  the latest release asset of Repo
#                     codeberg the same through the Codeberg release API
#                     pinned  a fixed official asset URL, recorded with its date
#   Kind 'guided' : the vendor page needs an account or a manual installer. The script only
#                   opens the page; Kantus detects the install through Hints.
#
# A pinned asset is never a guess: the URL, size and date were checked on 26 Nov 2026.
# Hints are case insensitive wildcards matched against entries in -Root.
# An item counts as installed only when every hint matches an entry.
# ---------------------------------------------------------------------------
$Items = @(
    @{
        Id = 'surge-xt'
        Name = 'Surge XT'
        Role = 'Tier 1, workhorse hybrid synthesizer'
        Kind = 'auto'
        Page = 'https://surge-synthesizer.github.io/'
        Hints = @('Surge XT.vst3')
        Provider = 'pinned'
        Repo = 'surge-synthesizer/releases-xt'
        Releases = 'https://github.com/surge-synthesizer/releases-xt/releases'
        Pin = 'https://github.com/surge-synthesizer/releases-xt/releases/download/1.3.4/surge-xt-win64-1.3.4-pluginsonly.zip'
        PinSize = 49093875
        PinNote = 'Stable 1.3.4, published 11 Aug 2024'
        NightlyRepo = 'surge-synthesizer/surge'
        Prefer = 'pluginsonly'
    },
    @{
        Id = 'dexed'
        Name = 'Dexed'
        Role = 'Tier 1, FM synthesizer (classic DX7 EP, bells, bass)'
        Kind = 'auto'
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
        Role = 'Tier 1, analog poly synthesizer (OB-Xd family)'
        Kind = 'auto'
        Page = 'https://github.com/surge-synthesizer/OB-Xf'
        Hints = @('OB-Xf.vst3')
        Provider = 'github'
        Repo = 'surge-synthesizer/OB-Xf'
        Releases = 'https://github.com/surge-synthesizer/OB-Xf/releases'
        Prefer = ''
    },
    @{
        Id = 'shortcircuit-xt'
        Name = 'Shortcircuit XT'
        Role = 'Tier 1, multi-sampler and drum kit host (SFZ, SF2, WAV)'
        Kind = 'auto'
        Page = 'https://github.com/surge-synthesizer/shortcircuit-xt'
        Hints = @('Shortcircuit XT.vst3')
        Provider = 'pinned'
        Repo = 'surge-synthesizer/shortcircuit-xt'
        Releases = 'https://github.com/surge-synthesizer/shortcircuit-xt/releases'
        Pin = 'https://github.com/surge-synthesizer/shortcircuit-xt/releases/download/Nightly/shortcircuit-xt-win64-2026-11-24-fde2c0c9.zip'
        PinSize = 22668667
        PinNote = 'Nightly dated 2026-11-24, commit fde2c0c9; there is no stable tag'
        Prefer = ''
    },
    @{
        Id = 'odin2'
        Name = 'Odin 2'
        Role = 'Tier 1, dual-oscillator analog synth (official v2.4.1 installer)'
        Kind = 'guided'
        Page = 'https://github.com/TheWaveWarden/odin2'
        Hints = @('Odin2*.vst3')
        Provider = 'guided'
        Releases = 'https://github.com/TheWaveWarden/odin2/releases/tag/NightlyDevel'
        Detail = 'The official v2.4.1 Windows installer is Odin2.4.1WinInstaller.exe on the release page.'
    },
    @{
        Id = 'nam'
        Name = 'Neural Amp Modeler'
        Role = 'Tier 1, neural guitar and amp modeler'
        Kind = 'guided'
        Page = 'https://github.com/sdatkinson/NeuralAmpModelerPlugin/releases'
        Hints = @('NeuralAmpModeler*.vst3')
        Provider = 'guided'
        Releases = 'https://github.com/sdatkinson/NeuralAmpModelerPlugin/releases'
        Detail = 'Official GitHub release, manual installer.'
    },
    @{
        Id = 'vital'
        Name = 'Vital Basic'
        Role = 'Tier 2, spectral warping wavetable synth'
        Kind = 'guided'
        Page = 'https://vital.audio/'
        Hints = @('Vital.vst3')
        Provider = 'guided'
        Releases = 'https://vital.audio/'
        Detail = 'The free tier is called Vital Basic; a free account is required.'
    },
    @{
        Id = 'decent-sampler'
        Name = 'Decent Sampler'
        Role = 'Tier 2, free sample player for Decent Sampler and SFZ packs'
        Kind = 'guided'
        Page = 'https://www.decentsamples.com/product/decent-sampler-plugin/'
        Hints = @('DecentSampler*.vst3')
        Provider = 'guided'
        Releases = 'https://www.decentsamples.com/product/decent-sampler-plugin/'
        Detail = 'Official product page, direct download.'
    },
    @{
        Id = 'sforzando'
        Name = 'sforzando'
        Role = 'Tier 2, SFZ and SF2 player from Plogue'
        Kind = 'guided'
        Page = 'https://www.plogue.com/downloads.html'
        Hints = @('sforzando*.vst3')
        Provider = 'guided'
        Releases = 'https://www.plogue.com/downloads.html'
        Detail = 'Official Plogue downloads page; the free player is sforzando.'
    },
    @{
        Id = 'tyrell-n6'
        Name = 'Tyrell N6'
        Role = 'Tier 2, free analog synth from u-he'
        Kind = 'guided'
        Page = 'https://u-he.com/products/tyrelln6/'
        Hints = @('TyrellN6*.vst3')
        Provider = 'guided'
        Releases = 'https://u-he.com/products/tyrelln6/'
        Detail = 'Official u-he product page, free download.'
    },
    @{
        Id = 'mt-power-drum-kit-2'
        Name = 'MT Power Drum Kit 2'
        Role = 'Tier 2, free acoustic drum kit with patterns'
        Kind = 'guided'
        Page = 'https://www.powerdrumkit.com/'
        Hints = @('MT-PowerDrumKit*.vst3')
        Provider = 'guided'
        Releases = 'https://www.powerdrumkit.com/'
        Detail = 'Official product page, free download.'
    },
    @{
        Id = 'bbcso-discover'
        Name = 'BBC Symphony Orchestra Discover'
        Role = 'Tier 2, free orchestral section library (Spitfire account)'
        Kind = 'guided'
        Page = 'https://www.spitfireaudio.com/products/bbc-symphony-orchestra-discover'
        Hints = @('BBC Symphony Orchestra*.vst3')
        Provider = 'guided'
        Releases = 'https://www.spitfireaudio.com/products/bbc-symphony-orchestra-discover'
        Detail = 'Free with a Spitfire Audio account. Replaces Spitfire LABS in the pack.'
    },
    @{
        Id = 'sinefactory'
        Name = 'SINEfactory'
        Role = 'Tier 2, free SINE player instruments (Orchestral Tools account)'
        Kind = 'guided'
        Page = 'https://www.orchestraltools.com/sinefactory'
        Hints = @('SINEfactory*.vst3')
        Provider = 'guided'
        Releases = 'https://www.orchestraltools.com/sinefactory'
        Detail = 'Free with an Orchestral Tools account.'
    },
    @{
        Id = 'komplete-start'
        Name = 'Komplete Start'
        Role = 'Tier 2, free Komplete bundle (Native Instruments account)'
        Kind = 'guided'
        Page = 'https://www.native-instruments.com/products/komplete-start'
        Hints = @('Kontakt*.vst3')
        Provider = 'guided'
        Releases = 'https://www.native-instruments.com/products/komplete-start'
        Detail = 'Free with a Native Instruments account. Installs Kontakt and the free instruments.'
    },
    @{
        Id = 'halion-sonic-7'
        Name = 'HALion Sonic 7'
        Role = 'Tier 2, free sample player (Steinberg ID)'
        Kind = 'guided'
        Page = 'https://www.steinberg.net/vst-instruments/halion/'
        Hints = @('HALion Sonic*.vst3')
        Provider = 'guided'
        Releases = 'https://www.steinberg.net/vst-instruments/halion/'
        Detail = 'Free with a Steinberg ID. HALion Sonic 7 SE is the free tier.'
    },
    @{
        Id = 'tal-noisemaker'
        Name = 'TAL-NoiseMaker'
        Role = 'Tier 2, virtual analog synth, legacy v4.7.0'
        Kind = 'guided'
        Page = 'https://tal-software.com/products/tal-noisemaker'
        Hints = @('TAL-NoiseMaker*.vst3')
        Provider = 'guided'
        Releases = 'https://tal-software.com/products/tal-noisemaker'
        Detail = 'Free download. The page still offers the legacy v4.7.0 under Older version (checked 26 Nov 2026).'
    },
    @{
        Id = 'valhalla-supermassive'
        Name = 'Valhalla Supermassive'
        Role = 'Tier 2, expansive ambient reverbs and space delays'
        Kind = 'guided'
        Page = 'https://valhalladsp.com/shop/reverb/valhalla-supermassive/'
        Hints = @('ValhallaSupermassive*.vst3')
        Provider = 'guided'
        Releases = 'https://valhalladsp.com/shop/reverb/valhalla-supermassive/'
        Detail = 'Official Valhalla DSP page, free download.'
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
    param([hashtable]$Item, [string]$Repo = '')

    $repository = if ($Repo -ne '') { $Repo } else { $Item.Repo }

    $apiUri = if ($Item.Provider -eq 'codeberg') {
        "https://codeberg.org/api/v1/repos/$repository/releases?limit=5"
    } else {
        "https://api.github.com/repos/$repository/releases?per_page=5"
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

function Install-ArchiveItem {
    param(
        [hashtable]$Item,
        [string]$InstallRoot,
        [string]$Url,
        [string]$Label,
        [int64]$ExpectedSize = 0
    )

    $temp = Join-Path ([IO.Path]::GetTempPath()) ('KantusEssentials_' + [guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $temp -Force | Out-Null

    try {
        $name = [IO.Path]::GetFileName(([Uri]$Url).AbsolutePath)
        if ($name -eq '') { throw "cannot read the asset name from $Url" }

        $part = Join-Path $temp ($name + '.part')
        Write-Host ('  downloading {0} ({1})' -f $name, $Label)
        Invoke-WebRequest -Uri $Url -OutFile $part -UseBasicParsing -TimeoutSec 1800

        $length = (Get-Item -LiteralPath $part).Length
        if ($ExpectedSize -gt 0 -and $length -ne $ExpectedSize) {
            throw "download size mismatch: got $length bytes, expected $ExpectedSize"
        }
        if ($length -le 0) {
            throw 'download is empty'
        }

        $zip = Join-Path $temp $name
        Move-Item -LiteralPath $part -Destination $zip -Force

        $extract = Join-Path $temp 'extract'
        Expand-Archive -LiteralPath $zip -DestinationPath $extract -Force

        $bundles = @(Find-Vst3Bundles -Path $extract)
        if ($bundles.Count -eq 0) {
            throw "no .vst3 bundle inside $name"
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

<# The asset an automatic item installs: a pinned official URL, the Surge XT nightly when
    -Nightly is set, or the newest official release asset. Returns $null when none is found. #>
function Resolve-AutomaticAsset {
    param([hashtable]$Item)

    if ($Item.Provider -eq 'pinned') {
        if ($Nightly -and $Item.ContainsKey('NightlyRepo') -and $Item.NightlyRepo -ne '') {
            $asset = Find-ReleaseAsset -Item $Item -Repo $Item.NightlyRepo
            if ($null -eq $asset) {
                throw ('no Windows x64 zip asset in the nightly release of ' + $Item.NightlyRepo)
            }
            return @{ Url = $asset.Url; Label = ('nightly ' + $asset.Name); Size = $asset.Size }
        }

        return @{ Url = $Item.Pin; Label = $Item.PinNote; Size = $Item.PinSize }
    }

    $asset = Find-ReleaseAsset -Item $Item
    if ($null -eq $asset) {
        throw 'no Windows x64 VST3 zip asset in the latest official release'
    }

    return @{ Url = $asset.Url; Label = ('release ' + $asset.Name); Size = $asset.Size }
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
if ($Nightly) {
    Write-Host 'Nightly: on, Surge XT comes from surge-synthesizer/surge instead of stable 1.3.4'
}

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
            $results += [pscustomobject]@{ Item = $item.Name; Kind = $item.Kind; State = 'Already installed'; Detail = 'found under the root' }
            continue
        }

        if ($DryRun) {
            if ($item.Kind -eq 'guided') {
                $results += [pscustomobject]@{ Item = $item.Name; Kind = $item.Kind; State = 'Would open page'; Detail = $item.Page }
            } elseif ($item.Provider -eq 'pinned') {
                $detail = if ($Nightly -and $item.ContainsKey('NightlyRepo') -and $item.NightlyRepo -ne '') {
                    'nightly from ' + $item.NightlyRepo
                } else {
                    $item.Pin
                }
                $results += [pscustomobject]@{ Item = $item.Name; Kind = $item.Kind; State = 'Would install'; Detail = $detail }
            } else {
                $results += [pscustomobject]@{ Item = $item.Name; Kind = $item.Kind; State = 'Would install'; Detail = ('latest official Windows x64 release of ' + $item.Repo) }
            }
            Write-Host '  dry run, nothing done'
            continue
        }

        if ($item.Kind -eq 'guided') {
            try {
                if (-not $NoBrowser) {
                    Start-Process -FilePath $item.Page | Out-Null
                    Write-Host '  opened the official page in the browser'
                } else {
                    Write-Host "  manual page skipped (-NoBrowser): $($item.Page)"
                }
                if ($item.ContainsKey('Detail') -and $item.Detail -ne '') {
                    Write-Host ('  ' + $item.Detail)
                }
                Write-Host '  download manually, then re-run -Only scan'
                $results += [pscustomobject]@{ Item = $item.Name; Kind = $item.Kind; State = 'Guided'; Detail = $item.Page }
            } catch {
                Write-Host ('  could not open the page: {0}' -f $_.Exception.Message)
                $results += [pscustomobject]@{ Item = $item.Name; Kind = $item.Kind; State = 'Guided'; Detail = $item.Page }
            }
            continue
        }

        try {
            $asset = Resolve-AutomaticAsset -Item $item
            $detail = Install-ArchiveItem -Item $item -InstallRoot $Root -Url $asset.Url -Label $asset.Label -ExpectedSize $asset.Size
            if (Test-ItemInstalled -Item $item -InstallRoot $Root) {
                $results += [pscustomobject]@{ Item = $item.Name; Kind = $item.Kind; State = 'Installed'; Detail = $detail }
            } else {
                Write-Host '  copied files, but the expected VST3 name was not found'
                $results += [pscustomobject]@{ Item = $item.Name; Kind = $item.Kind; State = 'Check manually'; Detail = "$detail; expected $($item.Hints -join ' or ')" }
            }
        } catch {
            Write-Host ('  automatic install failed: {0}' -f $_.Exception.Message)
            if (-not $NoBrowser) {
                Write-Host '  falling back to the official page'
                try {
                    Start-Process -FilePath $item.Releases | Out-Null
                } catch {
                    Write-Host ('  could not open the release page: {0}' -f $_.Exception.Message)
                }
            } else {
                Write-Host "  release page (-NoBrowser): $($item.Releases)"
            }
            Write-Host '  download manually, then re-run -Only scan'
            $results += [pscustomobject]@{ Item = $item.Name; Kind = $item.Kind; State = 'Guided'; Detail = $item.Releases }
        }
    }

    Write-Headline 'Summary'
    $results | Format-Table -Property Item, Kind, State, Detail -AutoSize -Wrap |
        Out-String -Width 160 | Write-Host

    $installedNow = @($results | Where-Object { $_.State -eq 'Installed' }).Count
    $alreadyThere = @($results | Where-Object { $_.State -eq 'Already installed' }).Count
    $guided = @($results | Where-Object { $_.State -eq 'Guided' -or $_.State -eq 'Check manually' }).Count

    if ($DryRun) {
        $wouldInstall = @($results | Where-Object { $_.State -eq 'Would install' }).Count
        $wouldOpen = @($results | Where-Object { $_.State -eq 'Would open page' }).Count
        Write-Host ('{0} would install, {1} would open a page, {2} already present.' -f $wouldInstall, $wouldOpen, $alreadyThere)
        Write-Host 'Dry run finished: nothing was downloaded, copied, or opened.'
    } else {
        Write-Host ('{0} newly installed, {1} already present, {2} waiting for a manual download.' -f $installedNow, $alreadyThere, $guided)
    }
}

Write-Headline 'Scan'
Write-Host 'This script does not scan. Kantus rescans VST3 plugins on launch,'
Write-Host 'or use Rescan in the app. To list what this script can see:'
Write-Host '  powershell -ExecutionPolicy Bypass -File scripts\install-essentials.ps1 -Only scan'
Write-Host ''

exit 0
