// CHECK FOR UPDATES (0.1.3): engine/Updates.* (PR7-S's, copied unchanged from its e2c3800) without a network, PR7-N's
// UpdateSource, finding the loaded .vst3 bundle, and the panel on SETTINGS with an answer handed in. Most of this is
// PR7-S's tests/UpdateTests.cpp at e2c3800, shaped for PR7-N's releases. `[.updates-live]` really asks GitHub
// (hidden: run it by hand).
#include <catch2/catch_test_macros.hpp>

#include <thread>

#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "engine/Updates.h"
#include "ui/DockPanels.h"
#include "ui/MainView.h"
#include "ui/UpdatePanel.h"

using namespace paragon::updates;

namespace
{
    // Shaped like GitHub's answer for this repository (fields we don't read left out): newest first, a draft and a
    // prerelease that mustn't count, one release with no Linux zip.
    const char* releasesJson = R"([
      { "tag_name": "v0.2.0", "name": "Paragon PR7-N v0.2.0", "draft": true, "prerelease": false,
        "body": "a draft", "html_url": "https://example.com/draft", "assets": [] },
      { "tag_name": "v0.1.9-beta", "name": "beta", "draft": false, "prerelease": true,
        "body": "a prerelease", "html_url": "https://example.com/beta", "assets": [] },
      { "tag_name": "v0.1.5", "name": "Paragon PR7-N v0.1.5", "draft": false, "prerelease": false,
        "html_url": "https://github.com/ARYEZ/Paragon-PR7-N/releases/tag/v0.1.5",
        "body": "## 0.1.5\n\n**Slap.** The `Slap` key and [a link](https://example.com).\n\n* one\n* two\n\n## Installing\n\nUnzip it.",
        "assets": [
          { "name": "ParagonPR7-N-v0.1.5-Linux-VST3.zip", "size": 9123456,
            "browser_download_url": "https://github.com/ARYEZ/Paragon-PR7-N/releases/download/v0.1.5/ParagonPR7-N-v0.1.5-Linux-VST3.zip" },
          { "name": "ParagonPR7-N-v0.1.5-Windows-VST3.zip", "size": 8123456,
            "browser_download_url": "https://github.com/ARYEZ/Paragon-PR7-N/releases/download/v0.1.5/ParagonPR7-N-v0.1.5-Windows-VST3.zip" } ] },
      { "tag_name": "v0.1.4", "name": "Paragon PR7-N v0.1.4", "draft": false, "prerelease": false,
        "body": "## 0.1.4\n- **Pop** keys.\n\n## Installing\nnot this", "html_url": "x",
        "assets": [ { "name": "ParagonPR7-N-v0.1.4-Windows-VST3.zip", "size": 10, "browser_download_url": "w" } ] },
      { "tag_name": "v0.1.3", "name": "Paragon PR7-N v0.1.3", "draft": false, "prerelease": false,
        "body": "ours", "html_url": "y", "assets": [] },
      { "tag_name": "v0.1.2", "name": "old", "draft": false, "prerelease": false, "body": "older", "html_url": "z", "assets": [] }
    ])";

    UpdateSource sourceAt (const juce::String& version)
    {
        auto s = UpdatePanel::source();
        s.currentVersion = version;
        return s;
    }

    std::vector<Release> releases()
    {
        juce::String error;
        return parseReleases (releasesJson, error);
    }

    // A folder shaped as an unpacked release zip: Paragon PR7-N.vst3/Contents/<arch>/Paragon PR7-N.<ext>.
    juce::File makeBundle (const juce::File& parent, const juce::String& contents)
    {
        const auto bundle = parent.getChildFile ("Paragon PR7-N.vst3");
        const auto binary = bundle.getChildFile ("Contents").getChildFile ("x86_64-linux").getChildFile ("Paragon PR7-N.so");
        binary.getParentDirectory().createDirectory();
        binary.replaceWithText (contents);
        return bundle;
    }
}

