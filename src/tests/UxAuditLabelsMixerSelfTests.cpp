#include "tests/UxAuditLabelsMixerSelfTests.h"

#include "dsp/ChannelEqProcessor.h"
#include "dsp/QuickSamplerPlugin.h"
#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/BuiltInEffects.h"
#include "engine/KomitesPlugins.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "ui/CommandRegistry.h"
#include "ui/ListEditorModel.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ChannelStripComponent.h"
#include "ui/views/MixerViewComponent.h"
#include "ui/views/PianoRollComponent.h"
#include "ui/views/QuickSamplerView.h"

#include <array>
#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

bool containsIgnoreCase(const juce::String& text, const juce::String& needle)
{
    return text.containsIgnoreCase(needle);
}

bool anyStringContains(const juce::StringArray& strings, const juce::String& needle)
{
    for (const auto& text : strings) {
        if (containsIgnoreCase(text, needle))
            return true;
    }
    return false;
}

// The label of the last top-level item of a menu, or empty when the menu is empty.
juce::String lastTopLevelItemText(const juce::PopupMenu& menu)
{
    juce::String last;
    juce::PopupMenu::MenuItemIterator iterator(menu, false);
    while (iterator.next())
        last = iterator.getItem().text;
    return last;
}

// The first top-level item with the given id, or nullptr.
const juce::PopupMenu::Item* findTopLevelItem(const juce::PopupMenu& menu, int itemId)
{
    juce::PopupMenu::MenuItemIterator iterator(menu, false);
    while (iterator.next()) {
        if (iterator.getItem().itemID == itemId)
            return &iterator.getItem();
    }
    return nullptr;
}

bool hasTopLevelText(const juce::PopupMenu& menu, const juce::String& text)
{
    juce::PopupMenu::MenuItemIterator iterator(menu, false);
    while (iterator.next()) {
        if (iterator.getItem().text == text)
            return true;
    }
    return false;
}

bool hasTopLevelSubMenu(const juce::PopupMenu& menu, const juce::String& text)
{
    juce::PopupMenu::MenuItemIterator iterator(menu, false);
    while (iterator.next()) {
        if (iterator.getItem().text == text && iterator.getItem().subMenu != nullptr)
            return true;
    }
    return false;
}

bool hasTopLevelHeaderContaining(const juce::PopupMenu& menu, const juce::String& needle)
{
    juce::PopupMenu::MenuItemIterator iterator(menu, false);
    while (iterator.next()) {
        const auto& item = iterator.getItem();
        if (item.isSectionHeader && item.text.contains(needle))
            return true;
    }
    return false;
}

} // namespace

