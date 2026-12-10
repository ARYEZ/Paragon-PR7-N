// Hidden test (the "[.]" tag): renders the editor to a PNG for reviewing the UI without a DAW. Run with:
//   PARAGON_SNAPSHOT=editor.png ./ParagonX1Tests "[snapshot]"
// Options (environment variables):
//   PARAGON_SNAPSHOT_WIDTH=n         the window's width (default 1600; 3200 for a sharp 2x look)
//   PARAGON_SNAPSHOT_PAGE=guitar|renders|presets|settings   (guitar, the default)
//   PARAGON_SNAPSHOT_RACK=fretting|noises                  (the GUITAR page's rack on its FRETTING or NOISES page)
//   PARAGON_SNAPSHOT_RACKHIDDEN=1                          (0.6.3: the rack hidden, HIDE RACK pressed)
//   PARAGON_SNAPSHOT_RENDERS=noises                        (the RENDERS page's NOISES tab)
//   PARAGON_SNAPSHOT_PRESET=name     that factory preset loaded
//   PARAGON_SNAPSHOT_PARAMS=id=value,...   parameters set (real units)
//   PARAGON_SNAPSHOT_NOTES=1         a guitar of made-up takes (every string, frets 0-24; the low A, E and B strings
//                                    complete, so RENDERS shows some imported) and a drop A power chord at the 5th fret
//                                    held, lit on the fretboard; =2 an open power chord and a note up the neck; =3 a
//                                    palm-muted D5 (rings) and an open high E (a dot)
//   PARAGON_SNAPSHOT_RENDERS=mute    RENDERS on PALM MUTE
//   PARAGON_SNAPSHOT_FINISH=aurora   the AURORA finish (also =neon or =white); otherwise OBSIDIAN, the default
//   PARAGON_SNAPSHOT_ART=comic       ART STYLE COMIC (0.9.0); otherwise TRON, the default
//   PARAGON_SNAPSHOT_BACKGROUND=<picture>   that JPG / PNG behind the guitar (0.9.0)
//   PARAGON_SNAPSHOT_PROGRESS=1      the progress box: a render import 62% done, with CANCEL
//   PARAGON_SNAPSHOT_UPDATE=lit|ready|waiting|installed   CHECK FOR UPDATES (0.1.3) with a made-up newer release: the key
//                                    lit (and the SETTINGS tab's dot), its panel with the notes, waiting for the DAW, UPDATED TO
//   PARAGON_SNAPSHOT_MIDI=1          demo MIDI links and a knob learning (with PAGE=settings: the links list)
#include <catch2/catch_test_macros.hpp>

#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "ui/ArtStyle.h"
#include "ui/Finish.h"

using namespace guitar;