TEST_CASE ("0.1.3: versions compare number by number; PR7-N's own source", "[updates]")
{
    CHECK (compareVersions ("0.1.3", "0.1.10") < 0);       // (not as text)
    CHECK (compareVersions ("0.9.10", "0.9.9") > 0);
    CHECK (compareVersions ("v0.1.3", "0.1.3") == 0);
    CHECK (compareVersions ("1.2", "1.2.0") == 0);
    CHECK (compareVersions ("1.2.3-beta", "1.2.3") == 0);
    CHECK (versionOfTag ("v0.1.3") == "0.1.3");
    CHECK (versionNumbers ("garbage").empty());

    const auto s = UpdatePanel::source();
    CHECK (s.currentVersion == JucePlugin_VersionString);
    CHECK (s.product == "Paragon PR7-N");
    CHECK (s.releasesUrl() == "https://api.github.com/repos/ARYEZ/Paragon-PR7-N/releases?per_page=30");
    CHECK (s.assetEndingFor (Platform::windows) == "-Windows-VST3.zip");
    CHECK (s.assetEndingFor (Platform::linux) == "-Linux-VST3.zip");
    CHECK (s.assetEndingFor (Platform::mac).isEmpty());
    CHECK (s.downloadFolder == juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                   .getChildFile ("Paragon/Paragon PR7-N/Updates"));
}

TEST_CASE ("0.1.3: GitHub's releases read, drafts and prereleases left out", "[updates]")
{
    juce::String error;
    const auto list = parseReleases (releasesJson, error);
    CHECK (error.isEmpty());
    REQUIRE (list.size() == 4);
    CHECK (list[0].version == "0.1.5");
    CHECK (list[3].version == "0.1.2");
    REQUIRE (list[0].assets.size() == 2);
    CHECK (list[0].assetEndingWith ("-Windows-VST3.zip")->name == "ParagonPR7-N-v0.1.5-Windows-VST3.zip");
    CHECK (list[0].assetEndingWith ("-macOS.zip") == nullptr);

    juce::String limited;
    CHECK (parseReleases (R"({ "message": "API rate limit exceeded" })", limited).empty());
    CHECK (limited.contains ("rate limit"));
    juce::String bad;
    CHECK (parseReleases ("<html>", bad).empty());
    CHECK (bad.isNotEmpty());
}

TEST_CASE ("0.1.3: the answer: newer or not, the notes since ours, PR7-N's zip for this computer", "[updates]")
{
    const auto list = releases();
    const auto ours = answerFrom (sourceAt ("0.1.3"), list, Platform::windows);
    CHECK (ours.reached);
    CHECK (ours.newer);
    CHECK (ours.newest == "0.1.5");
    REQUIRE (ours.since.size() == 2);   // 0.1.5 and 0.1.4, not ours or older
    REQUIRE (ours.asset.has_value());
    CHECK (ours.asset->name == "ParagonPR7-N-v0.1.5-Windows-VST3.zip");
    CHECK (answerFrom (sourceAt ("0.1.3"), list, Platform::linux).asset->name == "ParagonPR7-N-v0.1.5-Linux-VST3.zip");
    const auto mac = answerFrom (sourceAt ("0.1.3"), list, Platform::mac);
    CHECK (! mac.asset.has_value());
    CHECK (mac.noAsset.contains ("macOS"));

    const auto notes = ours.notesText ("## Installing");
    CHECK (notes.contains ("Slap. The Slap key and a link."));
    CHECK (notes.contains ("- one\n- two"));
    CHECK (notes.contains ("- Pop keys."));
    CHECK (! notes.contains ("Unzip it"));
    CHECK (! notes.contains ("not this"));
    CHECK (! notes.contains ("**"));

    const auto upToDate = answerFrom (sourceAt ("0.1.5"), list, Platform::windows);
    CHECK (! upToDate.newer);
    CHECK (upToDate.since.empty());
    CHECK (! answerFrom (sourceAt ("0.2.0"), list, Platform::windows).newer);   // (ahead of the releases: a build here)
}

