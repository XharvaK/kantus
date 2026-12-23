param(
    [switch]$Force,
    # Tracy is only needed when the build is configured with -DKANTUS_TRACY=ON.
    [switch]$Tracy
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$ThirdParty = Join-Path $Root "third_party"
New-Item -ItemType Directory -Force -Path $ThirdParty | Out-Null

$Deps = @(
    @{
        Name = "JUCE"
        Url = "https://github.com/juce-framework/JUCE.git"
        Commit = "7ff644f65d7daa1428c34b9738ebb5c449dc9172"
    },
    @{
        Name = "tracktion_engine"
        Url = "https://github.com/Tracktion/tracktion_engine.git"
        Commit = "c6293127cdc0a8488aea2ae0907f4709ee89c228"
    },
    @{
        Name = "asio"
        Url = "https://github.com/audiosdk/asio.git"
        Commit = "496a0765b8bb9c26f764f22f9a9712a937177db2"
    },
    @{
        Name = "rubberband"
        Url = "https://github.com/breakfastquay/rubberband.git"
        Commit = "1d95888bec3ae0a17c0c4af791810d5a63f6bc35"
    },
    @{
        Name = "libebur128"
        Url = "https://github.com/jiixyj/libebur128.git"
        Commit = "67b33abe1558160ed76ada1322329b0e9e058b02"
    },
    @{
        Name = "lame"
        Url = "https://github.com/auphonic/lame.git"
        Commit = "7d3e1a652281952f20c7e11806aef3f837f9b51d"
    },
    # ARA 2 SDK, host side. Melodyne's ARA editor needs this at compile time;
    # it is fetched rather than committed because the repository is public.
    @{
        Name = "ARA_SDK"
        Url = "https://github.com/Celemony/ARA_SDK.git"
        Commit = "0005c532bb03eb210e7bb490329fc6d7ba1792c7"
        # ARA_API and ARA_Library are git submodules of the SDK repository.
        Submodules = $true
    }
)

# Tracy is a profiling-only dependency: pinned release v0.15.0, fetched only with -Tracy.
if ($Tracy) {
    $Deps += @{
        Name = "tracy"
        Url = "https://github.com/wolfpld/tracy.git"
        Commit = "f2a4f2529e7e71844c9e434b877770a21ecf7587"
    }
}

function Invoke-Git {
    param([string]$Dir, [string[]]$GitArgs)
    $prev = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    try {
        & git -C $Dir @GitArgs
    } finally {
        $ErrorActionPreference = $prev
    }
}

foreach ($dep in $Deps) {
    $dest = Join-Path $ThirdParty $dep.Name
    if ($Force -and (Test-Path $dest)) {
        Remove-Item -Recurse -Force $dest
    }
    if (-not (Test-Path (Join-Path $dest ".git"))) {
        New-Item -ItemType Directory -Force -Path $dest | Out-Null
        Invoke-Git $dest @("init", "-q") | Out-Null
        Invoke-Git $dest @("remote", "add", "origin", $dep.Url) | Out-Null
    }
    $current = (Invoke-Git $dest @("rev-parse", "--verify", "HEAD") 2>$null)
    if ($LASTEXITCODE -ne 0 -or $current -ne $dep.Commit) {
        Write-Host "Fetching $($dep.Name) @ $($dep.Commit)..."
        Invoke-Git $dest @("fetch", "--depth", "1", "origin", $dep.Commit)
        if ($LASTEXITCODE -ne 0) {
            throw "Failed to fetch $($dep.Name) at $($dep.Commit)"
        }
        Invoke-Git $dest @("checkout", "--force", "FETCH_HEAD")
        if ($LASTEXITCODE -ne 0) {
            throw "Failed to checkout $($dep.Name) at $($dep.Commit)"
        }
    } else {
        Write-Host "$($dep.Name) already at $($dep.Commit)"
    }

    if ($dep.Submodules) {
        # Shallow submodule clones, pinned by the superproject commit.
        $probe = Join-Path $dest "ARA_API\ARAInterface.h"
        if (-not (Test-Path $probe)) {
            Write-Host "Fetching submodules for $($dep.Name)..."
            # Only the headers and host dispatch library; the example projects
            # are large and this host does not build them.
            Invoke-Git $dest @("submodule", "update", "--init", "--depth", "1", "ARA_API", "ARA_Library")
            if ($LASTEXITCODE -ne 0) {
                throw "Failed to fetch submodules for $($dep.Name)"
            }
        }
    }
}

# Local patches for pinned dependencies. Each patch is applied once and left in
# the checkout; rerunning the script detects an already-applied patch.
$patches = @(
    @{
        Dep = "JUCE"
        File = "juce-ara-factory-module-pin.patch"
        Why = "pin the plugin module while an ARA factory exists"
    },
    @{
        Dep = "JUCE"
        File = "juce-undo-by-child.patch"
        Why = "undo adding, removing and moving by the child itself, not by an index that may have shifted"
    },
    @{
        Dep = "JUCE"
        File = "juce-slider-keys-are-drags.patch"
        Why = "a slider moved with the arrow keys says when that starts and ends, so it is one undo step of its own"
    },
    @{
        Dep = "JUCE"
        File = "juce-stop-thread-priority.patch"
        Why = "a low priority thread that is asked to stop gets the time to do so on a busy computer, instead of being killed"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-monitor-while-recording.patch"
        Why = "hearing the input can be switched on and off without ending the recording"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-short-cycle-recording.patch"
        Why = "a cycle of one fast bar, or one beat, can be recorded in"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-relative-path-missing-edit.patch"
        Why = "store absolute source paths while the project file is missing"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-track-midi-in-render.patch"
        Why = "build saved track MIDI routing in offline renders"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-midi-region-params.patch"
        Why = "play MIDI region transpose, velocity, delay and quantize in renders"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-rack-multiout.patch"
        Why = "share a multi-out rack with exact channel maps and keep muted key sources alive"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-airwindows-safety.patch"
        Why = "unique Airwindows parameter IDs and a non-blocking, bounds-safe state restore"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-fx-rt-safety.patch"
        Why = "clear IR convolution on undo to empty and pre-allocate Chorus delay buffer"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-node-memory-sharing.patch"
        Why = "propagate ShareOutputBuffer::no through pass-through graph nodes for safe memory sharing"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-sanitise-and-midi-reserve.patch"
        Why = "check isfinite in sanitise, skip PluginNode sanitise for self-sanitising plugins, and reserve MIDI capacity"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-lockfree-meters.patch"
        Why = "make LevelMeasurer audio-thread updates lock-free via atomic sequence rings"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-record-rt-safety.patch"
        Why = "skip Tracktion retrospective capture when disabled and avoid audio-thread recording buffer reallocations"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-internal-bypass.patch"
        Why = "let self-crossfading built-in plugins process bypassed without a duplicate LatencyProcessor"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-midi-take-lap.patch"
        Why = "mark each recorded MIDI take with the cycle lap it came from"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-record-mute.patch"
        Why = "keep a track's old audio silent where a recording goes over it"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-midi-loop-controllers.patch"
        Why = "play a looped region's pedal and bends in time, and a trimmed region's latest pedal"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-deleted-region-curve.patch"
        Why = "let a parameter go of a region's curve that is deleted with its track, so undo can bring both back"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-output-by-track.patch"
        Why = "remember the track an output goes to, not its number, which changes as tracks come and go"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-undoable-bus-names.patch"
        Why = "undo gives a bus its old name back, and a list of names that undo took away is not written to"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-loop-range-race.patch"
        Why = "the audio thread never divides by the length of a loop that is just being set or taken away"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-undone-input-track.patch"
        Why = "undoing a track that other tracks listen to frees the playback graph first, so clearing that graph cannot wait for itself"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-arm-before-record.patch"
        Why = "arming a track and recording at once no longer starts the recording again inside the count-in, and a graph rebuilt while recording lets nothing of a silenced track through"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-saving-is-no-undo-step.patch"
        Why = "a save writes down the settings of the plugins without a step to undo, so it never takes Redo away, and so does the first look at a recording's warp markers"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-app-stages.patch"
        Why = "a stage behind each track's effects and one before the master play the lead-ins"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-offset-across-tempo.patch"
        Why = "a region that was cut or trimmed past a tempo change plays the beats it shows"
    },
    @{
        Dep = "tracktion_engine"
        File = "tracktion-plain-effect-names.patch"
        Why = "four of the engine's effects go by the names the effects list gives them"
    }
)

foreach ($entry in $patches) {
    $depDir = Join-Path $ThirdParty $entry.Dep
    $patchFile = Join-Path $Root (Join-Path "scripts\patches" $entry.File)

    if (-not (Test-Path $patchFile) -or -not (Test-Path (Join-Path $depDir ".git"))) {
        continue
    }

    Invoke-Git $depDir @("apply", "--reverse", "--check", $patchFile) 2>$null | Out-Null
    if ($LASTEXITCODE -eq 0) {
        Write-Host "$($entry.Dep) patch already applied"
        continue
    }

    Write-Host "Applying $($entry.Dep) patch: $($entry.Why)..."
    Invoke-Git $depDir @("apply", $patchFile)
    if ($LASTEXITCODE -ne 0) {
        throw "Failed to apply $($entry.File) to $($entry.Dep)"
    }
}

Write-Host "All dependencies synced."