int runUxAuditLabelsMixerSelfTests(AudioSession& session,
                                   const std::function<void(const juce::String&, bool)>& check)
{
    int failures = 0;

    auto report = [&](const juce::String& name, bool ok) {
        check(name, ok);
        if (!ok)
            ++failures;
    };

    NormaLookAndFeel laf;
    PluginHostManager host(session.getEngine());

    // 1. Tab captions are Mixer and Piano Roll; no hand-typed shortcut letters without a provider
    {
        auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController pc(session.getEngine(), *editPtr);
        MixerViewComponent mixer(*editPtr, host, pc, laf);
        const auto strings = mixer.getVisibleStringsForTests();

        const bool captions = strings[0] == "Mixer" && strings[2] == "Piano Roll";
        const bool noHints = !anyStringContains(strings, "(P)") && !anyStringContains(strings, "(X)")
                             && !anyStringContains(strings, "(E)");
        report("UX audit labels mixer: tab captions are Mixer and Piano Roll with no shortcut letters",
               captions && noHints);
    }

    // 2. Tooltip shortcut hints come from the command provider
    {
        auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController pc(session.getEngine(), *editPtr);
        MixerViewComponent mixer(*editPtr, host, pc, laf);
        mixer.setShortcutTextProvider([](const juce::String& id) {
            return id == "kantus.view.toggleMixer" ? juce::String("X")
                   : id == "kantus.view.togglePianoRoll" ? juce::String("E")
                   : juce::String();
        });
        const auto strings = mixer.getVisibleStringsForTests();
        report("UX audit labels mixer: mixer tab tooltip takes its hint from the command provider",
               strings[1] == "Mixer (X)" && strings[3] == "Piano Roll (E)");

        mixer.setShortcutTextProvider({});
        const auto bare = mixer.getVisibleStringsForTests();
        report("UX audit labels mixer: tooltips drop the hint when no provider is set",
               bare[1] == "Mixer" && bare[3] == "Piano Roll");
    }

    // 3. No visible mixer string uses the retired aux names; the add button reads + Bus
    {
        auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController pc(session.getEngine(), *editPtr);
        MixerViewComponent mixer(*editPtr, host, pc, laf);
        const auto strings = mixer.getVisibleStringsForTests();
        const bool banned = anyStringContains(strings, "Bus Return") || anyStringContains(strings, "Aux Bus")
                            || anyStringContains(strings, "Return");
        report("UX audit labels mixer: no mixer control says Aux Bus, Bus Return or Return",
               !banned && strings[12] == "+ Bus"
                   && strings[13] == "Add a bus, so several tracks can share an effect.");
    }

    // 4. Bus strips are named Bus N and their routing reads Bus N, with the custom name after a dot
    {
        auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& edit = *editPtr;
        ProjectController pc(session.getEngine(), edit);
        pc.addAuxBusTrack("Bus 1", 0);
        pc.addAuxBusTrack("Hall", 1);

        ChannelStripComponent strip(edit, host, pc, laf, false);
        const auto entries = strip.getAuxBusMenuEntries();
        juce::String first;
        juce::String second;
        for (const auto& entry : entries) {
            if (entry.busIndex == 0)
                first = entry.label;
            if (entry.busIndex == 1)
                second = entry.label;
        }
        report("UX audit labels mixer: bus strips read Bus 1 and renamed buses read Bus 2 with the name",
               first == "Bus 1" && second == "Bus 2 " + juce::String::fromUTF8("\xc2\xb7") + " Hall");
    }

    // 5. The FX button opens the list of inserted plugins with Add last
    {
        auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& edit = *editPtr;
        ProjectController pc(session.getEngine(), edit);
        auto* track = pc.addAudioTrack("Labels FX List");
        bool ok = (track != nullptr);
        if (ok) {
            host.insertBuiltInOnTrack(*track, ChannelEqPlugin::xmlTypeName);
            ChannelStripComponent strip(edit, host, pc, laf, false);
            strip.setTrack(track);
            auto menu = strip.buildFxListMenuForTests();
            ok = lastTopLevelItemText(menu) == "Add" && hasTopLevelHeaderContaining(menu, "Effects on this track");
        }
        report("UX audit labels mixer: FX list opens with inserted plugins and ends with Add", ok);
    }

    // 5b. The docked mixer has room for one insert row: the others are never hidden without a word
    {
        auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& edit = *editPtr;
        ProjectController pc(session.getEngine(), edit);
        auto* track = pc.addAudioTrack("Labels FX Room");
        bool ok = track != nullptr;
        juce::StringArray seen;

        for (int inserts = 0; ok && inserts <= 3; ++inserts) {
            if (inserts > 0)
                host.insertBuiltInOnTrack(*track, ChannelEqPlugin::xmlTypeName);

            ChannelStripComponent strip(edit, host, pc, laf, false);
            strip.setTrack(track);
            strip.setSize(128, 368);
            const int count = static_cast<int>(strip.collectInsertEffectsForTest().size());
            const auto add = strip.getAddFxBoundsForTest();
            const auto first = strip.getFxSlotBoundsForTest(0);
            const bool hidden = count > 1 && strip.getFxSlotBoundsForTest(1).isEmpty();
            seen.add(juce::String(count) + (hidden ? " hidden" : " shown") + " " + add.toString());

            // With inserts, the row holds the first one and a slot beside it that opens the rest.
            if (count > 0 && strip.getFxSlotBoundsForTest(1).isEmpty())
                ok = add.getWidth() >= 24 && add.getHeight() >= 24 && add.getY() == first.getY()
                     && add.getX() >= first.getRight() && first.getWidth() >= 24
                     && strip.getTooltipAt(add.getCentre())
                            == (hidden ? "Show every effect on this track." : "Add an effect.");
            ok = ok && count == inserts;
        }
        report("UX audit labels mixer: a short strip says how many inserts it hides (" + seen.joinIntoString(", ") + ")", ok);
    }

    // 6. The FX menu tick means the plugin is enabled; a bypassed plugin says (Bypassed)
    {
        auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& edit = *editPtr;
        ProjectController pc(session.getEngine(), edit);
        auto* track = pc.addAudioTrack("Labels FX Tick");
        bool ok = (track != nullptr);
        if (ok) {
            auto plugin = host.insertBuiltInOnTrack(*track, ChannelEqPlugin::xmlTypeName);
            ok = (plugin != nullptr);
            if (ok) {
                ChannelStripComponent strip(edit, host, pc, laf, false);
                strip.setTrack(track);

                auto enabledMenu = strip.buildFxContextMenuForTests(*plugin);
                const auto* enabledItem = findTopLevelItem(enabledMenu, 2);
                const bool tickedWhenEnabled = enabledItem != nullptr && enabledItem->isTicked;
                const bool noBypassedHeader = !hasTopLevelHeaderContaining(enabledMenu, "(off)");

                plugin->setEnabled(false);
                auto bypassedMenu = strip.buildFxContextMenuForTests(*plugin);
                const auto* bypassedItem = findTopLevelItem(bypassedMenu, 2);
                const bool unticked = bypassedItem != nullptr && !bypassedItem->isTicked;
                const bool headerSaysBypassed = hasTopLevelHeaderContaining(bypassedMenu, "(off)");

                ok = tickedWhenEnabled && noBypassedHeader && unticked && headerSaysBypassed;
            }
        }
        report("UX audit labels mixer: FX menu tick follows enabled and plugins that are off say (off)", ok);
    }

    // Kantus puts the place where Magenta plays back at once, so Remove would do nothing.
    {
        auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& edit = *editPtr;
        ProjectController pc(session.getEngine(), edit);
        auto* track = pc.addAudioTrack("Labels Player");
        auto player = track != nullptr ? edit.getPluginCache().createNewPlugin(te::createValueTree(te::IDs::PLUGIN, te::IDs::type, komites::KomitesPlayerPlugin::xmlTypeName))
                                       : te::Plugin::Ptr();
        bool ok = player != nullptr;
        if (ok) {
            track->pluginList.insertPlugin(player, 0, nullptr);
            ChannelStripComponent strip(edit, host, pc, laf, false);
            strip.setTrack(track);
            const auto menu = strip.buildFxContextMenuForTests(*player);
            ok = findTopLevelItem(menu, 1) != nullptr && findTopLevelItem(menu, 2) != nullptr && findTopLevelItem(menu, 3) == nullptr;
        }
        report("UX audit labels mixer: the place where Magenta plays can be turned off but not removed", ok);
    }

    // 7. Replace offers the same categorized native audio/MIDI suite and VST3 list as Add, with Search FX
    {
        auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& edit = *editPtr;
        ProjectController pc(session.getEngine(), edit);
        ChannelStripComponent strip(edit, host, pc, laf, false);
        auto menu = strip.buildReplaceFxMenuForTests();
        const bool hasCategories = hasTopLevelHeaderContaining(menu, "EQ and filter")
                                   && hasTopLevelHeaderContaining(menu, "Dynamics")
                                   && hasTopLevelHeaderContaining(menu, "Echo and space")
                                   && hasTopLevelHeaderContaining(menu, "Colour and pitch")
                                   && hasTopLevelSubMenu(menu, "Modulation");
        report("UX audit labels mixer: Replace offers categorized native FX and Search FX like Add",
               hasCategories && hasTopLevelText(menu, "Search Effects..."));
    }

    // 8. The automation mode pill follows the track mode
    {
        auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& edit = *editPtr;
        ProjectController pc(session.getEngine(), edit);
        auto* track = pc.addAudioTrack("Labels Automation");
        bool ok = (track != nullptr);
        if (ok) {
            ChannelStripComponent strip(edit, host, pc, laf, false);
            strip.setTrack(track);
            strip.setBounds(0, 0, 160, 640);

            AutomationController automation(edit);
            automation.setTrackMode(*track, AutomationController::Mode::touch);
            const bool touch = strip.getAutomationModeLabelForTests() == "Touch";
            automation.setTrackMode(*track, AutomationController::Mode::write);
            const bool write = strip.getAutomationModeLabelForTests() == "Write";
            automation.setTrackMode(*track, AutomationController::Mode::off);
            const bool off = strip.getAutomationModeLabelForTests().isEmpty();
            ok = touch && write && off;
        }
        report("UX audit labels mixer: automation mode pill text follows the track mode", ok);
    }

    // 9. Quick Sampler labels are words and every control has a tooltip
    {
        auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& edit = *editPtr;
        ProjectController pc(session.getEngine(), edit);
        auto* track = pc.addAudioTrack("Labels Sampler");
        auto samplerPtr = (track != nullptr) ? host.insertBuiltInOnTrack(*track, QuickSamplerPlugin::xmlTypeName)
                                             : nullptr;
        auto* sampler = dynamic_cast<QuickSamplerPlugin*>(samplerPtr.get());
        bool ok = (sampler != nullptr);
        if (ok) {
            juce::AudioBuffer<float> clicks(2, 48000);
            clicks.clear();
            for (const int at : { 10000, 30000 })
                for (int channel = 0; channel < 2; ++channel)
                    clicks.setSample(channel, at, 1.0f);
            sampler->setSampleForTest(clicks, 48000.0, 60);
            sampler->detectTransients();

            QuickSamplerView view(*sampler, laf);
            view.setSize(720, 432);
            // Captions are words: none is a two-letter code such as "st" or "ct" or an "A / D" pair
            const auto strings = view.getVisibleStringsForTests();
            ok = !strings.isEmpty() && anyStringContains(strings, "2 of 2 slices") && !anyStringContains(strings, " / ");
            for (const auto& text : strings) {
                if (text.length() == 2 && text.containsOnly("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ")) {
                    ok = false;
                    break;
                }
            }
        }
        report("UX audit labels mixer: Quick Sampler labels are words and the slice readout is spelled out", ok);
    }

    // 10. Piano roll and list editor strings contain no clip; Quantize is spelled out
    {
        auto editPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        PianoRollComponent pianoRoll(*editPtr, laf);
        pianoRoll.setShortcutTextProvider([](const juce::String& id) {
            return id == "kantus.edit.quantize" ? juce::String("Q") : juce::String();
        });
        const auto strings = pianoRoll.getVisibleStringsForTests();
        bool ok = !anyStringContains(strings, "clip") && strings[4] == "Quantize"
                  && strings[5].startsWith("Move the selected notes onto the grid, or all of them")
                  && strings[5].endsWith("(Q)");

        const std::array<ListEditorModel::Tab, 4> tabs {
            ListEditorModel::Tab::events, ListEditorModel::Tab::markers,
            ListEditorModel::Tab::tempo, ListEditorModel::Tab::signature
        };
        const std::array<ListEditorModel::EventLevel, 2> levels {
            ListEditorModel::EventLevel::regions, ListEditorModel::EventLevel::events
        };
        for (auto tab : tabs) {
            for (auto level : levels) {
                for (const auto& title : ListEditorModel::columnTitles(tab, level)) {
                    if (containsIgnoreCase(title, "clip"))
                        ok = false;
                }
            }
        }
        report("UX audit labels mixer: piano roll and list editor strings contain no clip", ok);
    }

    // 11. Audit32 7.10: the Logic wording keeps every command id, and Event Lists shows D.
    {
        commands::CommandRegistry registry;
        for (auto spec : commands::makeCoreCommandCatalog())
            registry.add(std::move(spec));

        const bool quickPunch = registry.displayLabel("kantus.punch.setAllowQuickPunchIn")
                                == "Punch In While Playing";
        const bool emphasize = registry.displayLabel("kantus.transport.toggleMetronomeEmphasis")
                               == "Accent the First Beat";
        const bool instrumentTrack = registry.displayLabel("kantus.track.newMidi")
                                     == "New Instrument Track";
        report("Audit32 7.10 the Logic labels keep their command ids",
               quickPunch && emphasize && instrumentTrack);

        report("Audit32 7.10 Event Lists shows the D shortcut",
               registry.displayLabel("kantus.view.toggleLists") == "Event Lists"
                   && registry.shortcutText("kantus.view.toggleLists") == "D");
    }

    return failures;
}

} // namespace kantus::tests
