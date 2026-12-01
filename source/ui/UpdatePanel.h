#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "engine/Updates.h"

#include <memory>

// CHECK FOR UPDATES (0.1.3, the owner's ask for every PR7 plug-in, as the studio PR7-S got in 0.296.0-0.299.1).
// engine/Updates.* are PR7-S's files copied unchanged (PR7-S commit e2c3800, its 0.299.1): asking GitHub, the
// notes, the download, unpacking, the helper script. This file is PR7-N's side: what it says about itself
// (`source`), where the .vst3 it was loaded from is (`bundleOf`), and the panel drawn over the SETTINGS page.
//
// A plug-in can't replace itself while the DAW has it loaded (Windows locks the file), so UPDATE downloads and
// unpacks the zip, then starts the helper: it waits for the DAW's process (ours: a plug-in lives in its host's)
// to end, copies the new Paragon PR7-N.vst3 over the loaded one, and restarts nothing. The next load of PR7-N
// says "UPDATED TO x.y.z" once. Where the VST3 folder can't be written (C:\Program Files\Common Files\VST3
// without admin rights) it says so and opens the unpacked folder to copy by hand.
//
// Settings (in the same settings file as the finish, opened fresh for every read and write so neither overwrites
// the other's keys): updateCheckAuto (the daily quiet check, on by default), updateLastCheck, updateJustInstalled
// (the version UPDATE handed to the helper), updatePendingPid (the process it waits for).
class UpdatePanel final : public juce::Component,
                          private juce::Timer
{
public:
    enum class State
    {
        hidden,
        checking,
        upToDate,
        failed,
        ready,          // a newer version: its notes and UPDATE / DOWNLOAD ONLY / LATER
        downloading,    // (and unpacking): the bar and CANCEL
        downloaded,     // DOWNLOAD ONLY done: the zip's folder
        waiting,        // the helper waits for the DAW to close
        manual,         // the VST3 folder can't be written (or the .vst3 wasn't found): copy by hand
        installed,      // after the next load: UPDATED TO x.y.z
        notInstalled    // after the next load: the version didn't change (the log says why)
    };

    UpdatePanel();
    ~UpdatePanel() override;

    // What PR7-N says about itself: its repository, name, version, its zips' names, Documents/Paragon/Paragon PR7-N/Updates.
    static paragon::updates::UpdateSource source();
    // The .vst3 bundle a module (the plug-in's binary) is in: the nearest folder above it whose name ends in .vst3
    // (on Windows the binary itself is also called "Paragon PR7-N.vst3", so the search starts at its folder). By
    // names only, nothing read from disk. None: a single-file VST3, or not in a bundle (a test run).
    static juce::File bundleOf (const juce::File& module);
    // The DAW's name for the messages ("CUBASE"); "YOUR DAW" when JUCE doesn't know it and there's no file name.
    static juce::String hostName();

    // Settings: the real settings file only inside a host (never in tests or snapshots); a file of the test's own.
    void useSettingsFile (bool use) { settingsFileInUse = use; }
    void setSettingsForTests (std::unique_ptr<juce::PropertiesFile>);
    bool getAutoCheck() const;
    void setAutoCheck (bool);

    // CHECK FOR UPDATES: asks GitHub on a thread of its own. A quiet check shows nothing: a newer version only lights the key.
    void check (bool quiet);
    // When the editor opens: a quiet check, at most once a day, if allowed (and a settings file is in use). True if started.
    bool checkIfDue();
    void showAnswer (const paragon::updates::Answer&, bool quiet);
    // When the editor opens: after an update, "UPDATED TO x.y.z" once (or why it didn't install).
    void showJustInstalled();

    bool isChecking() const noexcept { return checkJob != nullptr; }
    bool isLit() const noexcept { return lit; }
    std::function<void()> onLitChanged;     // the key (and the SETTINGS tab) to light or not
    std::function<void()> onWantsShowing;   // "UPDATED TO": the SETTINGS page brought forward

    // UPDATE's last step, after the unpacking (public for the tests): the new bundle in `unpacked` over the loaded one.
    void installFrom (const juce::File& unpacked, const juce::String& version);

    // For tests: what would start the helper / open a folder, and the module the plug-in is loaded from.
    std::function<bool (const paragon::updates::HelperPlan&, const juce::File& folder, juce::String& error)> startHelper;
    std::function<void (const juce::File&)> openFolder;
    juce::File moduleFile;
    paragon::updates::UpdateSource updateSource;   // source(), replaced by tests

    State getState() const noexcept { return state; }
    juce::String getTitle() const { return title; }
    juce::String getSubtitle() const { return subtitle; }
    juce::String getNotes() const { return notes.getText(); }
    juce::TextButton& getUpdateNowKey() noexcept { return updateNowKey; }
    juce::TextButton& getDownloadKey() noexcept { return downloadKey; }
    juce::TextButton& getLaterKey() noexcept { return laterKey; }
    juce::TextButton& getCancelKey() noexcept { return cancelKey; }
    juce::TextButton& getCheckAgainKey() noexcept { return checkAgainKey; }
    juce::TextButton& getOpenFolderKey() noexcept { return openFolderKey; }
    juce::TextButton& getCloseKey() noexcept { return closeKey; }

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override {}   // (over the page: nothing under it is clicked meanwhile)

private:
    void timerCallback() override { repaint(); }
    void show (State, const juce::String& newTitle, const juce::String& newSubtitle);
    void hide();
    void setLit (bool);
    void startDownload (bool install);
    juce::Rectangle<int> box() const;

    template <typename Function>
    void withSettings (Function&&) const;

    struct Download
    {
        juce::File zip, unpacked;
        juce::String error;
        bool cancelled = false;
    };

    State state = State::hidden;
    juce::String title, subtitle;
    bool lit = false;
    paragon::updates::Answer answer;
    juce::File folderToOpen;
    std::shared_ptr<std::atomic<double>> progress = std::make_shared<std::atomic<double>> (0.0);
    std::unique_ptr<paragon::updates::Job<paragon::updates::Answer>> checkJob;
    std::unique_ptr<paragon::updates::Job<Download>> downloadJob;
    bool settingsFileInUse = false;
    std::unique_ptr<juce::PropertiesFile> testSettings;

    juce::TextEditor notes;
    juce::TextButton updateNowKey { "UPDATE" }, downloadKey { "DOWNLOAD ONLY" }, laterKey { "LATER" }, cancelKey { "CANCEL" },
                     checkAgainKey { "CHECK AGAIN" }, openFolderKey { "OPEN FOLDER" }, closeKey { "CLOSE" };
};
