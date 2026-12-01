#include "UpdatePanel.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include "ui/DockPanels.h"
#include "ui/Finish.h"
#include "ui/ParagonLookAndFeel.h"
#include "ui/ProgressBox.h"

using namespace paragon::updates;

namespace
{
    constexpr auto autoKey = "updateCheckAuto", lastCheckKey = "updateLastCheck",
                   justInstalledKey = "updateJustInstalled", pendingPidKey = "updatePendingPid";
    constexpr juce::int64 dayMs = 24 * 60 * 60 * 1000;
    // How long the helper waits for the DAW to close before it gives up (its log says so): a day. (PR7-S's 60 s
    // default is for the studio, which quits at once; a DAW with PR7-N in it may stay open all evening.)
    constexpr int helperWaitSeconds = 24 * 60 * 60;

    void style (juce::TextButton& button, bool primary)
    {
        button.setColour (juce::TextButton::buttonColourId, primary ? ParagonColours::accentDim.withAlpha (0.6f) : juce::Colour (0xff151217));
        button.setColour (juce::TextButton::textColourOffId, primary ? ParagonColours::accent : ParagonColours::text);
    }
}

UpdatePanel::UpdatePanel()
    : moduleFile (juce::File::getSpecialLocation (juce::File::currentExecutableFile)),
      updateSource (source())
{
    startHelper = [] (const HelperPlan& plan, const juce::File& folder, juce::String& error)
    {
        return paragon::updates::startHelper (plan, folder, error);
    };
    openFolder = [] (const juce::File& folder) { folder.startAsProcess(); };

    notes.setMultiLine (true, true);
    notes.setReadOnly (true);
    notes.setCaretVisible (false);
    notes.setScrollbarsShown (true);
    notes.setFont (juce::FontOptions (13.5f));
    notes.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0b090c));
    notes.setColour (juce::TextEditor::textColourId, ParagonColours::text);
    notes.setColour (juce::TextEditor::outlineColourId, juce::Colour (0xff2a2228));
    notes.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colour (0xff2a2228));
    addChildComponent (notes);

    for (auto* key : { &updateNowKey, &downloadKey, &laterKey, &cancelKey, &checkAgainKey, &openFolderKey, &closeKey })
    {
        style (*key, key == &updateNowKey);
        key->setWantsKeyboardFocus (false);
        addChildComponent (*key);
    }
    updateNowKey.setTooltip ("Download and unpack it now; it's copied over this PR7-N when you close your DAW");
    downloadKey.setTooltip ("Only download the zip, to install it yourself");
    laterKey.setTooltip ("Not now (CHECK FOR UPDATES stays lit)");

    updateNowKey.onClick = [this] { startDownload (true); };
    downloadKey.onClick = [this] { startDownload (false); };
    laterKey.onClick = [this] { hide(); };
    closeKey.onClick = [this] { hide(); };
    checkAgainKey.onClick = [this] { check (false); };
    openFolderKey.onClick = [this] { if (folderToOpen != juce::File()) openFolder (folderToOpen); };
    cancelKey.onClick = [this]
    {
        checkJob.reset();      // (cancels and waits: a network read gives up when its stream is cancelled)
        downloadJob.reset();   // (a cancelled download is deleted by downloadAsset)
        hide();
    };
}

UpdatePanel::~UpdatePanel()
{
    stopTimer();
    checkJob.reset();
    downloadJob.reset();
}

//==============================================================================
UpdateSource UpdatePanel::source()
{
    UpdateSource s;
    s.repository = "ARYEZ/Paragon-PR7-N";
    s.product = "Paragon PR7-N";
    s.currentVersion = JucePlugin_VersionString;
    // As the release workflow names them: ParagonPR7-N-v0.1.3-Windows-VST3.zip, ...-Linux-VST3.zip (no macOS build).
    s.windowsAsset = "-Windows-VST3.zip";
    s.linuxAsset = "-Linux-VST3.zip";
    s.macAsset = {};
    s.downloadFolder = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                           .getChildFile ("Paragon").getChildFile ("Paragon PR7-N").getChildFile ("Updates");
    return s;
}

juce::File UpdatePanel::bundleOf (const juce::File& module)
{
    for (auto folder = module.getParentDirectory(); folder != folder.getParentDirectory(); folder = folder.getParentDirectory())
        if (folder.getFileName().endsWithIgnoreCase (".vst3"))
            return folder;
    return {};
}