TEST_CASE ("0.1.3: the loaded .vst3 bundle found from the module's path", "[updates]")
{
    // Linux: the binary is Paragon PR7-N.so inside the bundle.
    CHECK (UpdatePanel::bundleOf (juce::File ("/home/me/.vst3/Paragon PR7-N.vst3/Contents/x86_64-linux/Paragon PR7-N.so"))
           == juce::File ("/home/me/.vst3/Paragon PR7-N.vst3"));
    // Windows' layout: the binary is itself called Paragon PR7-N.vst3, so the search starts at its folder.
    CHECK (UpdatePanel::bundleOf (juce::File ("/c/Common Files/VST3/Paragon PR7-N.vst3/Contents/x86_64-win/Paragon PR7-N.vst3"))
           == juce::File ("/c/Common Files/VST3/Paragon PR7-N.vst3"));
    // A single-file VST3, or a test program: none.
    CHECK (UpdatePanel::bundleOf (juce::File ("/c/Common Files/VST3/Paragon PR7-N.vst3")) == juce::File());
    CHECK (UpdatePanel::bundleOf (juce::File ("/home/me/build/tests/ParagonX1Tests")) == juce::File());
    CHECK (UpdatePanel::bundleOf (juce::File::getSpecialLocation (juce::File::currentExecutableFile)) == juce::File());
   #if JUCE_WINDOWS
    CHECK (UpdatePanel::bundleOf (juce::File ("C:\\Program Files\\Common Files\\VST3\\Paragon PR7-N.vst3\\Contents\\x86_64-win\\Paragon PR7-N.vst3"))
           == juce::File ("C:\\Program Files\\Common Files\\VST3\\Paragon PR7-N.vst3"));
   #endif
}

TEST_CASE ("0.1.3: the helper scripts quote every path and wait for the process", "[updates]")
{
   #if JUCE_WINDOWS
    HelperPlan plan;
    plan.copies.push_back ({ juce::File ("C:\\Users\\Me\\Documents\\Paragon\\Paragon PR7-N\\Updates\\0.1.5\\Paragon PR7-N.vst3"),
                             juce::File ("C:\\Program Files\\Common Files\\VST3\\Paragon PR7-N.vst3") });
    plan.waitForPid = 4321;
    plan.waitSeconds = 86400;
    plan.log = juce::File ("C:\\Users\\Me\\Documents\\Paragon\\Paragon PR7-N\\Updates\\update log.txt");
    const auto windows = helperScript (plan, Platform::windows);
    CHECK (windows.contains ("tasklist /FI \"PID eq 4321\""));
    CHECK (windows.contains ("robocopy \"C:\\Users\\Me\\Documents\\Paragon\\Paragon PR7-N\\Updates\\0.1.5\\Paragon PR7-N.vst3\" \"C:\\Program Files\\Common Files\\VST3\\Paragon PR7-N.vst3\" /E"));
    CHECK (windows.contains ("GEQ 86400"));
    CHECK (! windows.contains ("start \"\""));   // (a plug-in restarts nothing)
   #else
    HelperPlan linux;
    linux.copies.push_back ({ juce::File ("/home/me/Documents/Paragon/Paragon PR7-N/Updates/0.1.5/Paragon PR7-N.vst3"),
                              juce::File ("/home/me/.vst3/it's Paragon PR7-N.vst3") });
    linux.waitForPid = 4321;
    linux.waitSeconds = 86400;
    linux.log = juce::File ("/home/me/update log.txt");
    const auto sh = helperScript (linux, Platform::linux);
    CHECK (sh.startsWith ("#!/bin/sh"));
    CHECK (sh.contains ("while kill -0 4321"));
    CHECK (sh.contains ("-ge 86400"));
    CHECK (sh.contains ("cp -a '/home/me/Documents/Paragon/Paragon PR7-N/Updates/0.1.5/Paragon PR7-N.vst3'/. '/home/me/.vst3/it'\\''s Paragon PR7-N.vst3'/"));
    CHECK (sh.contains (">> '/home/me/update log.txt'"));
    CHECK (! sh.contains ("nohup"));   // (a plug-in restarts nothing)
   #endif
    // cmd /c takes away the outer pair of quotes, so a path with spaces needs two pairs (PR7-S 0.299.1).
    CHECK (helperCommandLine ("C:\\Users\\me\\Documents\\Paragon\\Paragon PR7-N\\Updates\\update.cmd")
           == "/d /c \"\"C:\\Users\\me\\Documents\\Paragon\\Paragon PR7-N\\Updates\\update.cmd\"\"");
}