TEST_CASE ("Render the editor to a PNG", "[.][snapshot]")
{
    const auto env = [] (const char* name) { return juce::SystemStats::getEnvironmentVariable (name, {}); };
    const auto path = juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT", "editor.png");

    ParagonX1AudioProcessor processor;
    const auto rigFolder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ParagonX1SnapshotRigs");
    rigFolder.deleteRecursively();
    processor.useRigFolder (rigFolder);
    processor.setPlayConfigDetails (0, 2, 48000.0, 256);
    processor.prepareToPlay (48000.0, 256);
    REQUIRE (processor.waitUntilIdle (5000));

    const auto page = env ("PARAGON_SNAPSHOT_PAGE");
    if (page == "presets")
    {
        processor.loadRig (*processor.getRigLibrary().findFactory ("Chords"));
        processor.saveCurrentRigAs ("My Djent Chugs");
        processor.saveCurrentRigAs ("Clean Arps");
    }
    if (const auto name = env ("PARAGON_SNAPSHOT_PRESET"); name.isNotEmpty())
        if (const auto* entry = processor.getRigLibrary().findFactory (name))
            processor.loadRig (*entry);
    for (const auto& pair : juce::StringArray::fromTokens (env ("PARAGON_SNAPSHOT_PARAMS"), ",", {}))
        processor.setParameterNow (pair.upToFirstOccurrenceOf ("=", false, false), pair.fromFirstOccurrenceOf ("=", false, false).getFloatValue());

    if (const auto notes = env ("PARAGON_SNAPSHOT_NOTES").getIntValue(); notes > 0)
    {
        auto library = std::make_shared<Library>();
        for (int s = 0; s < numStrings; ++s)
            for (int f = 0; f <= numFrets; ++f)
                for (int l = 0; l < renders::spec (Articulation::sustain).layers; ++l)
                    for (const auto stroke : { Stroke::down, Stroke::up })
                        for (int rr = 0; rr < renders::spec (Articulation::sustain).roundRobins; ++rr)
                        {
                            if (s != 0 && s != 1 && s != 5 && (l != 1 || stroke != Stroke::down || rr != 0))
                                continue;   // only the low A, E and B strings complete
                            auto take = std::make_shared<Take>();
                            take->sampleRate = 8000.0;
                            for (int i = 0; i < 16000; ++i)
                                take->head.push_back (0.3f * (float) std::sin (juce::MathConstants<double>::twoPi * frequencyOf (noteOf (s, f)) * i / 8000.0));
                            take->frames = (juce::int64) take->head.size();
                            library->add (Articulation::sustain, s, f, l, stroke, rr, take);
                        }
        // Palm mutes on the low three strings (one take each degree: enough to show them).
        for (int s = 0; s < 3; ++s)
            for (int f = 0; f <= numFrets; ++f)
                for (int l = 0; l < renders::spec (Articulation::mute).layers; ++l)
                {
                    auto take = std::make_shared<Take>();
                    take->sampleRate = 8000.0;
                    for (int i = 0; i < 8000; ++i)
                        take->head.push_back (0.2f * (float) std::sin (juce::MathConstants<double>::twoPi * frequencyOf (noteOf (s, f)) * i / 8000.0));
                    take->frames = (juce::int64) take->head.size();
                    library->add (Articulation::mute, s, f, l, Stroke::down, 0, take);
                }
        processor.setLibraryForTest (library);
        REQUIRE (processor.waitUntilIdle (5000));
        juce::AudioBuffer<float> buffer (2, 256);
        juce::MidiBuffer midi;
        // =3: a palm-muted D5 (the split map: velocity 30) and an open high E rung out: rings and a dot.
        if (notes == 3)
        {
            midi.addEvent (juce::MidiMessage::noteOn (1, 13, (juce::uint8) 100), 0);
            midi.addEvent (juce::MidiMessage::noteOn (1, 38, (juce::uint8) 30), 1);
            processor.processBlock (buffer, midi);
            midi.clear();
            midi.addEvent (juce::MidiMessage::noteOn (1, 12, (juce::uint8) 100), 0);
            midi.addEvent (juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100), 1);
        }
        else
            for (const auto n : notes == 1 ? std::vector<int> { 38, 45, 50 } : std::vector<int> { 33, 40, 45, 69 })
                midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 110), 0);
        processor.processBlock (buffer, midi);
        midi.clear();
        for (int b = 0; b < 8; ++b)
            processor.processBlock (buffer, midi);
    }
    if (env ("PARAGON_SNAPSHOT_MIDI") == "1")
    {
        MidiLinks links;
        links.link (1, ParamIDs::velocityToVolume);
        links.link (11, ParamIDs::tone);
        links.link (20, ParamIDs::release);
        processor.setMidiLinks (links);
        processor.startMidiLearn (ParamIDs::handPosition);
    }

    {
        // Not saved as the preference.
        const auto f = env ("PARAGON_SNAPSHOT_FINISH");
        Finish::set (f == "aurora" || f == "neon" || f == "white" ? Finish::Type::aurora : Finish::Type::obsidian, false);
        ArtStyle::setStyle (env ("PARAGON_SNAPSHOT_ART") == "comic" ? ArtStyle::Style::comic : ArtStyle::Style::tron, false);
        ArtStyle::setBackground (ArtStyle::Background::grid, false);
        if (const auto picture = env ("PARAGON_SNAPSHOT_BACKGROUND"); picture.isNotEmpty())
            ArtStyle::choosePicture (juce::File (picture), false);
    }
    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    auto* view = dynamic_cast<MainView*> (editor->getChildComponent (0));
    REQUIRE (view != nullptr);
    if (env ("PARAGON_SNAPSHOT_RENDERS") == "mute")
        view->getRendersPage().showArticulation (guitar::Articulation::mute);
    if (page == "presets")
        view->showPage (MainView::Page::presets);
    else if (page == "settings")
        view->showPage (MainView::Page::settings);
    else if (page == "renders")
        view->showPage (MainView::Page::renders);
    view->getRendersPage().refresh();
    if (env ("PARAGON_SNAPSHOT_RACK") == "fretting")
        view->getGuitarView().getRack().setPage (GuitarRack::Page::fretting);
    if (env ("PARAGON_SNAPSHOT_RACK") == "noises")
        view->getGuitarView().getRack().setPage (GuitarRack::Page::noises);
    if (env ("PARAGON_SNAPSHOT_RENDERS") == "noises")
        view->getRendersPage().showNoises();
    if (env ("PARAGON_SNAPSHOT_RACKHIDDEN") == "1")
        processor.setRackHidden (true);   // (refresh shows it)
    view->getGuitarView().refresh();
    view->getFretboard().refresh();
    if (const auto update = env ("PARAGON_SNAPSHOT_UPDATE"); update.isNotEmpty())
    {
        auto& panel = view->getSettingsPage().getUpdatePanel();
        paragon::updates::Answer answer;
        answer.reached = answer.newer = true;
        answer.newest = "0.1.4";
        paragon::updates::Release release;
        release.version = "0.1.4";
        release.notes = "**Slap and pop.** The Slap and Pop keys now play their own takes, rendered with the new "
                        "`slap` lists.\n\n* RENDERS has a SLAP tab\n* the rack's screen names the latched key\n\n## Installing\nUnzip.";
        answer.since.push_back (release);
        answer.asset = paragon::updates::Asset { "ParagonPR7-N-v0.1.4-Windows-VST3.zip", "", 8000000 };
        panel.showAnswer (answer, update == "lit");
        if (update == "waiting")
        {
            // A real unpacked bundle and a "loaded" one in a temporary folder; the helper isn't started.
            static juce::TemporaryFile temp;
            const auto folder = temp.getFile();
            for (const auto& where : { folder.getChildFile ("0.1.4"), folder.getChildFile ("VST3") })
                where.getChildFile ("Paragon PR7-N.vst3/Contents/x86_64-win").createDirectory();
            panel.moduleFile = folder.getChildFile ("VST3/Paragon PR7-N.vst3/Contents/x86_64-win/Paragon PR7-N.vst3");
            panel.updateSource.downloadFolder = folder;
            panel.startHelper = [] (const paragon::updates::HelperPlan&, const juce::File&, juce::String&) { return true; };
            panel.installFrom (folder.getChildFile ("0.1.4"), "0.1.4");
        }
        if (update == "installed")
        {
            juce::TemporaryFile temp (".settings");
            juce::PropertiesFile::Options options;
            auto file = std::make_unique<juce::PropertiesFile> (temp.getFile(), options);
            file->setValue ("updateJustInstalled", JucePlugin_VersionString);
            file->setValue ("updatePendingPid", -1);
            panel.setSettingsForTests (std::move (file));
            panel.showJustInstalled();
        }
    }
    if (env ("PARAGON_SNAPSHOT_PROGRESS") == "1")
        view->getProgressBox().show ({ "IMPORTING STRING 7 (LOW A)", [] { return 0.62; }, [] {} });

    const auto width = juce::jmax (960, juce::SystemStats::getEnvironmentVariable ("PARAGON_SNAPSHOT_WIDTH", "1600").getIntValue());
    editor->setSize (width, width * 9 / 16);
    editor->resized();
    view->getFretboard().refresh();
    view->getGuitarView().refresh();

    const auto image = editor->createComponentSnapshot (editor->getLocalBounds());
    juce::File file (juce::File::getCurrentWorkingDirectory().getChildFile (path));
    file.deleteFile();
    juce::FileOutputStream stream (file);
    REQUIRE (stream.openedOk());
    REQUIRE (juce::PNGImageFormat().writeImageToStream (image, stream));
}