juce::String UpdatePanel::hostName()
{
    const juce::PluginHostType host;
    if (host.type != juce::PluginHostType::UnknownHost)
        return juce::String (host.getHostDescription()).toUpperCase();
    const auto name = juce::File::getSpecialLocation (juce::File::hostApplicationPath).getFileNameWithoutExtension();
    return name.isNotEmpty() ? name.toUpperCase() : juce::String ("YOUR DAW");
}

//==============================================================================
template <typename Function>
void UpdatePanel::withSettings (Function&& use) const
{
    if (testSettings != nullptr)
    {
        use (*testSettings);
        testSettings->saveIfNeeded();
    }
    else if (settingsFileInUse)
    {
        juce::PropertiesFile file (Finish::settingsOptions());
        use (file);
        file.saveIfNeeded();
    }
}

void UpdatePanel::setSettingsForTests (std::unique_ptr<juce::PropertiesFile> file) { testSettings = std::move (file); }

bool UpdatePanel::getAutoCheck() const
{
    bool on = true;
    withSettings ([&on] (juce::PropertiesFile& f) { on = f.getBoolValue (autoKey, true); });
    return on;
}

void UpdatePanel::setAutoCheck (bool on)
{
    withSettings ([on] (juce::PropertiesFile& f) { f.setValue (autoKey, on); });
}

//==============================================================================
void UpdatePanel::check (bool quiet)
{
    if (checkJob != nullptr || downloadJob != nullptr)
        return;
    if (! quiet)
        show (State::checking, "CHECKING FOR UPDATES", "ASKING GITHUB FOR PARAGON PR7-N'S RELEASES");
    auto s = updateSource;
    checkJob = std::make_unique<Job<Answer>> ([s] (const std::atomic<bool>& cancelled) { return checkReleases (s, &cancelled); },
                                              [this, quiet] (Answer a)
                                              {
                                                  // (destroyed after this returns: a Job can't be destroyed on its own thread, and this is the message thread)
                                                  juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<UpdatePanel> (this)]
                                                                                   { if (safe != nullptr && safe->checkJob != nullptr && safe->checkJob->isFinished()) safe->checkJob.reset(); });
                                                  showAnswer (a, quiet);
                                              });
}

bool UpdatePanel::checkIfDue()
{
    if (testSettings == nullptr && ! settingsFileInUse)
        return false;
    if (! getAutoCheck())
        return false;
    const auto now = juce::Time::currentTimeMillis();
    bool due = false;
    withSettings ([&] (juce::PropertiesFile& f)
    {
        const auto last = (juce::int64) f.getValue (lastCheckKey, "0").getLargeIntValue();
        due = now - last >= dayMs || now < last;
        if (due)
            f.setValue (lastCheckKey, juce::String (now));   // (at once: another PR7-N opening meanwhile doesn't ask too)
    });
    if (due)
        check (true);
    return due;
}

void UpdatePanel::showAnswer (const Answer& a, bool quiet)
{
    answer = a;
    setLit (a.reached && a.newer);
    if (quiet)
        return;   // (the key lit, or not: nothing shown)
    if (! a.reached)
        show (State::failed, "COULDN'T CHECK", (a.error.isNotEmpty() ? a.error : juce::String ("Couldn't reach GitHub")).toUpperCase());
    else if (! a.newer)
        show (State::upToDate, "UP TO DATE: " + updateSource.currentVersion, "PARAGON PR7-N " + updateSource.currentVersion + " IS THE NEWEST RELEASE");
    else
        show (State::ready, a.newest + " IS READY",
              a.asset.has_value() ? "YOU HAVE " + updateSource.currentVersion + ". WHAT'S NEW:"
                                  : (a.noAsset.isNotEmpty() ? a.noAsset : juce::String ("No zip for this computer in that release")).toUpperCase());
}

void UpdatePanel::showJustInstalled()
{
    juce::String version;
    int pid = 0;
    withSettings ([&] (juce::PropertiesFile& f)
    {
        version = f.getValue (justInstalledKey);
        pid = f.getIntValue (pendingPidKey, 0);
    });
    if (version.isEmpty())
        return;
    if (pid == currentProcessId())
    {
        // The same DAW, still open: the helper is still waiting for it to close.
        setLit (true);
        return;
    }
    withSettings ([] (juce::PropertiesFile& f)
    {
        f.removeValue (justInstalledKey);
        f.removeValue (pendingPidKey);
    });
    const auto current = updateSource.currentVersion;
    if (compareVersions (current, version) == 0)
        show (State::installed, "UPDATED TO " + current, "PARAGON PR7-N " + current + " IS THE ONE LOADED NOW");
    else if (compareVersions (current, version) < 0)
    {
        folderToOpen = updateSource.downloadFolder;
        show (State::notInstalled, version + " DIDN'T INSTALL",
              "THIS IS STILL " + current + ". WHAT HAPPENED IS IN UPDATE LOG.TXT, IN THE FOLDER OPEN FOLDER SHOWS");
    }
    else
        return;   // (newer than that already: installed some other way)
    if (onWantsShowing)
        onWantsShowing();
}