TEST_CASE ("0.1.3: a folder tried for writing, a release zip unpacked and its bundle found", "[updates]")
{
    const juce::TemporaryFile temp;
    const auto folder = temp.getFile();
    REQUIRE (folder.createDirectory());
    CHECK (canWriteTo (folder));
    CHECK (folder.getNumberOfChildFiles (juce::File::findFilesAndDirectories) == 0);   // (the probe removed)
    CHECK (! canWriteTo (folder.getChildFile ("missing")));

    // A zip shaped as this repository's release zips: one Paragon PR7-N.vst3 folder at the top.
    const auto source = folder.getChildFile ("source");
    makeBundle (source, "new");
    juce::ZipFile::Builder builder;
    for (const auto& entry : juce::RangedDirectoryIterator (source, true, "*", juce::File::findFiles))
        builder.addFile (entry.getFile(), 6, entry.getFile().getRelativePathFrom (source).replaceCharacter ('\\', '/'));
    const auto zip = folder.getChildFile ("ParagonPR7-N-v0.1.5-Linux-VST3.zip");
    {
        juce::FileOutputStream out (zip);
        REQUIRE (builder.writeToStream (out, nullptr));
    }
    const auto into = folder.getChildFile ("0.1.5");
    into.getChildFile ("leftover.txt").create();   // (emptied first)
    juce::String error;
    REQUIRE (extractZip (zip, into, error));
    CHECK (error.isEmpty());
    CHECK (! into.getChildFile ("leftover.txt").exists());
    CHECK (into.getChildFile ("Paragon PR7-N.vst3").isDirectory());
    CHECK (findFileNamed (into, "Paragon PR7-N.so").loadFileAsString() == "new");

    const auto broken = folder.getChildFile ("broken.zip");
    broken.replaceWithText ("not a zip");
    juce::String brokenError;
    CHECK (! extractZip (broken, folder.getChildFile ("b"), brokenError));
    CHECK (brokenError.isNotEmpty());
}

#if ! JUCE_WINDOWS
TEST_CASE ("0.1.3: the Linux helper waits for the process, then copies the bundle over the loaded one", "[updates]")
{
    const juce::TemporaryFile temp;
    const auto folder = temp.getFile();
    const auto from = makeBundle (folder.getChildFile ("new version"), "new");
    const auto to = makeBundle (folder.getChildFile ("VST3 folder"), "old");
    to.getChildFile ("keep.txt").replaceWithText ("mine");

    juce::ChildProcess sleeper;   // (stands in for the DAW: it says its own id first, then sleeps)
    REQUIRE (sleeper.start (juce::StringArray { "/bin/sh", "-c", "echo $$; exec sleep 1" }));
    juce::String said;
    char buffer[1];   // (one byte at a time: JUCE reads the pipe with fread, which waits for the whole buffer or the end)
    for (int i = 0; i < 100 && ! said.containsChar ('\n'); ++i)
    {
        const auto got = sleeper.readProcessOutput (buffer, (int) sizeof (buffer));
        if (got > 0)
            said += juce::String::fromUTF8 (buffer, got);
        else
            juce::Thread::sleep (10);
    }
    const auto sleeperId = said.trim().getIntValue();
    REQUIRE (sleeperId > 0);
    HelperPlan plan;
    plan.copies.push_back ({ from, to });
    plan.waitForPid = sleeperId;
    plan.waitSeconds = 86400;
    plan.log = folder.getChildFile ("update log.txt");
    const auto script = folder.getChildFile ("update.sh");
    script.replaceWithText (helperScript (plan, Platform::linux), false, false, "\n");
    std::thread reaper ([&sleeper] { sleeper.waitForProcessToFinish (10000); });   // (a zombie still answers kill -0)
    const auto started = juce::Time::getMillisecondCounterHiRes();
    juce::ChildProcess helper;
    REQUIRE (helper.start (juce::StringArray { "/bin/sh", script.getFullPathName() }));
    helper.waitForProcessToFinish (20000);
    reaper.join();
    INFO (script.loadFileAsString() + "\n---\n" + plan.log.loadFileAsString());
    CHECK (juce::Time::getMillisecondCounterHiRes() - started > 500.0);   // (it waited for the "DAW")
    CHECK (helper.getExitCode() == 0);
    CHECK (findFileNamed (to, "Paragon PR7-N.so").loadFileAsString() == "new");
    CHECK (to.getChildFile ("keep.txt").loadFileAsString() == "mine");
    CHECK (plan.log.loadFileAsString().contains ("Copied."));
}
#endif

