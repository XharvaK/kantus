cmake_minimum_required(VERSION 3.22)

project(Kantus VERSION 0.1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

set(TE_ADD_EXAMPLES OFF CACHE BOOL "" FORCE)

# batch.apply is atomic only while every engine change joins the batch's one undo
# transaction. A direct beginNewTransaction() call ends that transaction early, so refuse
# to configure when an engine source has one.
file(GLOB KANTUS_ENGINE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/engine/*.cpp")
set(KANTUS_UNDO_GUARD_OFFENDERS "")
foreach(KANTUS_ENGINE_SOURCE IN LISTS KANTUS_ENGINE_SOURCES)
    get_filename_component(KANTUS_ENGINE_NAME "${KANTUS_ENGINE_SOURCE}" NAME)
    if(KANTUS_ENGINE_NAME STREQUAL "UndoScope.cpp")
        continue()
    endif()
    file(READ "${KANTUS_ENGINE_SOURCE}" KANTUS_ENGINE_TEXT)
    string(FIND "${KANTUS_ENGINE_TEXT}" "beginNewTransaction(" KANTUS_ENGINE_HIT)
    if(NOT KANTUS_ENGINE_HIT EQUAL -1)
        list(APPEND KANTUS_UNDO_GUARD_OFFENDERS "${KANTUS_ENGINE_NAME}")
    endif()
endforeach()
if(KANTUS_UNDO_GUARD_OFFENDERS)
    list(JOIN KANTUS_UNDO_GUARD_OFFENDERS ", " KANTUS_UNDO_GUARD_LIST)
    message(FATAL_ERROR
        "Use undo::beginTransaction so batch.apply stays atomic. "
        "Direct beginNewTransaction( calls found in: ${KANTUS_UNDO_GUARD_LIST}")
endif()

# ARA 2 hosting needs the Celemony ARA SDK at third_party/ARA_SDK
# (scripts/fetch-deps.ps1 pins it). Default it on when the SDK is present so a
# normal checkout builds Melodyne ARA support; missing SDK stays a hard error
# only when someone explicitly asks for ARA.
set(KANTUS_ARA_SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ARA_SDK")
if(EXISTS "${KANTUS_ARA_SDK_DIR}/ARA_API/ARAInterface.h")
    set(KANTUS_ARA_DEFAULT ON)
else()
    set(KANTUS_ARA_DEFAULT OFF)
endif()
option(KANTUS_ENABLE_ARA "Build with ARA 2 hosting (needs third_party/ARA_SDK)" ${KANTUS_ARA_DEFAULT})

set(KANTUS_ONNX_HEADER "${CMAKE_CURRENT_SOURCE_DIR}/third_party/onnxruntime/include/onnxruntime_c_api.h")
if(EXISTS "${KANTUS_ONNX_HEADER}")
    set(KANTUS_ONNX_DEFAULT ON)
else()
    set(KANTUS_ONNX_DEFAULT OFF)
endif()
option(KANTUS_ENABLE_ONNX "Build with ONNX Runtime DirectML bridge (needs third_party/onnxruntime)" ${KANTUS_ONNX_DEFAULT})

# Tracy zones stay off by default. Turn the option ON to profile the block-level zones
# declared in src/engine/Profiling.h; fetch the pinned Tracy release first with
# scripts/fetch-deps.ps1 -Tracy.
option(KANTUS_TRACY "Tracy zones" OFF)
option(KANTUS_LTO "Enable MSVC /GL and /LTCG whole-program optimization" OFF)
option(KANTUS_AVX2 "Enable /arch:AVX2 on MSVC x64" ON)
option(KANTUS_PCH "Precompile the JUCE and Tracktion headers for Kantus's own sources" ON)
option(KANTUS_BUILD_TESTS "Build the KantusTests self-test executable" OFF)

# An LTO link of Kantus or KantusTests peaks near 16 GB. Ninja would run both links at once
# and exhaust a 32 GB machine, so whole-program builds link one executable at a time.
if(KANTUS_LTO OR CMAKE_BUILD_TYPE STREQUAL "Release")
    set_property(GLOBAL APPEND PROPERTY JOB_POOLS kantus_lto_link=1)
    set(CMAKE_JOB_POOL_LINK kantus_lto_link)
endif()

add_subdirectory(third_party/JUCE)

if(KANTUS_ENABLE_ARA)
    if(NOT EXISTS "${KANTUS_ARA_SDK_DIR}/ARA_API/ARAInterface.h")
        message(FATAL_ERROR
            "KANTUS_ENABLE_ARA is ON but the ARA SDK is missing. "
            "Run scripts/fetch-deps.ps1 to fetch third_party/ARA_SDK.")
    endif()
    juce_set_ara_sdk_path("${KANTUS_ARA_SDK_DIR}")
endif()

add_subdirectory(third_party/tracktion_engine)

add_library(kantus_ebur128 STATIC
    third_party/libebur128/ebur128/ebur128.c
)
target_include_directories(kantus_ebur128
    PUBLIC
        third_party/libebur128/ebur128
    PRIVATE
        third_party/libebur128/ebur128/queue
)
if(MSVC)
    target_compile_definitions(kantus_ebur128 PRIVATE _USE_MATH_DEFINES)
    target_compile_options(kantus_ebur128 PRIVATE /W0)
endif()

# LAME 3.100 MP3 encoder, compiled from the pinned mirror in third_party/lame.
# MP3 is the required lossy delivery format (M2f).
add_library(kantus_lame STATIC
    third_party/lame/libmp3lame/bitstream.c
    third_party/lame/libmp3lame/encoder.c
    third_party/lame/libmp3lame/fft.c
    third_party/lame/libmp3lame/gain_analysis.c
    third_party/lame/libmp3lame/id3tag.c
    third_party/lame/libmp3lame/lame.c
    third_party/lame/libmp3lame/mpglib_interface.c
    third_party/lame/libmp3lame/newmdct.c
    third_party/lame/libmp3lame/presets.c
    third_party/lame/libmp3lame/psymodel.c
    third_party/lame/libmp3lame/quantize.c
    third_party/lame/libmp3lame/quantize_pvt.c
    third_party/lame/libmp3lame/reservoir.c
    third_party/lame/libmp3lame/set_get.c
    third_party/lame/libmp3lame/tables.c
    third_party/lame/libmp3lame/takehiro.c
    third_party/lame/libmp3lame/util.c
    third_party/lame/libmp3lame/vbrquantize.c
    third_party/lame/libmp3lame/VbrTag.c
    third_party/lame/libmp3lame/version.c
    third_party/lame/libmp3lame/vector/xmm_quantize_sub.c
    third_party/lame/mpglib/common.c
    third_party/lame/mpglib/dct64_i386.c
    third_party/lame/mpglib/decode_i386.c
    third_party/lame/mpglib/interface.c
    third_party/lame/mpglib/layer1.c
    third_party/lame/mpglib/layer2.c
    third_party/lame/mpglib/layer3.c
    third_party/lame/mpglib/tabinit.c
)
target_include_directories(kantus_lame
    PRIVATE
        src/thirdparty/lame_config
        third_party/lame
        third_party/lame/include
        third_party/lame/libmp3lame
        third_party/lame/mpglib
)
target_compile_definitions(kantus_lame PRIVATE HAVE_CONFIG_H=1)
if(MSVC)
    target_compile_definitions(kantus_lame PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_compile_options(kantus_lame PRIVATE /W0)
endif()

# Core engine, UI, and non-instrumented DSP library compiled once and shared by Kantus and KantusTests (P1 A-14).
add_library(kantus_core STATIC
    src/app/CommandLineMain.h
    src/app/CommandLineMain.cpp
    src/app/McpServerMain.h
    src/app/McpServerMain.cpp
    src/app/Vst3ScanWorkerMain.h
    src/app/Vst3ScanWorkerMain.cpp
    src/app/PerfBench.h
    src/app/PerfBench.cpp
    src/dsp/DspOpCounters.h
    src/dsp/ChannelEqProcessor.h
    src/dsp/ChannelDynamicsProcessor.h
    src/dsp/MasterLimiterProcessor.h
    src/dsp/UtilityTunerProcessor.h
    src/dsp/PitchTracker.cpp
    src/dsp/UtilityTunerProcessor.cpp
    src/dsp/StarterInstrumentPlugin.h
    src/dsp/SoundFontLoader.h
    src/dsp/SoundFontLoader.cpp
    src/dsp/QuickSamplerPlugin.h
    src/dsp/QuickSamplerPlugin.cpp
    src/dsp/KitPadFilterPlugin.h
    src/dsp/KitPadFilterPlugin.cpp
    src/dsp/KitPadSourcePlugin.h
    src/dsp/KitPadSourcePlugin.cpp
    src/dsp/TrimProcessor.h
    src/dsp/TrimProcessor.cpp
    src/dsp/StudioReverbPlugin.h
    src/dsp/StudioReverbPlugin.cpp
    src/dsp/TapeDelayPlugin.h
    src/dsp/TapeDelayPlugin.cpp
    src/dsp/StudioModulationPlugin.h
    src/dsp/StudioModulationPlugin.cpp
    src/dsp/StudioFilterPlugin.h
    src/dsp/StudioDrivePlugin.h
    src/dsp/StudioMeterPlugin.h
    src/dsp/StudioMeterPlugin.cpp
    src/dsp/SketchPreviewRender.h
    src/dsp/SketchPreviewRender.cpp
    src/dsp/StudioOscillatorPlugin.h
    src/dsp/StudioOscillatorPlugin.cpp
    src/dsp/MidiFxPlugins.h
    src/dsp/MidiFxPlugins.cpp
    src/engine/PerfUiCounters.h
    src/engine/AudioSession.h
    src/engine/AudioSession.cpp
    src/engine/AgentBridgeClient.h
    src/engine/AgentBridgeClient.cpp
    src/engine/CommandService.h
    src/engine/CommandService.cpp
    src/engine/McpToolCatalog.h
    src/engine/McpToolCatalog.cpp
    src/engine/commands/CommandModules.h
    src/engine/commands/CommandSchemaHelpers.h
    src/engine/commands/CommandSchemaHelpers.cpp
    src/engine/commands/LibraryCommands.cpp
    src/engine/commands/PluginHostingCommands.cpp
    src/engine/commands/EngineMaintenanceCommands.cpp
    src/engine/commands/ChordIdCommands.cpp
    src/engine/commands/AudioToMidiCommands.cpp
    src/engine/commands/WorkflowCommands.cpp
    src/engine/commands/SmartControlCommands.cpp
    src/engine/commands/KomitesLiveCommands.cpp
    src/engine/commands/ArrangementCommands.cpp
    src/engine/commands/RehearsalCommands.cpp
    src/engine/BankCache.h
    src/engine/BankCache.cpp
    src/engine/AirwindowsCatalog.h
    src/engine/AirwindowsCatalog.cpp
    src/engine/MultiOutRouting.h
    src/engine/MultiOutRouting.cpp
    src/engine/MidiSequenceBatch.h
    src/engine/MidiSequenceBatch.cpp
    src/ui/PluginManagerWindow.h
    src/ui/PluginManagerWindow.cpp
    src/engine/AutosaveWriter.h
    src/engine/AutosaveWriter.cpp
    src/engine/ExitGuard.h
    src/engine/ExitGuard.cpp
    src/engine/ChordDetector.h
    src/engine/ChordDetector.cpp
    src/engine/ProjectTemplates.h
    src/engine/ProjectTemplates.cpp
    src/engine/TrackStacks.h
    src/engine/TrackStacks.cpp
    src/engine/PatternRegion.h
    src/engine/PatternRegion.cpp
    src/engine/SmartTempo.h
    src/engine/SmartTempo.cpp
    src/ui/views/StepSequencerView.h
    src/ui/views/StepSequencerView.cpp
    src/ui/PatternEditor.h
    src/ui/PatternEditor.cpp
    src/engine/SmartControls.h
    src/engine/AutomaticKnobs.cpp
    src/engine/SmartControls.cpp
    src/ui/SmartControlsPanel.h
    src/ui/KnobReadout.cpp
    src/ui/SmartControlsPanel.cpp
    src/ui/KeyCommandsWindow.h
    src/ui/KeyCommandsWindow.cpp
    src/engine/LandingGate.h
    src/engine/LandingGate.cpp
    src/engine/LastTake.h
    src/engine/LastTake.cpp
    src/engine/HexService.h
    src/engine/HexService.cpp
    src/engine/SpeechToText.h
    src/engine/SpeechToText.cpp
    src/engine/SpokenRequest.h
    src/engine/SpokenRequest.cpp
    src/engine/UndoScope.h
    src/engine/UndoScope.cpp
    src/engine/AppPaths.h
    src/engine/AppPaths.cpp
    src/engine/PositionResolver.h
    src/engine/PositionResolver.cpp
    src/engine/AudioAnalysis.h
    src/engine/AudioAnalysis.cpp
    src/engine/ComposeEngine.h
    src/engine/ComposeEngine.cpp
    src/engine/EvidenceRenderer.h
    src/engine/EvidenceRenderer.cpp
    src/engine/ScoreLinter.h
    src/engine/ScoreLinter.cpp
    src/engine/ScreensetStore.h
    src/engine/ScreensetStore.cpp
    src/engine/AutomationController.h
    src/engine/AutomationController.cpp
    src/engine/ChordController.h
    src/engine/ChordController.cpp
    src/engine/ChordLine.cpp
    src/engine/CommentStore.h
    src/engine/CommentStore.cpp
    src/engine/BuiltInEffects.h
    src/engine/BuiltInEffects.cpp
    src/engine/EngineMessages.h
    src/engine/EngineMessages.cpp
    src/engine/ExportController.h
    src/engine/ExportController.cpp
    src/engine/RenderThreading.h
    src/engine/RenderThreading.cpp
    src/engine/GainStaging.h
    src/engine/GainStaging.cpp
    src/engine/MasteringAssistant.h
    src/engine/MasteringAssistant.cpp
    src/engine/MelodyneSupport.h
    src/engine/MelodyneSupport.cpp
    src/engine/FreezeController.h
    src/engine/FreezeController.cpp
    src/engine/FlexController.h
    src/engine/FlexController.cpp
    src/engine/StemSeparation.h
    src/engine/StemSeparation.cpp
    src/engine/KomitesShm.h
    src/engine/KomitesEngineClient.h
    src/engine/KomitesEngineClient.cpp
    src/engine/KomitesListenHub.h
    src/engine/KomitesListenHub.cpp
    src/engine/KomitesBeatGuide.h
    src/engine/KomitesBeatGuide.cpp
    src/engine/KomitesChordGuide.h
    src/engine/KomitesChordGuide.cpp
    src/engine/KomitesPlayerCore.h
    src/engine/KomitesPlayerCore.cpp
    src/engine/KomitesPlugins.h
    src/engine/KomitesPlugins.cpp
    src/engine/KomitesPresets.h
    src/engine/KomitesPresets.cpp
    src/engine/SoundPreviews.h
    src/engine/SoundPreviews.cpp
    src/engine/TickSoftener.cpp
    src/engine/KomitesEngineService.h
    src/engine/KomitesEngineService.cpp
    src/engine/KomitesController.h
    src/engine/KomitesController.cpp
    src/engine/Mp3Encoder.h
    src/engine/Mp3Encoder.cpp
    src/engine/AudioDeviceSettings.h
    src/engine/AudioDeviceSettings.cpp
    src/engine/CycleController.h
    src/engine/CycleController.cpp
    src/engine/CycleStripModel.h
    src/engine/CycleStripModel.cpp
    src/engine/LowLatencyMigration.h
    src/engine/LowLatencyMigration.cpp
    src/engine/LibraryCatalog.h
    src/engine/LibraryCatalog.cpp
    src/engine/PatchLibrary.h
    src/engine/PatchLibrary.cpp
    src/engine/MarkerController.h
    src/engine/MarkerController.cpp
    src/engine/LeadIns.cpp
    src/engine/LeadInPlayback.cpp
    src/engine/ArrangementController.h
    src/engine/ArrangementController.cpp
    src/engine/RehearsalController.h
    src/engine/RehearsalController.cpp
    src/engine/SketchPreviewPlayer.h
    src/engine/SketchPreviewPlayer.cpp
    src/engine/SketchController.h
    src/engine/SketchController.cpp
    src/engine/RegionController.h
    src/engine/RegionController.cpp
    src/engine/LegacyPlayerRegions.h
    src/engine/LegacyPlayerRegions.cpp
    src/engine/MessageStallWatch.h
    src/engine/MessageStallWatch.cpp
    src/engine/PluginHostManager.h
    src/engine/PluginHostManager.cpp
    src/engine/BuiltInPluginPresets.h
    src/engine/BuiltInPluginPresets.cpp
    src/engine/PluginScanWorker.h
    src/engine/PluginScanWorker.cpp
    src/engine/CapabilityExporter.h
    src/engine/CapabilityExporter.cpp
    src/engine/CommandSheets.h
    src/engine/CommandSheets.cpp
    src/engine/LibraryManifest.h
    src/engine/LibraryManifest.cpp
    src/engine/LoopbackServer.h
    src/engine/LoopbackServer.cpp
    src/engine/ProjectController.h
    src/engine/ProjectController.cpp
    src/engine/PunchController.h
    src/engine/PunchController.cpp
    src/engine/GeneralMidi.h
    src/engine/GeneralMidi.cpp
    src/engine/MidiSongImport.h
    src/engine/MidiSongImport.cpp
    src/engine/ControllerValue.h
    src/engine/SongRepair.h
    src/engine/SongRepair.cpp
    src/engine/RecordController.h
    src/engine/RecordController.cpp
    src/engine/TakeController.h
    src/engine/TakeController.cpp
    src/engine/TempoGrid.h
    src/engine/TempoGrid.cpp
    src/engine/TempoMapController.h
    src/engine/TempoMapController.cpp
    src/engine/ToolSettings.h
    src/engine/ToolSettings.cpp
    src/engine/UserSettingsStore.h
    src/engine/UserSettingsStore.cpp
    src/engine/MixSnapshotController.h
    src/engine/MixSnapshotController.cpp
    src/engine/SessionStateSerializer.h
    src/engine/SessionStateSerializer.cpp
    src/engine/SessionSafety.h
    src/engine/SessionSafety.cpp
    src/ui/CommandRegistry.h
    src/ui/CommandRegistry.cpp
    src/ui/CommandSearchList.h
    src/ui/CommandSearchList.cpp
    src/ui/AurisState.h
    src/ui/AurisState.cpp
    src/ui/AurisSettings.h
    src/ui/AurisSettings.cpp
    src/ui/AskLineComponent.h
    src/ui/AskLineComponent.cpp
    src/ui/NextSteps.h
    src/ui/MagentaParts.cpp
    src/ui/LeadInMenu.cpp
    src/ui/NextSteps.cpp
    src/ui/RecordingTempo.cpp
    src/ui/AurisCard.h
    src/ui/AurisCard.cpp
    src/ui/AurisWork.cpp
    src/ui/HearBeforeVeil.cpp
    src/ui/ControlBarModel.h
    src/ui/ControlBarModel.cpp
    src/ui/KantusKnob.h
    src/ui/KantusKnob.cpp
    src/ui/KomitesUiModel.h
    src/ui/KomitesUiModel.cpp
    src/ui/TrackColours.h
    src/ui/TrackColours.cpp
    src/ui/KomitesSettingsPanel.h
    src/ui/KomitesSettingsPanel.cpp
    src/ui/MainMenuModel.h
    src/ui/MainMenuModel.cpp
    src/ui/NormaLookAndFeel.h
    src/ui/NormaLookAndFeel.cpp
    src/ui/KantusIcons.h
    src/ui/KantusIcons.cpp
    src/ui/WindowChromeUtils.h
    src/ui/WindowChromeUtils.cpp
    src/ui/PluginEditorWindowManager.h
    src/ui/PluginEditorWindowManager.cpp
    src/ui/RightPaneHost.h
    src/ui/RightPaneHost.cpp
    src/ui/NotesPaneComponent.h
    src/ui/NotesPaneComponent.cpp
    src/ui/ComposerComponent.h
    src/ui/ComposerComponent.cpp
    src/ui/RegionInspectorComponent.h
    src/ui/RegionInspectorComponent.cpp
    src/ui/ListEditorModel.h
    src/ui/ListEditorModel.cpp
    src/ui/EssentialsWindow.h
    src/ui/EssentialsWindow.cpp
    src/ui/BounceDialog.h
    src/ui/BounceDialog.cpp
    src/ui/FinishSongWindow.h
    src/ui/FinishSongWindow.cpp
    src/ui/SoundPicker.h
    src/ui/SoundPicker.cpp
    src/ui/StemSeparationWindow.h
    src/ui/StemSeparationWindow.cpp
    src/ui/HumToBandDialog.h
    src/ui/HumToBandDialog.cpp
    src/ui/PlayPartsWindow.h
    src/ui/TimeLeft.h
    src/ui/AutomationDrag.h
    src/dsp/PeakCeiling.h
    src/ui/PlayPartsWindow.cpp
    src/ui/RecordingDialog.h
    src/ui/RecordingDialog.cpp
    src/ui/UndoHistoryWindow.h
    src/ui/UndoHistoryWindow.cpp
    src/ui/TunerWindow.h
    src/ui/TunerWindow.cpp
    src/ui/FrameProbe.h
    src/ui/FrameProbe.cpp
    src/ui/MainComponent.h
    src/ui/MainComponent.cpp
    src/ui/views/StartScreen.h
    src/ui/views/StartScreen.cpp
    src/ui/views/ArrangeTimelineComponent.h
    src/ui/views/ArrangeTimelineComponent.cpp
    src/ui/views/PianoRollComponent.h
    src/ui/views/PianoRollComponent.cpp
    src/ui/views/BuiltInPluginViews.h
    src/ui/views/BuiltInPluginViews.cpp
    src/ui/views/StudioPluginViews.cpp
    src/ui/views/KantusSynthEditorView.h
    src/ui/views/KantusSynthEditorView.cpp
    src/ui/views/QuickSamplerView.h
    src/ui/views/QuickSamplerView.cpp
    src/ui/views/KomitesPlayerEditorView.h
    src/ui/views/KomitesPlayerEditorView.cpp
    src/ui/views/KomitesJamView.h
    src/ui/views/KomitesJamView.cpp
    src/ui/views/SectionBandView.h
    src/ui/views/SectionBandView.cpp
    src/ui/views/ChannelStripComponent.h
    src/ui/views/ChannelStripComponent.cpp
    src/ui/views/MixerViewComponent.h
    src/ui/views/MixerViewComponent.cpp
    src/ui/UiSettingsFile.h
    src/ui/UiSettingsFile.cpp
    src/ui/AppearanceSettings.h
    src/ui/AppearanceSettings.cpp
    src/ui/ProjectFileNames.h
    src/ui/RecentProjects.h
    src/ui/RecentProjects.cpp
    src/ui/WindowChrome.h
    src/ui/WindowChrome.cpp
    src/ui/craft/CraftCheck.h
    src/ui/craft/CraftCheck.cpp
    src/ui/NewTracksDialog.h
    src/ui/CardPicker.cpp
    src/ui/NewTracksDialog.cpp
    src/ui/MusicalTypingWindow.h
    src/ui/MusicalTypingWindow.cpp
    src/ui/views/AudioTrackEditorView.h
    src/ui/views/AudioTrackEditorView.cpp
    src/engine/DrumMap.h
    src/engine/DrumMap.cpp
    src/engine/DrumMachineKitController.h
    src/engine/DrumMachineKitController.cpp
    src/engine/OnnxRuntimeBridge.h
    src/engine/OnnxRuntimeBridge.cpp
    src/engine/AudioToMidiEngine.h
    src/engine/AudioToMidiEngine.cpp
    src/engine/AudioToMidiWorkflow.h
    src/engine/AudioToMidiWorkflow.cpp
    src/engine/AudioImitation.h
    src/engine/PlayAsQueue.h
    src/engine/PartWriter.h
    src/engine/WavFiles.h
    src/engine/EditWorker.h
    src/engine/AudioImitation.cpp
    src/engine/PlayAsQueue.cpp
    src/engine/PartFit.cpp
    src/engine/PartWriter.cpp
    src/engine/PatternKit.h
    src/engine/PatternKit.cpp
    src/engine/PlainRequest.h
    src/engine/PlainRequest.cpp
    src/engine/PlainWords.h
    src/engine/PlainWords.cpp
    src/engine/PlainReaders.h
    src/engine/PlainMixWords.cpp
    src/engine/PlainSongWords.cpp
    src/engine/PlainLeadInWords.cpp
    src/engine/PlainPlayerWords.cpp
    src/engine/PlainMissing.cpp
    src/engine/VolumeShape.h
    src/engine/VolumeShape.cpp
    src/engine/SongKey.h
    src/engine/SongKey.cpp
    src/engine/commands/SoundCommands.cpp
    src/engine/AurisRequests.cpp
    src/engine/SongChanges.cpp
    src/engine/MediaFoundationAudio.h
    src/engine/MediaFoundationAudio.cpp
    src/engine/SongSketch.h
    src/engine/SongSketch.cpp
    src/engine/BandBuilder.h
    src/engine/BandBuilder.cpp
    src/engine/AudioToMidiBenchmark.h
    src/engine/AudioToMidiBenchmark.cpp
    src/engine/HumHarmonizer.h
    src/engine/HumHarmonizer.cpp
    src/engine/HeardTempo.cpp
    src/engine/BeatCount.cpp
    src/engine/SungRhythm.cpp
)

# Instrumented DSP sources compiled with KANTUS_DSP_OP_COUNTERS=0 in Kantus and 1 in KantusTests (P1 D-04).
set(KANTUS_INSTRUMENTED_DSP_SOURCES
    src/dsp/ChannelEqProcessor.cpp
    src/dsp/ChannelDynamicsProcessor.cpp
    src/dsp/MasterLimiterProcessor.cpp
    src/dsp/StarterInstrumentPlugin.cpp
    src/dsp/StudioFilterPlugin.cpp
    src/dsp/LeadInStage.cpp
    src/dsp/StudioDrivePlugin.cpp
)

set(KANTUS_TEST_SOURCES
    src/tests/StudioDspSelfTests.h
    src/tests/StudioDspSelfTests.cpp
    src/tests/RenderHashSelfTests.h
    src/tests/RenderHashSelfTests.cpp
    src/tests/RenderHashGolden.inc
    src/tests/PerfDspSelfTests.h
    src/tests/PerfDspSelfTests.cpp
    src/tests/PerfUiSelfTests.h
    src/tests/PerfUiSelfTests.cpp
    src/tests/AirwindowsCatalogSelfTests.h
    src/tests/AirwindowsCatalogSelfTests.cpp
    src/tests/ContentHealthSelfTests.h
    src/tests/ContentHealthSelfTests.cpp
    src/tests/ContentLayoutSelfTests.h
    src/tests/ContentLayoutSelfTests.cpp
    src/tests/HostingSelfTests.h
    src/tests/HostingSelfTests.cpp
    src/tests/FreezeSelfTests.h
    src/tests/FreezeSelfTests.cpp
    src/tests/ChordIdSelfTests.h
    src/tests/ChordIdSelfTests.cpp
    src/tests/WorkflowSelfTests.h
    src/tests/WorkflowSelfTests.cpp
    src/tests/SmartControlsSelfTests.h
    src/tests/SmartControlsSelfTests.cpp
    src/tests/TempoSelfTests.h
    src/tests/TempoSelfTests.cpp
    src/tests/SessionSafetySelfTests.h
    src/tests/SessionSafetySelfTests.cpp
    src/tests/UiSelfTests.h
    src/tests/UiSelfTests.cpp
    src/tests/UxSelfTests.h
    src/tests/UxSelfTests.cpp
    src/tests/CommandWiringSelfTests.h
    src/tests/CommandWiringSelfTests.cpp
    src/tests/CycleTakeSelfTests.h
    src/tests/CycleTakeSelfTests.cpp
    src/tests/W0SelfTests.h
    src/tests/W0SelfTests.cpp
    src/tests/PluginDetachSelfTests.h
    src/tests/PluginDetachSelfTests.cpp
    src/tests/SoundFontSelfTests.h
    src/tests/SoundFontSelfTests.cpp
    src/tests/MidiSongImportSelfTests.h
    src/tests/MidiSongImportSelfTests.cpp
    src/tests/DamagedFilesSelfTests.h
    src/tests/DamagedFilesSelfTests.cpp
    src/tests/InstrumentSoundSelfTests.h
    src/tests/InstrumentSoundSelfTests.cpp
    src/tests/RecordArrangeSelfTests.h
    src/tests/RecordArrangeSelfTests.cpp
    src/tests/RegionSelfTests.h
    src/tests/RegionSelfTests.cpp
    src/tests/StudioPolishSelfTests.h
    src/tests/StudioPolishSelfTests.cpp
    src/tests/Pass1DefectSelfTests.h
    src/tests/Pass1DefectSelfTests.cpp
    src/tests/ControlBarSelfTests.h
    src/tests/ControlBarSelfTests.cpp
    src/tests/M2SelfTests.h
    src/tests/M2SelfTests.cpp
    src/tests/AudioToMidiSelfTests.h
    src/tests/AudioToMidiSelfTests.cpp
    src/tests/AudioToMidiNotesSelfTests.h
    src/tests/AudioToMidiNotesSelfTests.cpp
    src/tests/UxArrangeSelfTests.h
    src/tests/UxArrangeSelfTests.cpp
    src/tests/ArrangementSelfTests.h
    src/tests/ArrangementSelfTests.cpp
    src/tests/AurisSelfTests.h
    src/tests/AurisSelfTests.cpp
    src/tests/RehearsalSelfTests.h
    src/tests/RehearsalSelfTests.cpp
    src/tests/SketchSelfTests.h
    src/tests/SketchSelfTests.cpp
    src/tests/FakeKomitesEngine.h
    src/tests/FakeKomitesEngine.cpp
    src/tests/LiveProtocolSelfTests.h
    src/tests/LiveProtocolSelfTests.cpp
    src/tests/LiveTimingSelfTests.h
    src/tests/LiveTimingSelfTests.cpp
    src/tests/LiveCaptureSelfTests.h
    src/tests/LiveCaptureSelfTests.cpp
    src/tests/LiveConvertSelfTests.h
    src/tests/LiveConvertSelfTests.cpp
    src/tests/LiveJamSelfTests.h
    src/tests/LiveJamSelfTests.cpp
    src/tests/LiveServiceSelfTests.h
    src/tests/LiveServiceSelfTests.cpp
    src/tests/LiveImitateSelfTests.h
    src/tests/LiveImitateSelfTests.cpp
    src/tests/LiveWriteSelfTests.h
    src/tests/LiveWriteSelfTests.cpp
    src/tests/PartFitSelfTests.h
    src/tests/PartFitSelfTests.cpp
    src/tests/SoundListSelfTests.h
    src/tests/SoundListSelfTests.cpp
    src/tests/SaidAndHeardSelfTests.h
    src/tests/SaidAndHeardSelfTests.cpp
    src/tests/BigSongSelfTests.h
    src/tests/BigSongSelfTests.cpp
    src/tests/LastTakeSelfTests.h
    src/tests/LastTakeSelfTests.cpp
    src/tests/LiveGpuCheck.h
    src/tests/LiveGpuCheck.cpp
    src/tests/Walkthrough.h
    src/tests/CommandMonkey.cpp
    src/tests/HangWatch.cpp
    src/tests/Walkthrough.cpp
    src/tests/LiveUiSelfTests.h
    src/tests/LiveUiSelfTests.cpp
    src/tests/LiveUiMainSelfTests.h
    src/tests/LiveUiMainSelfTests.cpp
    src/tests/FirstStepsSelfTests.h
    src/tests/FirstStepsSelfTests.cpp
    src/tests/LeadInSelfTests.h
    src/tests/LeadInSelfTests.cpp
    src/tests/RecordOverSelfTests.h
    src/tests/RecordOverSelfTests.cpp
    src/tests/RoundTripSelfTests.h
    src/tests/RoundTripSelfTests.cpp
    src/tests/StepGridSelfTests.h
    src/tests/StepGridSelfTests.cpp
    src/tests/PlainRequestSelfTests.h
    src/tests/PlainRequestSelfTests.cpp
    src/tests/LiveUiJamSelfTests.h
    src/tests/LiveUiJamSelfTests.cpp
    src/tests/LiveUiArrangeSelfTests.h
    src/tests/LiveUiArrangeSelfTests.cpp
    src/tests/DspContractSelfTests.h
    src/tests/DspContractSelfTests.cpp
    src/tests/PatchRulesSelfTests.h
    src/tests/PatchRulesSelfTests.cpp
    src/tests/CapabilityDriftSelfTests.h
    src/tests/CapabilityDriftSelfTests.cpp
    src/tests/MidiExportSelfTests.h
    src/tests/MidiExportSelfTests.cpp
    src/tests/RetireLoadSelfTests.h
    src/tests/RetireLoadSelfTests.cpp
    src/tests/P4ArrangeSelfTests.h
    src/tests/P4ArrangeSelfTests.cpp
    src/tests/P4PluginSelfTests.h
    src/tests/P4PluginSelfTests.cpp
    src/tests/P4MixerSelfTests.h
    src/tests/P4MixerSelfTests.cpp
    src/tests/P4ComposerSelfTests.h
    src/tests/P4ComposerSelfTests.cpp
    src/tests/P4DockSelfTests.h
    src/tests/P4DockSelfTests.cpp
    src/tests/NightDataSelfTests.h
    src/tests/NightDataSelfTests.cpp
    src/tests/NightExportSelfTests.h
    src/tests/NightExportSelfTests.cpp
    src/tests/NightCommandsSelfTests.h
    src/tests/NightCommandsSelfTests.cpp
    src/tests/NightEngineSelfTests.h
    src/tests/NightEngineSelfTests.cpp
    src/tests/NightPlayerSelfTests.h
    src/tests/NightPlayerSelfTests.cpp
    src/tests/NightSessionSelfTests.h
    src/tests/NightSessionSelfTests.cpp
    src/tests/NightDspSelfTests.h
    src/tests/NightDspSelfTests.cpp
    src/tests/NightShellSelfTests.h
    src/tests/NightShellSelfTests.cpp
    src/tests/NightEditorsSelfTests.h
    src/tests/NightEditorsSelfTests.cpp
    src/tests/NightMixerSelfTests.h
    src/tests/NightMixerSelfTests.cpp
    src/tests/NightDialogsSelfTests.h
    src/tests/NightDialogsSelfTests.cpp
    src/tests/NightArrangeSelfTests.h
    src/tests/NightArrangeSelfTests.cpp
    src/tests/NightComposeSelfTests.h
    src/tests/NightComposeSelfTests.cpp
    src/tests/NightA2mSelfTests.h
    src/tests/NightA2mSelfTests.cpp
    src/tests/NightComposerSelfTests.h
    src/tests/NightComposerSelfTests.cpp
    src/tests/NightAnalysisSelfTests.h
    src/tests/NightAnalysisSelfTests.cpp
    src/tests/StemSelfTests.h
    src/tests/StemSelfTests.cpp
    src/tests/QuickSamplerSelfTests.h
    src/tests/QuickSamplerSelfTests.cpp
    src/tests/CommandServiceSelfTests.h
    src/tests/CommandServiceSelfTests.cpp
    src/tests/Phase2SelfTests.h
    src/tests/Phase2SelfTests.cpp
    src/tests/Phase3SelfTests.h
    src/tests/Phase3SelfTests.cpp
    src/tests/Phase4SelfTests.h
    src/tests/Phase4SelfTests.cpp
    src/tests/Phase5SelfTests.h
    src/tests/Phase5SelfTests.cpp
    src/tests/Phase6SelfTests.h
    src/tests/Phase6SelfTests.cpp
    src/tests/Phase65SelfTests.h
    src/tests/Phase65SelfTests.cpp
    src/tests/RtAllocationProbe.h
    src/tests/RtAllocationProbe.cpp
    src/tests/RtSafetySelfTests.h
    src/tests/RtSafetySelfTests.cpp
    src/tests/AuditFixSelfTests.h
    src/tests/AuditFixSelfTests.cpp
    src/tests/AuditLoopbackSelfTests.h
    src/tests/AuditLoopbackSelfTests.cpp
    src/tests/AuditTempoSelfTests.h
    src/tests/AuditTempoSelfTests.cpp
    src/tests/AuditRenderSelfTests.h
    src/tests/AuditRenderSelfTests.cpp
    src/tests/AuditBatchSelfTests.h
    src/tests/AuditBatchSelfTests.cpp
    src/tests/AuditAgentSelfTests.h
    src/tests/AuditAgentSelfTests.cpp
    src/tests/AuditMusicSelfTests.h
    src/tests/AuditMusicSelfTests.cpp
    src/tests/AuditPunchSelfTests.h
    src/tests/AuditPunchSelfTests.cpp
    src/tests/StudioBasicsSelfTests.h
    src/tests/StudioBasicsSelfTests.cpp
    src/tests/AuditLowSelfTests.h
    src/tests/AuditLowSelfTests.cpp
    src/tests/AuditBatchFSelfTests.h
    src/tests/AuditBatchFSelfTests.cpp
    src/tests/DmdSpikeSelfTests.h
    src/tests/DmdSpikeSelfTests.cpp
    src/tests/McpSelfTests.h
    src/tests/McpSelfTests.cpp
    src/tests/ScannerSelfTests.h
    src/tests/ScannerSelfTests.cpp
    src/tests/LibrarySelfTests.h
    src/tests/LibrarySelfTests.cpp
    src/tests/EssentialsSelfTests.h
    src/tests/EssentialsSelfTests.cpp
    src/tests/CraftCheckSelfTests.h
    src/tests/CraftCheckSelfTests.cpp
    src/tests/UxAuditArrangeSelfTests.h
    src/tests/UxAuditArrangeSelfTests.cpp
    src/tests/UxAuditMainSelfTests.h
    src/tests/UxAuditMainSelfTests.cpp
    src/tests/UxAuditEditorsSelfTests.h
    src/tests/UxAuditEditorsSelfTests.cpp
    src/tests/UxAuditMixerSelfTests.h
    src/tests/UxAuditMixerSelfTests.cpp
    src/tests/AskLineSelfTests.h
    src/tests/AskLineSelfTests.cpp
    src/tests/SpokenRequestSelfTests.h
    src/tests/SpokenRequestSelfTests.cpp
    src/tests/NextStepsSelfTests.h
    src/tests/NextStepsSelfTests.cpp
    src/tests/AurisWorkSelfTests.h
    src/tests/AurisWorkSelfTests.cpp
    src/tests/UxAuditDialogsSelfTests.h
    src/tests/UxAuditDialogsSelfTests.cpp
    src/tests/UxAuditPluginsSelfTests.h
    src/tests/UxAuditPluginsSelfTests.cpp
    src/tests/UxAuditModulesSelfTests.h
    src/tests/UxAuditModulesSelfTests.cpp
    src/tests/UxAuditShellSelfTests.h
    src/tests/UxAuditShellSelfTests.cpp
    src/tests/UxAuditAutomationLaneSelfTests.h
    src/tests/UxAuditAutomationLaneSelfTests.cpp
    src/tests/UxAuditAppearanceSelfTests.h
    src/tests/UxAuditAppearanceSelfTests.cpp
    src/tests/UxAuditSafetySelfTests.h
    src/tests/UxAuditSafetySelfTests.cpp
    src/tests/UxAuditLabelsArrangeSelfTests.h
    src/tests/UxAuditLabelsArrangeSelfTests.cpp
    src/tests/UxAuditLabelsMainSelfTests.h
    src/tests/UxAuditLabelsMainSelfTests.cpp
    src/tests/UxAuditLabelsMixerSelfTests.h
    src/tests/UxAuditLabelsMixerSelfTests.cpp
    src/tests/UxAuditParityPianoSelfTests.h
    src/tests/UxAuditParityPianoSelfTests.cpp
    src/tests/UxAuditParityListSelfTests.h
    src/tests/UxAuditParityListSelfTests.cpp
    src/tests/UxAuditParityArrangeSelfTests.h
    src/tests/UxAuditParityArrangeSelfTests.cpp
    src/tests/UxAuditParityMainSelfTests.h
    src/tests/UxAuditParityMainSelfTests.cpp
    src/tests/UxAuditCraftLafSelfTests.h
    src/tests/UxAuditCraftLafSelfTests.cpp
    src/tests/UxAuditCraftArrangeSelfTests.h
    src/tests/UxAuditCraftArrangeSelfTests.cpp
    src/tests/UxAuditCraftMainSelfTests.h
    src/tests/UxAuditCraftMainSelfTests.cpp
    src/tests/UxAuditCraftStripsSelfTests.h
    src/tests/UxAuditCraftStripsSelfTests.cpp
    src/tests/Phase2UiSelfTests.h
    src/tests/Phase2UiSelfTests.cpp
    src/tests/ComposerSelfTests.h
    src/tests/ComposerSelfTests.cpp
)

target_include_directories(kantus_core
    PUBLIC
        src
        third_party
        third_party/asio/common
        third_party/lame/include
)

target_compile_features(kantus_core PUBLIC cxx_std_20)

target_compile_definitions(kantus_core
    PUBLIC
        TRACKTION_ENABLE_TIMESTRETCH_RUBBERBAND=1
        TRACKTION_BUILD_RUBBERBAND=1
        TRACKTION_ENABLE_TIMESTRETCH_SIGNALSMITH=1
        TRACKTION_ENABLE_PLUGIN_CPU_MEASUREMENT=0
        TRACKTION_AIR_WINDOWS=1
        _USE_MATH_DEFINES=1
        JUCE_STANDALONE_APPLICATION=1
        JUCE_DIRECT2D=1
        JUCE_ASIO=1
        JUCE_ASIO_USE_EXTERNAL_SDK=1
        JUCE_WASAPI=1
        JUCE_PLUGINHOST_VST3=1
        JUCE_PLUGINHOST_AU=0
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1
        JUCE_MODAL_LOOPS_PERMITTED=1
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

if(MSVC)
    # Replace juce::juce_recommended_config_flags (/Ox) with explicit /Od vs /O2 so MSVC
    # never emits D9025 overriding /O2 from RelWithDebInfo flags (Z9).
    target_compile_options(kantus_core PUBLIC /W4 /bigobj /utf-8 $<IF:$<CONFIG:Debug>,/Od,/O2> /MP /EHsc)
    if(KANTUS_AVX2 AND CMAKE_SIZEOF_VOID_P EQUAL 8)
        target_compile_options(kantus_core PUBLIC /arch:AVX2)
    endif()
    if(KANTUS_LTO OR CMAKE_BUILD_TYPE STREQUAL "Release")
        target_compile_options(kantus_core PUBLIC $<$<NOT:$<CONFIG:Debug>>:/GL>)
    endif()
endif()

if(KANTUS_ENABLE_ARA)
    # TRACKTION_ENABLE_ARA must be visible while the tracktion_engine module
    # sources compile (they are built as part of this target), and
    # JUCE_PLUGINHOST_ARA enables JUCE's host-side ARA implementation.
    target_compile_definitions(kantus_core PUBLIC KANTUS_ENABLE_ARA=1 JUCE_PLUGINHOST_ARA=1 TRACKTION_ENABLE_ARA=1)
    target_include_directories(kantus_core PUBLIC "${KANTUS_ARA_SDK_DIR}")
else()
    target_compile_definitions(kantus_core PUBLIC KANTUS_ENABLE_ARA=0)
endif()

if(KANTUS_ENABLE_ONNX)
    if(NOT EXISTS "${KANTUS_ONNX_HEADER}")
        message(FATAL_ERROR
            "KANTUS_ENABLE_ONNX is ON but third_party/onnxruntime is missing. "
            "Run scripts/fetch-models.ps1 to fetch ONNX Runtime DirectML.")
    endif()
    target_compile_definitions(kantus_core PUBLIC KANTUS_HAS_ONNX=1)
    target_include_directories(kantus_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/third_party/onnxruntime/include")
else()
    target_compile_definitions(kantus_core PUBLIC KANTUS_HAS_ONNX=0)
endif()

if(KANTUS_TRACY)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/tracy/public/tracy/Tracy.hpp")
        message(FATAL_ERROR
            "KANTUS_TRACY is ON but third_party/tracy is missing. "
            "Run scripts/fetch-deps.ps1 -Tracy to fetch the pinned release.")
    endif()
    add_subdirectory(third_party/tracy)
    target_compile_definitions(kantus_core PUBLIC KANTUS_TRACY=1 TRACY_ENABLE=1)
    target_link_libraries(kantus_core PUBLIC TracyClient)
else()
    target_compile_definitions(kantus_core PUBLIC KANTUS_TRACY=0)
endif()

set(KANTUS_MODULE_TARGETS
    tracktion::tracktion_core
    tracktion::tracktion_engine
    tracktion::tracktion_graph
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_basics
    juce::juce_gui_extra
)

# Link JUCE and Tracktion module targets PRIVATE to kantus_core so their INTERFACE_SOURCES
# compile once, and propagate ONLY their include dirs and compile definitions PUBLIC so
# Kantus and KantusTests can include JUCE/Tracktion headers without recompiling modules.
set(_kantus_seen_module_targets "")
function(_kantus_propagate_module_headers dest_target src_target)
    if(NOT TARGET "${src_target}")
        return()
    endif()
    get_target_property(_aliased "${src_target}" ALIASED_TARGET)
    if(_aliased)
        set(_real_target "${_aliased}")
    else()
        set(_real_target "${src_target}")
    endif()
    if(_real_target IN_LIST _kantus_seen_module_targets)
        return()
    endif()
    list(APPEND _kantus_seen_module_targets "${_real_target}")
    set(_kantus_seen_module_targets "${_kantus_seen_module_targets}" PARENT_SCOPE)

    get_target_property(_inc "${_real_target}" INTERFACE_INCLUDE_DIRECTORIES)
    if(_inc)
        target_include_directories(${dest_target} PUBLIC ${_inc})
    endif()
    get_target_property(_defs "${_real_target}" INTERFACE_COMPILE_DEFINITIONS)
    if(_defs)
        target_compile_definitions(${dest_target} PUBLIC ${_defs})
    endif()

    get_target_property(_deps "${_real_target}" INTERFACE_LINK_LIBRARIES)
    if(_deps)
        foreach(_dep IN LISTS _deps)
            if(TARGET "${_dep}")
                _kantus_propagate_module_headers(${dest_target} "${_dep}")
            endif()
        endforeach()
    endif()
    set(_kantus_seen_module_targets "${_kantus_seen_module_targets}" PARENT_SCOPE)
endfunction()

foreach(_mod IN LISTS KANTUS_MODULE_TARGETS)
    _kantus_propagate_module_headers(kantus_core "${_mod}")
endforeach()

target_link_libraries(kantus_core
    PUBLIC
        kantus_ebur128
        kantus_lame
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:juce::juce_recommended_config_flags>
        $<$<PLATFORM_ID:Windows>:dwmapi>
    PRIVATE
        ${KANTUS_MODULE_TARGETS}
)

if(WIN32)
    # Inbox Windows Media Foundation AAC encoder for M4A delivery (F-N16).
    target_link_libraries(kantus_core PUBLIC mfplat mfreadwrite mfuuid ole32 bcrypt)
endif()

# Linux builds of Tracktion's 16 byte atomics need libatomic; Windows does not.
if(NOT WIN32)
    target_link_libraries(kantus_core PUBLIC atomic)
endif()

if(KANTUS_PCH)
    target_precompile_headers(kantus_core PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:${CMAKE_CURRENT_SOURCE_DIR}/src/app/KantusPch.h>")
    file(GLOB KANTUS_MODULE_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/JUCE/modules/*/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/tracktion_engine/modules/*/*.cpp")
    set_source_files_properties(${KANTUS_MODULE_SOURCES} TARGET_DIRECTORY kantus_core PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
endif()

function(_kantus_configure_app_target target_name)
    target_link_libraries(${target_name} PRIVATE kantus_core)
    if(MSVC AND (KANTUS_LTO OR CMAKE_BUILD_TYPE STREQUAL "Release"))
        target_link_options(${target_name} PRIVATE $<$<NOT:$<CONFIG:Debug>>:/LTCG>)
    endif()
    if(KANTUS_PCH)
        target_precompile_headers(${target_name} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:${CMAKE_CURRENT_SOURCE_DIR}/src/app/KantusPch.h>")
    endif()
    if(KANTUS_ENABLE_ONNX AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/onnxruntime/lib/onnxruntime.dll")
        add_custom_command(TARGET ${target_name} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/onnxruntime/lib/onnxruntime.dll"
                    "$<TARGET_FILE_DIR:${target_name}>/onnxruntime.dll"
            VERBATIM)
    endif()

    # The built-in .kantustemplate folders ship next to the app for installed builds.
    add_custom_command(TARGET ${target_name} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/resources/templates"
                "$<TARGET_FILE_DIR:${target_name}>/resources/templates"
        VERBATIM)
endfunction()

juce_add_gui_app(Kantus
    PRODUCT_NAME "Kantus"
    COMPANY_NAME "Kantus"
    BUNDLE_ID "com.kantus.daw"
    VERSION 0.1.0
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "Kantus records microphone and line audio inputs."
    NEEDS_CURL FALSE
    NEEDS_WEB_BROWSER FALSE
)

target_sources(Kantus
    PRIVATE
        src/app/Main.cpp
        ${KANTUS_INSTRUMENTED_DSP_SOURCES}
)
target_compile_definitions(Kantus PRIVATE KANTUS_BUILD_TESTS=0 KANTUS_DSP_OP_COUNTERS=0)
_kantus_configure_app_target(Kantus)

if(KANTUS_BUILD_TESTS)
    juce_add_gui_app(KantusTests
        PRODUCT_NAME "KantusTests"
        COMPANY_NAME "Kantus"
        BUNDLE_ID "com.kantus.daw.tests"
        VERSION 0.1.0
        MICROPHONE_PERMISSION_ENABLED TRUE
        MICROPHONE_PERMISSION_TEXT "Kantus records microphone and line audio inputs."
        NEEDS_CURL FALSE
        NEEDS_WEB_BROWSER FALSE
    )

    target_sources(KantusTests
        PRIVATE
            src/app/Main.cpp
            ${KANTUS_INSTRUMENTED_DSP_SOURCES}
            ${KANTUS_TEST_SOURCES}
    )
    target_compile_definitions(KantusTests PRIVATE KANTUS_BUILD_TESTS=1 KANTUS_DSP_OP_COUNTERS=1)
    _kantus_configure_app_target(KantusTests)
    # Suites keep whole editor views as locals: the Session Player editor suite's frame is about
    # 1 MB, the Windows default reserve. 16 MB of reserve (address space, not memory) keeps
    # it clear of the main thread's limit.
    if(MSVC)
        target_link_options(KantusTests PRIVATE /STACK:16777216)
    endif()
endif()