//==============================================================================
void UpdatePanel::startDownload (bool install)
{
    if (! answer.asset.has_value() || downloadJob != nullptr)
        return;
    progress->store (0.0);
    show (State::downloading, "DOWNLOADING " + answer.newest, answer.asset->name.toUpperCase());
    startTimerHz (15);
    auto s = updateSource;
    auto asset = *answer.asset;
    auto shared = progress;
    const auto version = answer.newest;
    downloadJob = std::make_unique<Job<Download>> (
        [s, asset, shared, install, version] (const std::atomic<bool>& cancelled)
        {
            Download d;
            d.zip = downloadAsset (asset, s.downloadFolder, s, d.error, &cancelled, [shared] (double p) { shared->store (p); });
            d.cancelled = cancelled;
            if (install && d.error.isEmpty() && d.zip.existsAsFile() && ! cancelled)
            {
                shared->store (-2.0);   // (unpacking)
                d.unpacked = s.downloadFolder.getChildFile (version);
                if (! extractZip (d.zip, d.unpacked, d.error))
                    d.unpacked = juce::File();
            }
            return d;
        },
        [this, install, version] (Download d)
        {
            stopTimer();
            juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<UpdatePanel> (this)]
                                             { if (safe != nullptr && safe->downloadJob != nullptr && safe->downloadJob->isFinished()) safe->downloadJob.reset(); });
            if (d.cancelled)
                return;
            if (d.error.isNotEmpty() || ! d.zip.existsAsFile())
            {
                show (State::failed, "THE DOWNLOAD FAILED", (d.error.isNotEmpty() ? d.error : juce::String ("No file came")).toUpperCase());
                return;
            }
            if (! install)
            {
                folderToOpen = d.zip.getParentDirectory();
                show (State::downloaded, "DOWNLOADED " + version, d.zip.getFullPathName());
                return;
            }
            installFrom (d.unpacked, version);
        });
}

void UpdatePanel::installFrom (const juce::File& unpacked, const juce::String& version)
{
    const auto bundleName = updateSource.product + ".vst3";
    auto newBundle = unpacked.getChildFile (bundleName);
    if (! newBundle.isDirectory())   // (deeper in the zip: the first folder of that name, not the binary inside it, also so called on Windows)
        for (const auto& entry : juce::RangedDirectoryIterator (unpacked, true, bundleName, juce::File::findDirectories))
        {
            newBundle = entry.getFile();
            break;
        }
    folderToOpen = unpacked;
    if (! newBundle.isDirectory())
    {
        show (State::failed, "THE ZIP HAS NO " + bundleName.toUpperCase(), unpacked.getFullPathName());
        return;
    }

    const auto loaded = bundleOf (moduleFile);
    const auto host = hostName();
    if (loaded == juce::File() || ! loaded.isDirectory())
    {
        show (State::manual, version + " IS UNPACKED: COPY IT BY HAND",
              "PR7-N COULDN'T TELL WHERE IT'S INSTALLED. CLOSE " + host + ", THEN COPY " + bundleName.toUpperCase()
                  + " FROM THE FOLDER JUST OPENED INTO YOUR VST3 FOLDER, OVER THE OLD ONE.");
        openFolder (unpacked);
        return;
    }
    if (! canWriteTo (loaded))
    {
        show (State::manual, version + " IS UNPACKED: COPY IT BY HAND",
              "PR7-N CAN'T WRITE TO " + loaded.getParentDirectory().getFullPathName().toUpperCase()
                  + " (IT NEEDS ADMIN RIGHTS). CLOSE " + host + ", THEN COPY " + bundleName.toUpperCase()
                  + " FROM THE FOLDER JUST OPENED OVER THE ONE THERE.");
        openFolder (unpacked);
        return;
    }

    HelperPlan plan;
    plan.copies.push_back ({ newBundle, loaded });
    plan.waitForPid = currentProcessId();   // (the DAW's: a plug-in runs inside its host)
    plan.waitSeconds = helperWaitSeconds;
    plan.log = updateSource.downloadFolder.getChildFile ("update log.txt");
    juce::String error;
    if (! startHelper (plan, updateSource.downloadFolder, error))
    {
        show (State::manual, version + " IS UNPACKED: COPY IT BY HAND",
              (error.isNotEmpty() ? error : juce::String ("The helper didn't start")).toUpperCase() + ". CLOSE " + host + ", THEN COPY "
                  + bundleName.toUpperCase() + " FROM THE FOLDER JUST OPENED OVER " + loaded.getFullPathName().toUpperCase() + ".");
        openFolder (unpacked);
        return;
    }
    withSettings ([&] (juce::PropertiesFile& f)
    {
        f.setValue (justInstalledKey, version);
        f.setValue (pendingPidKey, currentProcessId());
    });
    folderToOpen = updateSource.downloadFolder;
    show (State::waiting, "THE UPDATE INSTALLS WHEN YOU CLOSE " + host,
          version + " IS READY BESIDE THIS ONE. A SMALL BLACK WINDOW WAITS FOR " + host + " TO CLOSE, THEN COPIES IT OVER "
              + loaded.getFullPathName().toUpperCase() + ": LEAVE IT OPEN. NOTHING IS RESTARTED.");
}