TEST_CASE ("0.1.3: SETTINGS' key, toggle and panel with the answer handed in", "[updates]")
{
    ParagonX1AudioProcessor processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    auto* view = dynamic_cast<MainView*> (editor->getChildComponent (0));
    REQUIRE (view != nullptr);
    auto& page = view->getSettingsPage();
    auto& panel = page.getUpdatePanel();
    CHECK (page.getCheckUpdatesKey().getButtonText() == "CHECK FOR UPDATES");
    CHECK (page.getAutoUpdatesToggle().getToggleState());   // (on by default)
    CHECK (! panel.checkIfDue());   // (never in tests: no settings file, no host)
    CHECK (! panel.isChecking());
    CHECK (panel.getState() == UpdatePanel::State::hidden);

    auto source = UpdatePanel::source();
    // A quiet check finding nothing: nothing shown, nothing lit.
    source.currentVersion = "0.1.5";
    panel.showAnswer (answerFrom (source, releases(), Platform::windows), true);
    CHECK (! panel.isVisible());
    CHECK (! page.isUpdateKeyLit());

    // A quiet check finding a newer one: the key lit, no panel.
    source.currentVersion = "0.1.3";
    panel.showAnswer (answerFrom (source, releases(), Platform::windows), true);
    CHECK (! panel.isVisible());
    CHECK (page.isUpdateKeyLit());
    CHECK (page.getCheckUpdatesKey().getButtonText() == "UPDATE READY");

    // Asked: the panel with the notes and the three keys.
    panel.showAnswer (answerFrom (source, releases(), Platform::windows), false);
    CHECK (panel.isVisible());
    CHECK (panel.getState() == UpdatePanel::State::ready);
    CHECK (panel.getTitle() == "0.1.5 IS READY");
    CHECK (panel.getNotes().contains ("Slap."));
    CHECK (panel.getUpdateNowKey().isVisible());
    CHECK (panel.getDownloadKey().isVisible());
    CHECK (panel.getLaterKey().isVisible());
    CHECK (! panel.getCloseKey().isVisible());
    panel.getLaterKey().onClick();
    CHECK (! panel.isVisible());
    CHECK (page.isUpdateKeyLit());   // (still lit after LATER)

    // Up to date; failed.
    source.currentVersion = "0.1.5";
    panel.showAnswer (answerFrom (source, releases(), Platform::windows), false);
    CHECK (panel.getState() == UpdatePanel::State::upToDate);
    CHECK (panel.getTitle() == "UP TO DATE: " + juce::String (JucePlugin_VersionString));   // (the version running)
    CHECK (! panel.getUpdateNowKey().isVisible());
    CHECK (panel.getCheckAgainKey().isVisible());
    CHECK (! page.isUpdateKeyLit());
    Answer failed;
    failed.error = "Couldn't reach GitHub";
    panel.showAnswer (failed, false);
    CHECK (panel.getState() == UpdatePanel::State::failed);
    CHECK (panel.getSubtitle().contains ("COULDN'T REACH GITHUB"));
    panel.getCloseKey().onClick();
    CHECK (! panel.isVisible());
}

