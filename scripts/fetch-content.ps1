#Requires -Version 5.1
<#
.SYNOPSIS
    Fetches the Kantus SFZ, SF2 and groove content into the content root.

.DESCRIPTION
    Every library comes from its official vendor page or official GitHub release. The script
    writes the canonical layout that a .kpatch expects: SFZ/<Category>/<Library>/... Older
    installs in the first fetcher layout keep resolving through resources/content-aliases.json.

    The script is idempotent: an item whose marker file is already present is skipped and
    nothing is downloaded for it. It never deletes anything in the content root. The only
    files it overwrites are its own "*.part" downloads.

    -DryRun lists every item with its URL, target path, license and size, and downloads
    nothing. A real run of the Wave A libraries is several gigabytes, so it is the Owner who
    runs it.

    No accounts, no secrets, no forms. Every URL below is public.

.PARAMETER Root
    Content root. Defaults to %USERPROFILE%\Documents\Kantus\Content.

.PARAMETER Only
    Optional item ids or names, case insensitive, comma separated. Examples:
        -Only vsco2
        -Only "Osiris Piano",discord-gm

.PARAMETER DryRun
    Report what would happen. Nothing is downloaded, created or written.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts/fetch-content.ps1 -DryRun

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts/fetch-content.ps1 -Only salamander-grand-piano
#>
[CmdletBinding()]
param(
    [string]$Root = (Join-Path $env:USERPROFILE 'Documents\Kantus\Content'),
    [string[]]$Only,
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'

$UserAgent = 'Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/124.0.0.0 Safari/537.36'
$TempRoot = Join-Path ([IO.Path]::GetTempPath()) 'kantus-content'

# Windows' own bsdtar reads tar.bz2 and 7z. Run from Git Bash, a bare 'tar.exe' can resolve to
# Git's GNU tar, which reads neither 7z nor a drive-letter path, so name the system copy first.
$script:TarExe = Join-Path $env:SystemRoot 'System32\tar.exe'
if (-not (Test-Path -LiteralPath $script:TarExe)) { $script:TarExe = 'tar.exe' }

# ---------------------------------------------------------------------------
# The pack. One row per library. Fields:
#   Id        stable selector for -Only
#   Name      display name
#   Kind      repo (git clone), zip (download and expand), file (single download)
#   Url       official page or archive URL, shown in the dry run and the summary
#   CloneUrl  repository or file URL for Kind repo and file (official source)
#   Branch    branch to clone, empty for the default branch
#   Dest      target folder, relative to the content root, forward slashes
#   Marker    file that proves the item is complete, relative to Dest
#   Targets   canonical files the .kpatch library expects, relative to the content root.
#             The self test checks that every fetched alias row names one of these.
#   Renames   optional list of From/To pairs applied inside Dest after the clone or extract
#   SizeBytes expected download size. GitHub repository sizes come from the GitHub API on
#             26 Nov 2026; archive sizes come from an HTTP HEAD on the same day. Both are
#             estimates for a shallow clone and exact for the archives.
#   License   SPDX id, or NOASSERTION / UNVERIFIED with the reason
#   Note      what the item is, and any license action the Owner must take
# ---------------------------------------------------------------------------
$CoreItems = @(
    @{
        Id         = 'salamander-grand-piano'
        Name       = 'Salamander Grand Piano V3'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/SalamanderGrandPiano'
        CloneUrl   = 'https://github.com/sfzinstruments/SalamanderGrandPiano.git'
        Branch     = 'master'
        Dest       = 'SFZ/AcousticPianos/SalamanderGrandPiano'
        Marker     = 'SalamanderGrandPiano-V3.sfz'
        Targets    = @('SFZ/AcousticPianos/SalamanderGrandPiano/SalamanderGrandPiano-V3.sfz')
        Renames    = @(@{ From = 'Salamander Grand Piano V3.sfz'; To = 'SalamanderGrandPiano-V3.sfz' })
        SizeBytes  = [int64]730959 * 1024
        License    = 'NOASSERTION'
        Note       = '16 velocity layers, FLAC, 88 keys. GitHub reports no recognised license file; read the repository LICENSE before redistribution.'
    },
    @{
        Id         = 'splendid-grand-piano'
        Name       = 'Splendid Grand Piano'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/SplendidGrandPiano'
        CloneUrl   = 'https://github.com/sfzinstruments/SplendidGrandPiano.git'
        Branch     = 'master'
        Dest       = 'SFZ/AcousticPianos/SplendidGrandPiano'
        Marker     = 'SplendidGrandPiano.sfz'
        Targets    = @('SFZ/AcousticPianos/SplendidGrandPiano/SplendidGrandPiano.sfz')
        Renames    = @(@{ From = 'Splendid Grand Piano.sfz'; To = 'SplendidGrandPiano.sfz' })
        SizeBytes  = [int64]72763 * 1024
        License    = 'NOASSERTION'
        Note       = '4 velocity layers, FLAC. GitHub reports no license file; verify before redistribution.'
    },
    @{
        Id         = 'black-pearl-drumkit'
        Name       = 'AVL Drumkit Black Pearl'
        Kind       = 'zip'
        Url        = 'https://www.bandshed.net/sounds/AVLDrumkits_SFZ/BLACK_PEARL_2023_repack.zip'
        CloneUrl   = ''
        Branch     = ''
        Dest       = 'SFZ/Drums/BlackPearl'
        Marker     = 'BlackPearl.sfz'
        Targets    = @('SFZ/Drums/BlackPearl/BlackPearl.sfz')
        Renames    = @(@{ From = 'Black_Pearl_2023_repack.sfz'; To = 'BlackPearl.sfz' })
        InnerFolder = 'BLACK_PEARL_2023_repack'
        SizeBytes  = [int64]14176289
        License    = 'UNVERIFIED'
        Note       = 'One of the five AVL SFZ kits. The bandshed page does not state a machine readable license; verify before redistribution.'
    },
    @{
        Id         = 'red-zeppelin-drumkit'
        Name       = 'AVL Drumkit Red Zeppelin'
        Kind       = 'zip'
        Url        = 'https://www.bandshed.net/sounds/AVLDrumkits_SFZ/RED_ZEPPELIN_2023_repack.zip'
        CloneUrl   = ''
        Branch     = ''
        Dest       = 'SFZ/Drums/RedZeppelin'
        Marker     = 'RedZeppelin.sfz'
        Targets    = @('SFZ/Drums/RedZeppelin/RedZeppelin.sfz')
        Renames    = @(@{ From = 'Red_Zeppelin_2023_repack.sfz'; To = 'RedZeppelin.sfz' })
        InnerFolder = 'RED_ZEPPELIN_2023_repack'
        SizeBytes  = [int64]17853157
        License    = 'UNVERIFIED'
        Note       = 'One of the five AVL SFZ kits. The bandshed page does not state a machine readable license; verify before redistribution.'
    },
    @{
        Id         = 'salamander-drumkit'
        Name       = 'Salamander Drumkit'
        Kind       = 'zip'
        Url        = 'https://archive.org/download/SalamanderDrumkit/salamanderDrumkit.tar.bz2'
        CloneUrl   = ''
        Branch     = ''
        Dest       = 'SFZ/Drums/SalamanderDrumKit'
        Marker     = 'SalamanderDrumKit.sfz'
        Targets    = @('SFZ/Drums/SalamanderDrumKit/SalamanderDrumKit.sfz')
        Renames    = @(@{ From = 'ALL.sfz'; To = 'SalamanderDrumKit.sfz' })
        SizeBytes  = [int64]387611727
        License    = 'UNVERIFIED'
        Note       = 'archive.org item, tar.bz2. The item page does not state a machine readable license; verify before redistribution.'
    },
    @{
        Id         = 'tr808-fischer'
        Name       = 'TR-808 Fischer samples and SFZ maps'
        Kind       = 'repo'
        Url        = 'https://github.com/jlearman/sounds-tr808-fischer'
        CloneUrl   = 'https://github.com/jlearman/sounds-tr808-fischer.git'
        Branch     = 'main'
        Dest       = 'SFZ/Drums/TR808_Fischer'
        Marker     = 'TR808.sfz'
        Targets    = @('SFZ/Drums/TR808_Fischer/TR808.sfz')
        SizeBytes  = [int64]7906 * 1024
        License    = 'CC0-1.0'
        Note       = 'WAV folders and SFZ maps (TR808.sfz, TR808_xfades.sfz).'
    },
    @{
        Id         = 'generaluser-gs'
        Name       = 'GeneralUser GS SoundFont'
        Kind       = 'file'
        Url        = 'https://schristiancollins.com/generaluser.php'
        CloneUrl   = 'https://raw.githubusercontent.com/mrbumpy409/GeneralUser-GS/main/GeneralUser-GS.sf2'
        Branch     = ''
        Dest       = 'GM/GeneralUserGS'
        Marker     = 'GeneralUser-GS.sf2'
        Targets    = @('GM/GeneralUserGS/GeneralUser-GS.sf2')
        SizeBytes  = [int64]32319396
        License    = 'UNVERIFIED'
        Note       = 'v2.0.3. The project page is a JavaScript app; the author documents this repository. The distribution carries its own license text; verify before redistribution.'
    },
    @{
        Id         = 'magenta-groove'
        Name       = 'Magenta Groove MIDI dataset'
        Kind       = 'zip'
        Url        = 'https://storage.googleapis.com/magentadata/datasets/groove/groove-v1.0.0-midionly.zip'
        CloneUrl   = ''
        Branch     = ''
        Dest       = 'Groove'
        Marker     = ''
        MarkerMidiCount = 1000
        Targets    = @('Groove')
        SizeBytes  = [int64]3260318
        License    = 'CC-BY-4.0'
        Note       = 'Human drum performances for the Session Player Drummer. Attribution: Magenta Groove MIDI Dataset, Google Brain, CC-BY 4.0.'
    },

    # A .kpatch references these five Wave A libraries today, so their fetch steps ship with
    # F-01. The rest of Wave A is in $WaveAExtra below.
    @{
        Id         = 'jrhodes3d'
        Name       = 'jRhodes3d'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/jlearman.jRhodes3d'
        CloneUrl   = 'https://github.com/sfzinstruments/jlearman.jRhodes3d.git'
        Branch     = 'master'
        Dest       = 'SFZ/ElectricPianos/jRhodes3d'
        Marker     = 'jRhodes3d-st.sfz'
        Targets    = @(
            'SFZ/ElectricPianos/jRhodes3d/jRhodes3d-st.sfz',
            'SFZ/ElectricPianos/jRhodes3d/jRhodes3d-sv.sfz'
        )
        SizeBytes  = [int64]163055 * 1024
        License    = 'NOASSERTION'
        Note       = 'Jeff Learman, 3D Rhodes. GitHub reports NOASSERTION; keep the repository README attribution.'
    },
    @{
        Id         = 'gregsullivan-e-pianos'
        Name       = 'Greg Sullivan E-Pianos'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/GregSullivan.E-Pianos'
        CloneUrl   = 'https://github.com/sfzinstruments/GregSullivan.E-Pianos.git'
        Branch     = 'master'
        Dest       = 'SFZ/ElectricPianos/GregSullivanEPianos'
        Marker     = 'Wurlitzer EP200/Wurlitzer EP200.sfz'
        Targets    = @(
            'SFZ/ElectricPianos/GregSullivanEPianos/Wurlitzer EP200/Wurlitzer EP200.sfz',
            'SFZ/ElectricPianos/GregSullivanEPianos/CP80/CP80.sfz'
        )
        SizeBytes  = [int64]18787 * 1024
        License    = 'NOASSERTION'
        Note       = 'Wurlitzer EP200, CP80, Pianet T. GitHub reports NOASSERTION; keep the repository README attribution.'
    },
    @{
        Id         = 'vsco2'
        Name       = 'VSCO 2 Community Edition'
        Kind       = 'repo'
        Url        = 'https://github.com/sgossner/VSCO-2-CE/tree/SFZ'
        CloneUrl   = 'https://github.com/sgossner/VSCO-2-CE.git'
        Branch     = 'SFZ'
        Dest       = 'SFZ/Orchestral/VSCO2'
        Marker     = 'TrumpetSus.sfz'
        Targets    = @(
            'SFZ/Orchestral/VSCO2/TrumpetSus.sfz',
            'SFZ/Orchestral/VSCO2/FHornSus.sfz',
            'SFZ/Orchestral/VSCO2/CelloEnsSusVib.sfz',
            'SFZ/Orchestral/VSCO2/ViolinEnsSusVib.sfz',
            'SFZ/Orchestral/VSCO2/SViolinPizz.sfz',
            'SFZ/Orchestral/VSCO2/FluteSusVib.sfz',
            'SFZ/Orchestral/VSCO2/OrganLoud.sfz'
        )
        SizeBytes  = [int64]2334615 * 1024
        License    = 'CC0-1.0'
        Note       = 'The SFZ branch carries the official mappings beside the WAV samples. About 2.2 GB.'
    },
    @{
        Id         = 'double-bass'
        Name       = 'dSmolken double bass'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/dsmolken.double-bass'
        CloneUrl   = 'https://github.com/sfzinstruments/dsmolken.double-bass.git'
        Branch     = 'master'
        Dest       = 'SFZ/Bass/DoubleBass'
        Marker     = 'd_smolken_rubner_bass_arco.sfz'
        Targets    = @('SFZ/Bass/DoubleBass/d_smolken_rubner_bass_arco.sfz', 'SFZ/Bass/DoubleBass/d_smolken_rubner_bass_pizz.sfz')
        SizeBytes  = [int64]258967 * 1024
        License    = 'CC0-1.0'
        Note       = 'Rubner double bass, arco and pizz.'
    },
    @{
        Id         = 'mtg-solo-sax'
        Name       = 'MTG Solo Saxophones'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/MTG.SoloSax'
        CloneUrl   = 'https://github.com/sfzinstruments/MTG.SoloSax.git'
        Branch     = 'master'
        Dest       = 'SFZ/Winds/SoloSax'
        Marker     = 'MTG Solo Saxophones/MTG Tenor Sax.sfz'
        Targets    = @('SFZ/Winds/SoloSax/MTG Solo Saxophones/MTG Tenor Sax.sfz')
        SizeBytes  = [int64]102397 * 1024
        License    = 'CC-BY-4.0'
        Note       = 'Attribution: MTG Solo Saxophones, Music Technology Group, Universitat Pompeu Fabra, CC-BY 4.0.'
    }
)

# F-02 adds the remaining Wave A libraries here. Empty until then, so a dry run and every
# self test stay fast and complete for the items that exist.
$WaveAExtra = @(
    @{
        Id         = 'osiris-piano'
        Name       = 'Osiris Piano'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/Osiris_Piano'
        CloneUrl   = 'https://github.com/sfzinstruments/Osiris_Piano.git'
        Branch     = 'main'
        Dest       = 'SFZ/AcousticPianos/OsirisPiano'
        Marker     = 'Programs/01-natural.sfz'
        Targets    = @(
            'SFZ/AcousticPianos/OsirisPiano/Programs/01-natural.sfz',
            'SFZ/AcousticPianos/OsirisPiano/Programs/02-warm.sfz'
        )
        SizeBytes  = [int64]447596 * 1024
        License    = 'CC0-1.0'
        Note       = 'CC0 concert grand, used for the bright pop piano patch.'
    },
    @{
        Id         = 'black-and-blue-basses'
        Name       = 'Karoryfer Black and Blue Basses'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/karoryfer.black-and-blue-basses'
        CloneUrl   = 'https://github.com/sfzinstruments/karoryfer.black-and-blue-basses.git'
        Branch     = 'main'
        Dest       = 'SFZ/Bass/BlackAndBlueBasses'
        Marker     = 'Programs/01-darkblack_keysw.sfz'
        Targets    = @('SFZ/Bass/BlackAndBlueBasses/Programs/01-darkblack_keysw.sfz')
        SizeBytes  = [int64]984720 * 1024
        License    = 'CC0-1.0'
        Note       = 'Darkblack and Babyblue electric basses, used for the Precision Bass patches.'
    },
    @{
        Id         = 'black-and-green-guitars'
        Name       = 'Karoryfer Black and Green Guitars'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/karoryfer.black-and-green-guitars'
        CloneUrl   = 'https://github.com/sfzinstruments/karoryfer.black-and-green-guitars.git'
        Branch     = 'main'
        Dest       = 'SFZ/Guitars/BlackAndGreenGuitars'
        Marker     = 'Programs/01-green_keyswitch.sfz'
        Targets    = @('SFZ/Guitars/BlackAndGreenGuitars/Programs/01-green_keyswitch.sfz')
        SizeBytes  = [int64]454174 * 1024
        License    = 'CC0-1.0'
        Note       = 'Electric guitars, used for the clean electric guitar patches.'
    },
    @{
        Id         = 'naked-drums'
        Name       = 'Wilkinson Audio Naked Drums'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/WilkinsonAudio.NakedDrums'
        CloneUrl   = 'https://github.com/sfzinstruments/WilkinsonAudio.NakedDrums.git'
        Branch     = 'master'
        Dest       = 'SFZ/Drums/NakedDrums'
        Marker     = 'Wilkinson Audio/Naked Drums/Stereo/Naked Drums.sfz'
        Targets    = @('SFZ/Drums/NakedDrums/Wilkinson Audio/Naked Drums/Stereo/Naked Drums.sfz')
        SizeBytes  = [int64]1252039 * 1024
        License    = 'CC-BY-4.0'
        Note       = 'Attribution: Naked Drums by Wilkinson Audio, CC-BY 4.0. Used for the indie kit patch.'
    },
    @{
        Id         = 'virtuosity-drums'
        Name       = 'Virtuosity Drums'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/virtuosity_drums'
        CloneUrl   = 'https://github.com/sfzinstruments/virtuosity_drums.git'
        Branch     = 'master'
        Dest       = 'SFZ/Drums/Virtuosity'
        Marker     = 'Programs/01-basic-kit.sfz'
        Targets    = @('SFZ/Drums/Virtuosity/Programs/01-basic-kit.sfz')
        SizeBytes  = [int64]1197248 * 1024
        License    = 'CC0-1.0'
        Note       = 'Multi-mic drum kit. Used for the vintage soul kit patch.'
    },
    @{
        Id         = 'aliexpress-erhu'
        Name       = 'AliExpress Erhu'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/aliexpress-erhu'
        CloneUrl   = 'https://github.com/sfzinstruments/aliexpress-erhu.git'
        Branch     = 'main'
        Dest       = 'SFZ/Strings/Erhu'
        Marker     = 'Programs/02-erhu_long.sfz'
        Targets    = @('SFZ/Strings/Erhu/Programs/02-erhu_long.sfz')
        SizeBytes  = [int64]79661 * 1024
        License    = 'CC0-1.0'
        Note       = 'Erhu with keyswitches and vibrato control.'
    },
    @{
        Id         = 'steel-drum'
        Name       = 'jSteelDrum'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/jlearman.SteelDrum'
        CloneUrl   = 'https://github.com/sfzinstruments/jlearman.SteelDrum.git'
        Branch     = 'main'
        Dest       = 'SFZ/Mallets/SteelDrum'
        Marker     = 'jSteelDrum.sfz'
        Targets    = @('SFZ/Mallets/SteelDrum/jSteelDrum.sfz')
        SizeBytes  = [int64]38775 * 1024
        License    = 'Unlicense'
        Note       = 'Steel drum, public domain (Unlicense).'
    },
    @{
        Id         = 'discord-gm'
        Name       = 'Discord SFZ GM Bank'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/Discord-SFZ-GM-Bank'
        CloneUrl   = 'https://github.com/sfzinstruments/Discord-SFZ-GM-Bank.git'
        Branch     = 'master'
        Dest       = 'SFZ/GM/DiscordGM'
        Marker     = 'Discord GM/Discord GM Bank.sfz'
        Targets    = @(
            'SFZ/GM/DiscordGM/Discord GM/Discord GM Bank.sfz',
            'SFZ/GM/DiscordGM/Discord GM/Melodic/004-Honky-tonk Piano.sfz',
            'SFZ/GM/DiscordGM/Discord GM/Melodic/017-Drawbar Organ.sfz',
            'SFZ/GM/DiscordGM/Discord GM/Melodic/008-Clavinet.sfz',
            'SFZ/GM/DiscordGM/Discord GM/Melodic/025-Acoustic Guitar (nylon).sfz',
            'SFZ/GM/DiscordGM/Discord GM/Melodic/026-Acoustic Guitar (steel).sfz',
            'SFZ/GM/DiscordGM/Discord GM/Drums/041-Brush Kit.sfz'
        )
        SizeBytes  = [int64]179510 * 1024
        License    = 'NOASSERTION'
        Note       = 'General MIDI bank with drawbar organ, clavinet and a brush kit. GitHub reports no license; keep the repository README attribution.'
    },
    @{
        Id         = 'swirly-drums'
        Name       = 'Karoryfer Swirly Drums'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/karoryfer.swirly-drums'
        CloneUrl   = 'https://github.com/sfzinstruments/karoryfer.swirly-drums.git'
        Branch     = 'main'
        Dest       = 'SFZ/Drums/SwirlyDrums'
        Marker     = 'Programs/Basic_kit.sfz'
        Targets    = @(
            'SFZ/Drums/SwirlyDrums/Programs/Basic_kit.sfz',
            'SFZ/Drums/SwirlyDrums/Programs/Full_kit.sfz'
        )
        SizeBytes  = [int64]840413 * 1024
        License    = 'CC0-1.0'
        Note       = 'Brushed drum kit with hit-triggered snare stirs and flutters (CC0-1.0).'
    },
    @{
        Id         = 'ethan-winer-brushed-snare'
        Name       = 'Ethan Winer Snare Brushed (Hits and Rolls)'
        Kind       = 'zip'
        Url        = 'https://ethanwiner.com/snare_brushed.zip'
        CloneUrl   = ''
        Branch     = ''
        Dest       = 'SF2/Drums/EthanWinerBrushedSnare'
        Marker     = 'snare_brushed.sf2'
        Targets    = @('SF2/Drums/EthanWinerBrushedSnare/snare_brushed.sf2')
        InnerFolder = ''
        SizeBytes  = [int64]440449
        License    = 'UNVERIFIED'
        Note       = 'Royalty-free brushed snare hits and rolls SoundFont (https://ethanwiner.com/ewsf2.html). Verify archive terms before redistribution.'
    },
    @{
        Id         = 'karoryfer-pastabass'
        Name       = 'Karoryfer Pastabass (Squier Bass VI)'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/karoryfer.pastabass'
        CloneUrl   = 'https://github.com/sfzinstruments/karoryfer.pastabass.git'
        Branch     = 'master'
        Dest       = 'SFZ/Bass/Pastabass'
        Marker     = 'combo_platter.sfz'
        Targets    = @('SFZ/Bass/Pastabass/combo_platter.sfz')
        SizeBytes  = [int64]185000 * 1024
        License    = 'CC0-1.0'
        Note       = 'Squier Bass VI electric bass SFZ with articulations and release samples (CC0-1.0).'
    },
    @{
        Id         = 'karoryfer-shinyguitar'
        Name       = 'Karoryfer Shinyguitar (Archtop Electric)'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/karoryfer.shinyguitar'
        CloneUrl   = 'https://github.com/sfzinstruments/karoryfer.shinyguitar.git'
        Branch     = 'master'
        Dest       = 'SFZ/Guitars/Shinyguitar'
        Marker     = 'Programs/main.sfz'
        Targets    = @('SFZ/Guitars/Shinyguitar/Programs/main.sfz')
        SizeBytes  = [int64]125000 * 1024
        License    = 'CC0-1.0'
        Note       = 'Archtop jazz/clean hollowbody guitar SFZ with palm-mute and release mappings (CC0-1.0).'
    },
    @{
        Id         = 'karoryfer-bear-sax'
        Name       = 'Karoryfer Bear Sax & Bearcussion'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/karoryfer.bear-sax'
        CloneUrl   = 'https://github.com/sfzinstruments/karoryfer.bear-sax.git'
        Branch     = 'master'
        Dest       = 'SFZ/Winds/BearSax'
        Marker     = 'Programs/1-solo-mono.sfz'
        Targets    = @('SFZ/Winds/BearSax/Programs/1-solo-mono.sfz')
        SizeBytes  = [int64]160000 * 1024
        License    = 'CC0-1.0'
        Note       = '1926 Conn baritone saxophone and percussion SFZ (CC0-1.0).'
    },
    @{
        Id         = 'karoryfer-weresax'
        Name       = 'Karoryfer Weresax'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/karoryfer.weresax'
        CloneUrl   = 'https://github.com/sfzinstruments/karoryfer.weresax.git'
        Branch     = 'master'
        Dest       = 'SFZ/Winds/Weresax'
        Marker     = 'Programs/Sax.sfz'
        Targets    = @('SFZ/Winds/Weresax/Programs/Sax.sfz')
        SizeBytes  = [int64]98000 * 1024
        License    = 'CC0-1.0'
        Note       = 'Expressive hybrid saxophone SFZ with growl and filter layers (CC0-1.0).'
    },
    @{
        Id         = 'karoryfer-war-tuba'
        Name       = 'Karoryfer War Tuba'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/karoryfer.war-tuba'
        CloneUrl   = 'https://github.com/sfzinstruments/karoryfer.war-tuba.git'
        Branch     = 'master'
        Dest       = 'SFZ/Winds/WarTuba'
        Marker     = 'Programs/1-solo-legato.sfz'
        Targets    = @('SFZ/Winds/WarTuba/Programs/1-solo-legato.sfz')
        SizeBytes  = [int64]110000 * 1024
        License    = 'CC0-1.0'
        Note       = 'Low brass tuba SFZ for Balkan, orchestral, and jazz bass/horn beds (CC0-1.0).'
    },
    @{
        Id         = 'karoryfer-bigcat-cello'
        Name       = 'Karoryfer & Bigcat Cello (Cellofan)'
        Kind       = 'repo'
        Url        = 'https://github.com/sfzinstruments/karoryfer-bigcat.cello'
        CloneUrl   = 'https://github.com/sfzinstruments/karoryfer-bigcat.cello.git'
        Branch     = 'master'
        Dest       = 'SFZ/Strings/BigcatCello'
        Marker     = 'Programs/01- Bowed (velocity layer).sfz'
        Targets    = @('SFZ/Strings/BigcatCello/Programs/01- Bowed (velocity layer).sfz')
        SizeBytes  = [int64]295000 * 1024
        License    = 'CC0-1.0'
        Note       = 'Solo cello SFZ recorded by Kamila Borowiak in collaboration with Bigcat Instruments (CC0-1.0).'
    },
    @{
        Id         = 'freepats-world-percussion'
        Name       = 'FreePats World Percussion'
        Kind       = 'zip'
        Url        = 'https://github.com/freepats/world-percussion/releases/download/2020-09-05/WorldPercussion-SFZ+WAV-20200905.7z'
        Dest       = 'SFZ/Drums/FreePatsWorldPercussion'
        Marker     = 'WorldPercussion.sfz'
        Targets    = @('SFZ/Drums/FreePatsWorldPercussion/WorldPercussion.sfz')
        Renames    = @(@{ From = 'WorldPercussion 20200905.sfz'; To = 'WorldPercussion.sfz' })
        SizeBytes  = [int64]8749854
        Sha256     = '71a17639bd1884e9a1698de6f801770931e848e41b99a35aa6763f5a876663b2'
        License    = 'CC0-1.0'
        Note       = 'Hand percussion on keys 48-71: cajon, bongos, shakers, tambourine, clap, claves, castanets, congas, maracas and darbuka. Trust the SFZ over the README: key 63 is the low conga and 64 the high one. picture.jpg is CC-BY-4.0.'
    }
)


$Items = @($CoreItems) + @($WaveAExtra)

# ---------------------------------------------------------------------------
# Small helpers
# ---------------------------------------------------------------------------

$script:Results = New-Object 'System.Collections.Generic.List[object]'

function Get-ContentPath {
    param([string]$Relative)
    return Join-Path $Root ($Relative -replace '/', '\')
}

function Get-PathBytes {
    param([string]$Path)
    if (-not (Test-Path -LiteralPath $Path)) { return [int64]0 }
    $entry = Get-Item -LiteralPath $Path -Force
    if (-not $entry.PSIsContainer) { return [int64]$entry.Length }
    $all = @(Get-ChildItem -LiteralPath $Path -Recurse -File -Force -ErrorAction SilentlyContinue)
    if ($all.Count -eq 0) { return [int64]0 }
    return [int64](($all | Measure-Object -Property Length -Sum).Sum)
}

function Get-MidiCount {
    param([string]$Path)
    if (-not (Test-Path -LiteralPath $Path)) { return 0 }
    return @(Get-ChildItem -LiteralPath $Path -Recurse -File -Filter '*.mid' -ErrorAction SilentlyContinue).Count
}

function Select-Items {
    param($AllItems, [string[]]$Names)
    if (-not $Names -or $Names.Count -eq 0) { return $AllItems }
    $selected = New-Object System.Collections.ArrayList
    foreach ($raw in $Names) {
        foreach ($piece in ($raw -split ',')) {
            $name = $piece.Trim()
            if ($name -eq '') { continue }
            $match = @($AllItems | Where-Object { $_.Id -ieq $name -or $_.Name -ieq $name })
            if ($match.Count -eq 0) {
                $match = @($AllItems | Where-Object { $_.Id -like "*$name*" -or $_.Name -like "*$name*" })
            }
            if ($match.Count -eq 0) {
                $valid = ($AllItems | ForEach-Object { $_.Id }) -join ', '
                throw "Unknown item '$name'. Valid ids: $valid"
            }
            foreach ($entry in $match) {
                if (-not $selected.Contains($entry)) { [void]$selected.Add($entry) }
            }
        }
    }
    return @($selected)
}

function Invoke-Download {
    param([string]$Url, [string]$Path, [int64]$MinBytes = 1)
    if ((Test-Path -LiteralPath $Path) -and ((Get-Item -LiteralPath $Path).Length -ge $MinBytes)) {
        return 'cached'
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
    if ($Item -and $Item.ContainsKey('Sha256') -and $Item.Sha256 -ne '') {
        $actual = (Get-FileHash -LiteralPath $part -Algorithm SHA256).Hash.ToLowerInvariant()
        if ($actual -ne ([string]$Item.Sha256).ToLowerInvariant()) {
            Remove-Item -LiteralPath $part -Force -ErrorAction SilentlyContinue
            throw ("sha256 mismatch for {0}: expected {1}, got {2}" -f $Url, $Item.Sha256, $actual)
        }
    }
    Move-Item -LiteralPath $part -Destination $Path -Force
    return 'fetched'
}

function Invoke-RepoClone {
    param([string]$Url, [string]$Dest, [string]$Branch)
    $gitDir = Join-Path $Dest '.git'
    if (Test-Path -LiteralPath $gitDir) { return 'cached' }
    if (Test-Path -LiteralPath $Dest) {
        throw ("destination exists but is not a git clone, leaving it alone: {0}" -f $Dest)
    }
    if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
        throw 'git is not installed; cannot clone GitHub content'
    }
    $parent = Split-Path -Parent $Dest
    if ($parent) { New-Item -ItemType Directory -Force -Path $parent | Out-Null }
    Write-Host ("  cloning {0}" -f $Url)
    if ($Branch -ne '') {
        git clone --depth 1 --single-branch --branch $Branch $Url $Dest | Out-Null
    } else {
        git clone --depth 1 --single-branch $Url $Dest | Out-Null
    }
    if ($LASTEXITCODE -ne 0) { throw ("git clone failed with exit code {0}: {1}" -f $LASTEXITCODE, $Url) }
    if ($Item -and $Item.ContainsKey('Commit') -and $Item.Commit -ne '') {
        git -C $Dest fetch --depth 1 origin $Item.Commit | Out-Null
        if ($LASTEXITCODE -ne 0) { throw ("git could not fetch pinned commit {0}: {1}" -f $Item.Commit, $Url) }
        git -C $Dest checkout --detach $Item.Commit | Out-Null
        if ($LASTEXITCODE -ne 0) { throw ("git could not check out pinned commit {0}: {1}" -f $Item.Commit, $Url) }
    }
    return 'fetched'
}

function Expand-ArchiveContent {
    param([string]$Archive, [string]$Dest, [string]$InnerFolder)
    New-Item -ItemType Directory -Force -Path $Dest | Out-Null
    Write-Host ("  expanding {0}" -f (Split-Path -Leaf $Archive))
    Expand-Archive -LiteralPath $Archive -DestinationPath $Dest -Force
    if ($InnerFolder -ne '') {
        $inner = Join-Path $Dest $InnerFolder
        if (Test-Path -LiteralPath $inner) {
            Get-ChildItem -LiteralPath $inner -Force | ForEach-Object {
                Move-Item -LiteralPath $_.FullName -Destination $Dest -Force
            }
            Remove-Item -LiteralPath $inner -Recurse -Force
        }
    }
}

function Expand-TarContent {
    param([string]$Archive, [string]$Dest)
    New-Item -ItemType Directory -Force -Path $Dest | Out-Null
    Write-Host ("  extracting {0}" -f (Split-Path -Leaf $Archive))

    # List the entries first: an archive that names an absolute path or a parent segment
    # must never be unpacked over the content root.
    $entries = & $script:TarExe -tf $Archive 2>&1
    $listCode = $LASTEXITCODE
    if ($listCode -ne 0) {
        $entries | Select-Object -First 10 | ForEach-Object { Write-Host ("    tar: {0}" -f $_) }
        throw ("tar could not list the archive (exit {0}): {1}" -f $listCode, $Archive)
    }
    foreach ($entry in $entries) {
        $normalised = ([string]$entry).Replace('\', '/')
        if ($normalised.StartsWith('/') -or $normalised -match '(^|/)\.\.(/|$)') {
            throw ("archive entry escapes the content root: {0}" -f $entry)
        }
    }

    $output = & $script:TarExe -xf $Archive -C $Dest 2>&1
    $code = $LASTEXITCODE
    if ($code -ne 0) {
        $output | Select-Object -First 10 | ForEach-Object { Write-Host ("    tar: {0}" -f $_) }
        throw ("tar extraction failed (exit {0}): {1}" -f $code, $Archive)
    }
    return $code
}

function Apply-Renames {
    param([string]$Dest, $Renames)
    if (-not $Renames) { return }
    foreach ($rename in $Renames) {
        $old = Join-Path $Dest $rename.From
        $new = Join-Path $Dest $rename.To
        if ((Test-Path -LiteralPath $old) -and -not (Test-Path -LiteralPath $new)) {
            Move-Item -LiteralPath $old -Destination $new -Force
        }
    }
}

function Get-ContentAliases {
    if ($null -eq $script:ContentAliasesCache) {
        $script:ContentAliasesCache = @{}
        $aliasFile = Join-Path (Split-Path -Parent $PSScriptRoot) 'resources\content-aliases.json'
        if (Test-Path -LiteralPath $aliasFile) {
            try {
                $parsed = Get-Content -LiteralPath $aliasFile -Raw | ConvertFrom-Json
                foreach ($entry in $parsed.entries) {
                    if ($entry.canonical -and $entry.legacy) {
                        $script:ContentAliasesCache[[string]$entry.canonical] = @($entry.legacy | ForEach-Object { [string]$_ })
                    }
                }
            } catch {}
        }
    }
    return $script:ContentAliasesCache
}

function Resolve-ItemPresentPath {
    param($Item)
    $dest = Get-ContentPath $Item.Dest
    if ($Item.ContainsKey('MarkerMidiCount') -and $Item.MarkerMidiCount -gt 0) {
        if ((Get-MidiCount -Path $dest) -ge $Item.MarkerMidiCount) { return $dest }
    } elseif ($Item.Marker -eq '') {
        if (Test-Path -LiteralPath $dest) { return $dest }
    } else {
        $markerPath = Join-Path $dest ($Item.Marker -replace '/', '\')
        if (Test-Path -LiteralPath $markerPath) { return $dest }
    }

    if ($Item.ContainsKey('Targets') -and $Item.Targets) {
        $aliases = Get-ContentAliases
        foreach ($target in $Item.Targets) {
            $tKey = [string]$target
            if ($aliases.ContainsKey($tKey)) {
                foreach ($legacy in $aliases[$tKey]) {
                    $legacyPath = Get-ContentPath $legacy
                    if (Test-Path -LiteralPath $legacyPath) {
                        return (Split-Path -Parent $legacyPath)
                    }
                }
            }
        }
    }
    return $null
}

function Test-ItemPresent {
    param($Item)
    return ($null -ne (Resolve-ItemPresentPath $Item))
}

function Invoke-Item {
    param($Item)
    $presentPath = Resolve-ItemPresentPath $Item
    if ($null -ne $presentPath) { return @{ Status = 'present'; Path = $presentPath } }
    $dest = Get-ContentPath $Item.Dest

    switch ($Item.Kind) {
        'repo' {
            Invoke-RepoClone -Url $Item.CloneUrl -Dest $dest -Branch $Item.Branch | Out-Null
            Apply-Renames -Dest $dest -Renames $Item.Renames
            foreach ($target in $Item.Targets) {
                $file = Get-ContentPath $target
                if (-not (Test-Path -LiteralPath $file)) {
                    throw ("expected file missing after clone: {0}" -f $file)
                }
            }
            return @{ Status = 'fetched'; Path = $dest }
        }
        'zip' {
            $archive = Join-Path $TempRoot (Split-Path -Leaf $Item.Url)
            if (Test-Path -LiteralPath $archive) { Remove-Item -LiteralPath $archive -Force }
            Invoke-Download -Url $Item.Url -Path $archive -MinBytes 1000 | Out-Null
            if ($archive -match '\.(tar\.bz2|7z)$') {
                $code = Expand-TarContent -Archive $archive -Dest $dest
                $sfz = @(Get-ChildItem -LiteralPath $dest -Recurse -File -Filter '*.sfz' -ErrorAction SilentlyContinue)
                if ($sfz.Count -eq 0) { throw ("no SFZ found after extraction (tar exit {0})" -f $code) }
                $sourceDir = Split-Path -Parent $sfz[0].FullName
                if ($sourceDir -ne $dest) {
                    Get-ChildItem -LiteralPath $sourceDir -Force | ForEach-Object {
                        Move-Item -LiteralPath $_.FullName -Destination $dest -Force
                    }
                    Remove-Item -LiteralPath $sourceDir -Recurse -Force
                }
            } else {
                Expand-ArchiveContent -Archive $archive -Dest $dest -InnerFolder $Item.InnerFolder
            }
            Apply-Renames -Dest $dest -Renames $Item.Renames
            Remove-Item -LiteralPath $archive -Force -ErrorAction SilentlyContinue
            foreach ($target in $Item.Targets) {
                $file = Get-ContentPath $target
                if (-not (Test-Path -LiteralPath $file)) {
                    throw ("expected file missing after extract: {0}" -f $file)
                }
            }
            return @{ Status = 'fetched'; Path = $dest }
        }
        'file' {
            $file = Get-ContentPath ($Item.Dest + '/' + $Item.Marker)
            Invoke-Download -Url $Item.CloneUrl -Path $file -MinBytes 1000 | Out-Null
            return @{ Status = 'fetched'; Path = $dest }
        }
        default { throw ("unknown item kind: {0}" -f $Item.Kind) }
    }
}

# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------

$Root = [IO.Path]::GetFullPath($Root)
$selected = @(Select-Items -AllItems $Items -Names $Only)

$modeText = 'download'
if ($DryRun) { $modeText = 'dry run, nothing is downloaded, created or written' }

Write-Host ''
Write-Host 'Kantus Content'
Write-Host ('Root  : {0}' -f $Root)
Write-Host ('Mode  : {0}' -f $modeText)
Write-Host ('Items : {0} of {1}' -f $selected.Count, $Items.Count)

if ($DryRun) {
    Write-Host ''
    Write-Host 'Dry run: every library, its official URL, its target path, its license and its size.'
    Write-Host ''
    $rows = @()
    foreach ($item in $selected) {
        $present = Test-ItemPresent $item
        $targetPath = Get-ContentPath $item.Dest
        $rows += [pscustomobject]@{
            Id      = $item.Id
            Library = $item.Name
            State   = $(if ($present) { 'present' } else { 'missing' })
            License = $item.License
            MB      = [Math]::Round($item.SizeBytes / 1MB, 1)
            Pin     = $(if ($item.ContainsKey('Commit') -and $item.Commit -ne '') { $item.Commit } elseif ($item.ContainsKey('Sha256') -and $item.Sha256 -ne '') { $item.Sha256 } else { 'unpinned' })
            Url     = $item.Url
            Target  = $targetPath
        }
    }
    $rows | Format-Table -AutoSize -Wrap | Out-String -Width 240 | Write-Host

    $totalBytes = [int64]0
    $missingBytes = [int64]0
    $missingCount = 0
    foreach ($item in $selected) {
        $totalBytes += $item.SizeBytes
        if (-not (Test-ItemPresent $item)) {
            $missingBytes += $item.SizeBytes
            $missingCount++
        }
    }
    Write-Host ('Libraries: {0} total, {1} present, {2} missing.' -f $selected.Count, ($selected.Count - $missingCount), $missingCount)
    Write-Host ('Total size: {0:N1} MB ({1:N2} GB) across all selected libraries.' -f ($totalBytes / 1MB), ($totalBytes / 1GB))
    Write-Host ('Still to download: {0:N1} MB ({1:N2} GB).' -f ($missingBytes / 1MB), ($missingBytes / 1GB))
    Write-Host 'Sizes are GitHub repository sizes reported by the API on 26 Nov 2026, or exact archive sizes from an HTTP HEAD. A shallow clone is usually smaller.'
    Write-Host 'Dry run finished: nothing was downloaded, created or written.'
    exit 0
}

New-Item -ItemType Directory -Force -Path $Root | Out-Null
New-Item -ItemType Directory -Force -Path $TempRoot | Out-Null

foreach ($item in $selected) {
    Write-Host ''
    Write-Host ('[{0}] {1}' -f $item.Id, $item.Name)
    Write-Host ('  {0}' -f $item.Url)
    try {
        $outcome = Invoke-Item $item
        $bytes = Get-PathBytes $outcome.Path
        $script:Results.Add([pscustomobject]@{
                Id      = $item.Id
                Library = $item.Name
                Status  = $outcome.Status
                License = $item.License
                MB      = [Math]::Round($bytes / 1MB, 1)
                Path    = $outcome.Path
            })
        Write-Host ('  {0}, {1:N1} MB on disk' -f $outcome.Status, ($bytes / 1MB))
    } catch {
        $script:Results.Add([pscustomobject]@{
                Id      = $item.Id
                Library = $item.Name
                Status  = 'failed'
                License = $item.License
                MB      = 0
                Path    = $_.Exception.Message
            })
        Write-Host ('  FAILED: {0}' -f $_.Exception.Message) -ForegroundColor Red
    }
}

# The content root carries its own license record, so a copied content folder keeps it.
$licensePath = Join-Path $Root 'LICENSES.md'
$licenseLines = New-Object System.Collections.Generic.List[string]
$licenseLines.Add('# Kantus content licenses')
$licenseLines.Add('')
$licenseLines.Add('Written by scripts/fetch-content.ps1. One row per library actually present.')
$licenseLines.Add('')
$licenseLines.Add('| Library | License | Source | Note |')
$licenseLines.Add('|---|---|---|---|')
foreach ($item in $Items) {
    if (-not (Test-ItemPresent $item)) { continue }
    $licenseLines.Add(('| {0} | {1} | {2} | {3} |' -f $item.Name, $item.License, $item.Url, $item.Note))
}
$licenseLines.Add('')
$licenseLines.Add('CC-BY items keep the attribution in the Note column. NOASSERTION and UNVERIFIED items need the Owner check named in the Note before any redistribution.')
Set-Content -LiteralPath $licensePath -Value $licenseLines -Encoding UTF8

# The string and brass section files (VSCO2 parts stacked by key range) are built from the VSCO2
# folder fetched above. Skipped quietly when Python is not installed.
if (-not $DryRun -and (Get-Command py -ErrorAction SilentlyContinue)) {
    & py -I (Join-Path $PSScriptRoot 'make_sections.py') $Root
    if ($LASTEXITCODE -ne 0) { Write-Host 'make_sections.py failed; the section files were not rebuilt.' -ForegroundColor Yellow }

    # The patches name these files, so say when one is missing after the build step.
    $sectionTargets = @(
        'SFZ/Orchestral/VSCO2/Kantus_StringSection.sfz',
        'SFZ/Orchestral/VSCO2/Kantus_StringSectionQuiet.sfz',
        'SFZ/Orchestral/VSCO2/Kantus_BrassSection.sfz'
    )
    foreach ($target in $sectionTargets) {
        if (-not (Test-Path -LiteralPath (Join-Path $Root $target))) {
            Write-Host ('Section file missing: {0}' -f $target) -ForegroundColor Yellow
        }
    }
}

Write-Host ''
Write-Host '================ Content summary ================'
$script:Results |
    Select-Object Library, Status, License,
        @{ Name = 'MB'; Expression = { $_.MB } },
        Path |
    Format-Table -AutoSize | Out-String -Width 240 | Write-Host

$totalMb = [double]0
foreach ($row in $script:Results) { $totalMb += $row.MB }
$failed = @($script:Results | Where-Object { $_.Status -eq 'failed' })
Write-Host ('Total on disk: {0:N1} MB across {1} items' -f $totalMb, $script:Results.Count)
Write-Host ('Licenses written to {0}' -f $licensePath)
if ($failed.Count -gt 0) {
    Write-Host ('FAILED items: {0}' -f $failed.Count) -ForegroundColor Red
    foreach ($f in $failed) { Write-Host ('  {0}: {1}' -f $f.Library, $f.Path) -ForegroundColor Red }
    exit 1
}
Write-Host 'All selected items present.'
exit 0