//==============================================================================
void UpdatePanel::setLit (bool on)
{
    if (lit == on)
        return;
    lit = on;
    if (onLitChanged)
        onLitChanged();
}

void UpdatePanel::show (State newState, const juce::String& newTitle, const juce::String& newSubtitle)
{
    state = newState;
    title = newTitle;
    subtitle = newSubtitle;
    const auto showsNotes = state == State::ready && answer.asset.has_value();
    notes.setText (showsNotes ? answer.notesText (updateSource.notesEndAt) : juce::String(), false);
    notes.setVisible (showsNotes);
    updateNowKey.setVisible (showsNotes);
    downloadKey.setVisible (showsNotes);
    laterKey.setVisible (state == State::ready);
    cancelKey.setVisible (state == State::checking || state == State::downloading);
    checkAgainKey.setVisible (state == State::upToDate || state == State::failed);
    openFolderKey.setVisible ((state == State::downloaded || state == State::waiting || state == State::manual
                               || state == State::notInstalled || state == State::failed) && folderToOpen != juce::File());
    closeKey.setVisible (state != State::ready && state != State::checking && state != State::downloading);
    setVisible (true);
    toFront (false);
    resized();
    repaint();
}

void UpdatePanel::hide()
{
    stopTimer();
    state = State::hidden;
    setVisible (false);
}

juce::Rectangle<int> UpdatePanel::box() const
{
    const auto w = juce::jmin (getWidth() - 40, 760);
    const auto h = juce::jmin (getHeight() - 40, state == State::ready ? 520 : 230);
    return getLocalBounds().withSizeKeepingCentre (juce::jmax (100, w), juce::jmax (100, h));
}

void UpdatePanel::resized()
{
    auto inner = box().reduced (28, 22);
    auto keys = inner.removeFromBottom (30);
    for (auto* key : { &closeKey, &laterKey, &downloadKey, &updateNowKey, &cancelKey, &checkAgainKey, &openFolderKey })
        if (key->isVisible())
        {
            key->setBounds (keys.removeFromRight (key == &downloadKey ? 150 : 120));
            keys.removeFromRight (10);
        }
    inner.removeFromBottom (14);
    inner.removeFromTop (34 + 46);   // the title and the subtitle
    notes.setBounds (inner);
}

void UpdatePanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.55f));   // (the page behind, dimmed)
    const auto area = box();
    DockStyle::drawPanel (g, area.toFloat());
    auto inner = area.reduced (28, 22);
    g.setColour (ParagonColours::accent);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawFittedText (title, inner.removeFromTop (34), juce::Justification::centredLeft, 1, 0.8f);
    g.setColour (ParagonColours::textDim);
    g.setFont (juce::FontOptions (13.0f));
    g.drawFittedText (subtitle, inner.removeFromTop (46), juce::Justification::topLeft, 3, 0.9f);
    if (state == State::downloading)
    {
        const auto p = progress->load();
        auto bar = inner.removeFromTop (60).withTrimmedTop (16).removeFromTop (18).toFloat();
        if (p >= 0.0)
        {
            ProgressBox::paintBar (g, bar, p);
            g.setColour (ParagonColours::text);
            g.drawText (juce::String (juce::roundToInt (p * 100.0)) + "%", inner.removeFromTop (22), juce::Justification::centredLeft, false);
        }
        else
        {
            ProgressBox::paintBar (g, bar, 1.0);
            g.setColour (ParagonColours::text);
            g.drawText (p < -1.5 ? "UNPACKING" : "DOWNLOADING (SIZE NOT KNOWN)", inner.removeFromTop (22), juce::Justification::centredLeft, false);
        }
    }
}