TEST_CASE ("0.1.3: the update settings; UPDATED TO once after the next load", "[updates]")
{
    UpdatePanel panel;
    const juce::TemporaryFile temp (".settings");
    juce::PropertiesFile::Options options;
    panel.setSettingsForTests (std::make_unique<juce::PropertiesFile> (temp.getFile(), options));
    juce::PropertiesFile file (temp.getFile(), options);
    const auto reread = [&] { file.reload(); };

    CHECK (panel.getAutoCheck());
    panel.setAutoCheck (false);
    reread();
    CHECK (! file.getBoolValue ("updateCheckAuto", true));
    CHECK (! panel.checkIfDue());   // (turned off)
    panel.setAutoCheck (true);

    // Checked an hour ago: not due again today.
    juce::PropertiesFile writer (temp.getFile(), options);
    writer.setValue ("updateLastCheck", juce::String (juce::Time::currentTimeMillis() - 60 * 60 * 1000));
    writer.saveIfNeeded();
    panel.setSettingsForTests (std::make_unique<juce::PropertiesFile> (temp.getFile(), options));
    CHECK (! panel.checkIfDue());

    // The same DAW still open (the helper waiting for it): nothing shown, the key lit, the setting kept.
    const auto source = UpdatePanel::source();
    writer.setValue ("updateJustInstalled", source.currentVersion);
    writer.setValue ("updatePendingPid", currentProcessId());
    writer.saveIfNeeded();
    panel.setSettingsForTests (std::make_unique<juce::PropertiesFile> (temp.getFile(), options));
    panel.showJustInstalled();
    CHECK (panel.getState() == UpdatePanel::State::hidden);
    CHECK (panel.isLit());

    // The next load (another process): UPDATED TO once, the settings removed.
    writer.setValue ("updatePendingPid", currentProcessId() + 1);
    writer.saveIfNeeded();
    panel.setSettingsForTests (std::make_unique<juce::PropertiesFile> (temp.getFile(), options));
    bool broughtForward = false;
    panel.onWantsShowing = [&] { broughtForward = true; };
    panel.showJustInstalled();
    CHECK (panel.getState() == UpdatePanel::State::installed);
    CHECK (panel.getTitle() == "UPDATED TO " + source.currentVersion);
    CHECK (broughtForward);
    reread();
    CHECK (file.getValue ("updateJustInstalled").isEmpty());
    CHECK (file.getValue ("updatePendingPid").isEmpty());

    // A newer version that isn't the one running: the copy didn't happen; the log is named.
    writer.setValue ("updateJustInstalled", "9.9.9");
    writer.setValue ("updatePendingPid", currentProcessId() + 1);
    writer.saveIfNeeded();
    panel.setSettingsForTests (std::make_unique<juce::PropertiesFile> (temp.getFile(), options));
    panel.showJustInstalled();
    CHECK (panel.getState() == UpdatePanel::State::notInstalled);
    CHECK (panel.getSubtitle().contains ("UPDATE LOG.TXT"));
    CHECK (panel.getOpenFolderKey().isVisible());
}

TEST_CASE ("0.1.3: UPDATE hands the helper the new bundle, the loaded one and the DAW's process", "[updates]")
{
    const juce::TemporaryFile temp;
    const auto folder = temp.getFile();
    const auto unpacked = folder.getChildFile ("Updates").getChildFile ("0.1.5");
    const auto newBundle = makeBundle (unpacked, "new");
    const auto loaded = makeBundle (folder.getChildFile ("VST3"), "old");

    UpdatePanel panel;
    const juce::TemporaryFile settings (".settings");
    juce::PropertiesFile::Options options;
    panel.setSettingsForTests (std::make_unique<juce::PropertiesFile> (settings.getFile(), options));
    panel.updateSource.downloadFolder = folder.getChildFile ("Updates");
    panel.moduleFile = loaded.getChildFile ("Contents").getChildFile ("x86_64-linux").getChildFile ("Paragon PR7-N.so");
    std::optional<HelperPlan> started;
    juce::File startedIn, opened;
    panel.startHelper = [&] (const HelperPlan& plan, const juce::File& in, juce::String&) { started = plan; startedIn = in; return true; };
    panel.openFolder = [&] (const juce::File& f) { opened = f; };

    panel.installFrom (unpacked, "0.1.5");
    REQUIRE (started.has_value());
    REQUIRE (started->copies.size() == 1);
    CHECK (started->copies[0].from == newBundle);
    CHECK (started->copies[0].to == loaded);
    CHECK (started->waitForPid == currentProcessId());
    CHECK (started->waitSeconds >= 12 * 60 * 60);   // (a DAW may stay open all evening; PR7-S's default is 60 s)
    CHECK (started->thenStart == juce::File());     // (restarts nothing)
    CHECK (started->log == folder.getChildFile ("Updates").getChildFile ("update log.txt"));
    CHECK (startedIn == folder.getChildFile ("Updates"));
    CHECK (panel.getState() == UpdatePanel::State::waiting);
    CHECK (panel.getTitle().startsWith ("THE UPDATE INSTALLS WHEN YOU CLOSE "));
    CHECK (opened == juce::File());
    juce::PropertiesFile file (settings.getFile(), options);
    CHECK (file.getValue ("updateJustInstalled") == "0.1.5");
    CHECK (file.getIntValue ("updatePendingPid") == currentProcessId());

    // Not loaded from a bundle (this test program): copy by hand, the unpacked folder opened.
    started.reset();
    panel.moduleFile = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    panel.installFrom (unpacked, "0.1.5");
    CHECK (! started.has_value());
    CHECK (panel.getState() == UpdatePanel::State::manual);
    CHECK (opened == unpacked);

    // The helper didn't start: by hand too.
    opened = juce::File();
    panel.moduleFile = loaded.getChildFile ("Contents").getChildFile ("x86_64-linux").getChildFile ("Paragon PR7-N.so");
    panel.startHelper = [] (const HelperPlan&, const juce::File&, juce::String& error) { error = "Couldn't start it"; return false; };
    panel.installFrom (unpacked, "0.1.5");
    CHECK (panel.getState() == UpdatePanel::State::manual);
    CHECK (panel.getSubtitle().contains ("COULDN'T START IT"));
    CHECK (opened == unpacked);

    // A zip without the bundle: said so.
    panel.installFrom (folder.getChildFile ("empty"), "0.1.5");
    CHECK (panel.getState() == UpdatePanel::State::failed);

   #if ! JUCE_WINDOWS
    // A VST3 folder that can't be written (as C:\Program Files\Common Files\VST3 without admin rights): by hand.
    // (Root can write anywhere, so this part only runs as an ordinary user.)
    loaded.setReadOnly (true, true);
    if (! canWriteTo (loaded))
    {
        started.reset();
        opened = juce::File();
        panel.startHelper = [&] (const HelperPlan& plan, const juce::File&, juce::String&) { started = plan; return true; };
        panel.installFrom (unpacked, "0.1.5");
        CHECK (! started.has_value());
        CHECK (panel.getState() == UpdatePanel::State::manual);
        CHECK (panel.getSubtitle().contains ("ADMIN RIGHTS"));
        CHECK (opened == unpacked);
    }
    else
        WARN ("Running as root: the unwritable VST3 folder case can't be made here");
    loaded.setReadOnly (false, true);
   #endif
}

TEST_CASE ("0.1.3: GitHub really asked (needs the internet)", "[.updates-live]")
{
    auto source = UpdatePanel::source();
    source.currentVersion = "0.0.1";
    const auto answer = checkReleases (source);
    INFO (answer.error);
    REQUIRE (answer.reached);
    CHECK (answer.newer);
    REQUIRE (answer.asset.has_value());
    CHECK (answer.asset->size > 100000);
    std::printf ("Newest: %s, %d newer releases, this computer's zip: %s (%lld bytes)\n", answer.newest.toRawUTF8(),
                 (int) answer.since.size(), answer.asset->name.toRawUTF8(), (long long) answer.asset->size);
}

//==============================================================================
// GitHub's web pages when its API says no (Updates.cpp, the family's copy): the API answers 60 requests an hour
// per internet address, shared by every family app on the computer and PR7-U, which asks for all of them at once.
TEST_CASE ("Updates: the web pages stand in when GitHub's API says no", "[updates]")
{
    using namespace paragon::updates;
    const juce::String repo = "ARYEZ/Paragon-Example";

    // The latest release's page names its tag; a repository without one shows its releases list instead.
    REQUIRE (tagFromReleasePage ("<head><meta property=\"og:url\" content=\"/ARYEZ/Paragon-Example/releases/tag/v1.4.0\" />")
             == "v1.4.0");
    REQUIRE (tagFromReleasePage ("<meta property=\"og:url\" content=\"/ARYEZ/Paragon-Example/releases\" />").isEmpty());
    REQUIRE (tagFromReleasePage ("<html>nothing</html>").isEmpty());

    // The files list: every download link once (sizes aren't on the page).
    const auto files = assetsFromFilesList (
        "<a href=\"/ARYEZ/Paragon-Example/releases/download/v1.4.0/Example-v1.4.0-Windows-VST3.zip\" rel=\"nofollow\">"
        "<a href=\"/ARYEZ/Paragon-Example/releases/download/v1.4.0/Example-v1.4.0-Windows-VST3.zip\">"
        "<a href=\"/ARYEZ/Paragon-Example/archive/refs/tags/v1.4.0.zip\">"
        "<a href=\"/ARYEZ/Paragon-Example/releases/download/v1.4.0/Example-v1.4.0-Linux-VST3.zip\">");
    REQUIRE (files.size() == 2);
    CHECK (files[0].name == "Example-v1.4.0-Windows-VST3.zip");
    CHECK (files[0].url == "https://github.com/ARYEZ/Paragon-Example/releases/download/v1.4.0/Example-v1.4.0-Windows-VST3.zip");
    CHECK (files[0].size == 0);

    // The tag's CHANGELOG.md: each version's notes; nothing newer than the tag; the files on the tag's release.
    const juce::String changelog = "# Changelog\n\n## 1.5.0\n\n- Not out yet\n\n## 1.4.0\n\n- **New** sound\n- A fix\n\n"
                                   "## 1.3.2\n\n- Older\n\n## 1.2.0\n\n- Oldest\n";
    const auto releases = releasesFromChangelog (changelog, "v1.4.0", files, repo);
    REQUIRE (releases.size() == 3);
    CHECK (releases[0].version == "1.4.0");
    CHECK (releases[0].notes == "- **New** sound\n- A fix");
    CHECK (releases[0].page == "https://github.com/ARYEZ/Paragon-Example/releases/tag/v1.4.0");
    CHECK (releases[0].assets.size() == 2);
    CHECK (releases[1].version == "1.3.2");
    CHECK (releases[1].assets.empty());

    // The answer from them is the API's: every newer version's notes, the zip for this computer.
    UpdateSource source;
    source.repository = repo;
    source.product = "Paragon Example";
    source.currentVersion = "1.3.0";
    source.windowsAsset = "-Windows-VST3.zip";
    source.linuxAsset = "-Linux-VST3.zip";
    const auto answer = answerFrom (source, releases, Platform::windows);
    CHECK (answer.reached);
    CHECK (answer.newer);
    CHECK (answer.newest == "1.4.0");
    CHECK (answer.since.size() == 2);
    REQUIRE (answer.asset.has_value());
    CHECK (answer.asset->name == "Example-v1.4.0-Windows-VST3.zip");
    CHECK (answer.notesText().contains ("1.3.2"));

    // A CHANGELOG without the tag's section (or none at all): the release is still offered, without notes.
    const auto bare = releasesFromChangelog ({}, "v2.0.0", files, repo);
    REQUIRE (bare.size() == 1);
    CHECK (bare[0].version == "2.0.0");
    CHECK (bare[0].assets.size() == 2);

    CHECK (source.latestPageUrl() == "https://github.com/ARYEZ/Paragon-Example/releases/latest");
    CHECK (source.filesListUrl ("v1.4.0") == "https://github.com/ARYEZ/Paragon-Example/releases/expanded_assets/v1.4.0");
    CHECK (source.changelogUrl ("v1.4.0") == "https://raw.githubusercontent.com/ARYEZ/Paragon-Example/v1.4.0/CHANGELOG.md");
}
