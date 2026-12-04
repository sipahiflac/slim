#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstddef>
#include <cstring>
#include <optional>

#if JUCE_WINDOWS
 #include <windows.h>
#elif JUCE_MAC
 #include <dlfcn.h>
#endif

// ============================================================================
// Helpers
// ============================================================================
static juce::File getPluginModuleDirectory()
{
   #if JUCE_WINDOWS
    HMODULE module = nullptr;
    auto address = reinterpret_cast<LPCWSTR> (&getPluginModuleDirectory);
    if (GetModuleHandleExW (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS
                              | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            address, &module) != 0)
    {
        wchar_t modulePath[MAX_PATH] = {};
        auto length = GetModuleFileNameW (module, modulePath, MAX_PATH);
        if (length > 0)
            return juce::File (juce::String (modulePath)).getParentDirectory();
    }
   #elif JUCE_MAC
    Dl_info info;
    if (dladdr ((const void*) &getPluginModuleDirectory, &info) != 0 && info.dli_fname != nullptr)
    {
        juce::File dylibFile (juce::String::fromUTF8 (info.dli_fname));
        return dylibFile.getParentDirectory();
    }
   #endif

    return {};
}

static juce::File findUiDirectory()
{
    juce::File moduleDir = getPluginModuleDirectory();

    // 1. Direct bundle/module subdirectories
    if (moduleDir.isDirectory())
    {
        juce::File cand1 = moduleDir.getChildFile ("ui");
        if (cand1.getChildFile ("index.html").existsAsFile()) return cand1;

        juce::File cand2 = moduleDir.getParentDirectory().getChildFile ("Resources").getChildFile ("ui");
        if (cand2.getChildFile ("index.html").existsAsFile()) return cand2;

        juce::File cand3 = moduleDir.getParentDirectory().getChildFile ("ui");
        if (cand3.getChildFile ("index.html").existsAsFile()) return cand3;
    }

    // 2. Executable / Application bundle locations
    juce::File appFile = juce::File::getSpecialLocation (juce::File::currentApplicationFile);
    if (appFile.exists())
    {
        juce::File cand = appFile.getChildFile ("Contents").getChildFile ("Resources").getChildFile ("ui");
        if (cand.getChildFile ("index.html").existsAsFile()) return cand;
    }

    juce::File exeDir = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
    if (exeDir.isDirectory())
    {
        juce::File cand1 = exeDir.getChildFile ("ui");
        if (cand1.getChildFile ("index.html").existsAsFile()) return cand1;

        juce::File cand2 = exeDir.getParentDirectory().getChildFile ("Resources").getChildFile ("ui");
        if (cand2.getChildFile ("index.html").existsAsFile()) return cand2;

        juce::File cand3 = exeDir.getParentDirectory().getChildFile ("ui");
        if (cand3.getChildFile ("index.html").existsAsFile()) return cand3;
    }

    // 3. User & System Application Support Directories
    juce::File userAppDir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Scrap Brain Audio").getChildFile ("WHORL").getChildFile ("ui");
    if (userAppDir.getChildFile ("index.html").existsAsFile()) return userAppDir;

    juce::File sysAppDir = juce::File::getSpecialLocation (juce::File::commonApplicationDataDirectory)
        .getChildFile ("Scrap Brain Audio").getChildFile ("WHORL").getChildFile ("ui");
    if (sysAppDir.getChildFile ("index.html").existsAsFile()) return sysAppDir;

    // 4. Current working directory fallback
    juce::File cwdDir = juce::File::getCurrentWorkingDirectory().getChildFile ("ui");
    if (cwdDir.getChildFile ("index.html").existsAsFile()) return cwdDir;

    return moduleDir.getChildFile ("ui");
}

static std::optional<juce::WebBrowserComponent::Resource> getResourceForUrl (const juce::String& urlPath)
{
    static const juce::File uiDir = findUiDirectory();
    juce::String relativePath = urlPath.upToFirstOccurrenceOf ("?", false, false);

    if (relativePath == "/" || relativePath.isEmpty())
        relativePath = "index.html";

    if (relativePath.startsWith ("/"))
        relativePath = relativePath.substring (1);

    if (relativePath.contains (".."))
        return std::nullopt;

    juce::File targetFile = uiDir.getChildFile (relativePath);
    if (! targetFile.existsAsFile() && (relativePath == "logo.webp" || relativePath == "License.webp"))
        targetFile = uiDir.getParentDirectory().getChildFile ("Source/asset/" + relativePath);
    if (! targetFile.existsAsFile())
        return std::nullopt;

    juce::MemoryBlock block;
    targetFile.loadFileAsData (block);

    std::vector<std::byte> byteVector (block.getSize());
    if (block.getSize() > 0)
        std::memcpy (byteVector.data(), block.getData(), block.getSize());

    juce::String mime = "text/plain";
    if (relativePath.endsWithIgnoreCase (".html")) mime = "text/html";
    else if (relativePath.endsWithIgnoreCase (".css")) mime = "text/css";
    else if (relativePath.endsWithIgnoreCase (".js"))  mime = "text/javascript";
    else if (relativePath.endsWithIgnoreCase (".svg")) mime = "image/svg+xml";
    else if (relativePath.endsWithIgnoreCase (".webp")) mime = "image/webp";
    else if (relativePath.endsWithIgnoreCase (".png")) mime = "image/png";
    else if (relativePath.endsWithIgnoreCase (".ttf")) mime = "font/ttf";
    else if (relativePath.endsWithIgnoreCase (".woff2")) mime = "font/woff2";

    return juce::WebBrowserComponent::Resource { std::move (byteVector), mime };
}

static juce::File getPatternPresetFile()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
        .getChildFile ("Scrap Brain Audio")
        .getChildFile ("WHORL Patterns.json");
}

static juce::File getBloomPatternPresetFile()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
        .getChildFile ("Scrap Brain Audio")
        .getChildFile ("BLOOM Patterns.json");
}

static juce::File getMicroSamplerPatternPresetFile()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
        .getChildFile ("Scrap Brain Audio")
        .getChildFile ("MicroSampler Patterns.json");
}

// ============================================================================
// Build WebBrowserComponent::Options with Multi-Node EventListeners
// ============================================================================
juce::WebBrowserComponent::Options SamplerAudioProcessorEditor::buildWebOptions (SamplerAudioProcessorEditor* editor)
{
    return juce::WebBrowserComponent::Options{}
   #if JUCE_WINDOWS
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2{}
            .withDLLLocation (getPluginModuleDirectory().getChildFile ("WebView2Loader.dll"))
            .withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory)
                .getChildFile ("ScrapBrainAudio-WebView2")))
   #else
        .withBackend (juce::WebBrowserComponent::Options::Backend::defaultBackend)
   #endif
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withNativeIntegrationEnabled (true)
        .withResourceProvider ([] (const juce::String& path) {
            return getResourceForUrl (path);
        })

        .withEventListener ("browseSample", [editor] (const juce::var& v)
        {
            juce::String nodeId = v.hasProperty ("nodeId") ? v["nodeId"].toString() : "";
            editor->openFileChooser (nodeId);
        })

        .withEventListener ("sampleDropped", [editor] (const juce::var& v)
        {
            juce::String path = v.hasProperty ("path") ? v["path"].toString() : "";
            juce::String nodeId = v.hasProperty ("nodeId") ? v["nodeId"].toString() : "";
            if (nodeId.isEmpty())
                nodeId = "node_" + juce::String (juce::Time::currentTimeMillis());

            if (path.isNotEmpty())
            {
                juce::File f (path);
                const auto ext = f.getFileExtension().toLowerCase();
                if (f.existsAsFile() && (ext == ".wav" || ext == ".mp3" || ext == ".flac" || ext == ".aiff" || ext == ".aif" || ext == ".ogg"))
                {
                    if (editor->audioProcessor.loadAudioFileForNode (nodeId, f))
                        editor->sendNodeInfoToFrontend (nodeId);
                }
            }
        })

        .withEventListener ("selectNode", [editor] (const juce::var& v)
        {
            juce::String nodeId = v.hasProperty ("nodeId") ? v["nodeId"].toString() : "";
            editor->audioProcessor.selectActiveNode (nodeId);
        })

        .withEventListener ("noteOn", [editor] (const juce::var& v)
        {
            juce::String nodeId = v.hasProperty ("nodeId") ? v["nodeId"].toString() : "";
            int note = v.hasProperty ("note") ? (int) v["note"] : 60;
            float vel = v.hasProperty ("vel") ? v["vel"].toString().getFloatValue() : 0.8f;
            editor->audioProcessor.triggerNoteOn (nodeId, note, vel);
        })

        .withEventListener ("noteOff", [editor] (const juce::var& v)
        {
            juce::String nodeId = v.hasProperty ("nodeId") ? v["nodeId"].toString() : "";
            int note = v.hasProperty ("note") ? (int) v["note"] : 60;
            editor->audioProcessor.triggerNoteOff (nodeId, note);
        })

        .withEventListener ("previewSlice", [editor] (const juce::var& v)
        {
            const auto nodeId = v.hasProperty ("nodeId") ? v["nodeId"].toString() : juce::String();
            const float start = v.hasProperty ("start") ? v["start"].toString().getFloatValue() : 0.0f;
            const float end = v.hasProperty ("end") ? v["end"].toString().getFloatValue() : 1.0f;
            SamplerAudioProcessor::PreviewEffects effects;
            effects.distortAmount = v.hasProperty ("distortAmount") ? v["distortAmount"].toString().getFloatValue() : 0.0f;
            effects.distortType = v.hasProperty ("distortType") ? (int) v["distortType"] : 0;
            effects.distortTone = v.hasProperty ("distortTone") ? v["distortTone"].toString().getFloatValue() : 0.5f;
            effects.distortTypeV2 = v.hasProperty ("distortTypeV2") ? (int) v["distortTypeV2"] : 0;
            effects.delayAmount = v.hasProperty ("delayAmount") ? v["delayAmount"].toString().getFloatValue() : 0.0f;
            effects.delayFeedback = v.hasProperty ("delayFeedback") ? v["delayFeedback"].toString().getFloatValue() : 0.28f;
            effects.delayFilter = v.hasProperty ("delayFilter") ? v["delayFilter"].toString().getFloatValue() : 0.5f;
            effects.delayPingPong = v.hasProperty ("delayPingPong") && static_cast<bool> (v["delayPingPong"]);
            effects.delayTimeMs = v.hasProperty ("delayTimeMs") ? v["delayTimeMs"].toString().getFloatValue() : 250.0f;
            effects.panOffset = v.hasProperty ("panOffset") ? v["panOffset"].toString().getFloatValue() : 0.0f;
            effects.reverseOn = v.hasProperty ("reverseOn") && static_cast<bool> (v["reverseOn"]);
            effects.reverseLength = v.hasProperty ("reverseLength") ? (int) v["reverseLength"] : 0;
            effects.tapeStopOn = v.hasProperty ("tapeStopOn") && static_cast<bool> (v["tapeStopOn"]);
            effects.tapeStopSpeed = v.hasProperty ("tapeStopSpeed") ? v["tapeStopSpeed"].toString().getFloatValue() : 0.45f;
            effects.filterAmount = v.hasProperty ("filterAmount") ? v["filterAmount"].toString().getFloatValue() : 0.0f;
            effects.filterResonance = v.hasProperty ("filterResonance") ? v["filterResonance"].toString().getFloatValue() : 0.15f;
            effects.filterType = v.hasProperty ("filterType") ? (int) v["filterType"] : 0;
            effects.filterSlope = v.hasProperty ("filterSlope") ? (int) v["filterSlope"] : 0;
            editor->audioProcessor.previewSlice (nodeId, start, end, effects);
        })

        .withEventListener ("stopSlicePreview", [editor] (const juce::var&)
        {
            editor->audioProcessor.stopSlicePreview();
        })

        .withEventListener ("stopDrySlicePreview", [editor] (const juce::var&)
        {
            editor->audioProcessor.stopDrySlicePreview();
        })

        .withEventListener ("setSequencerState", [editor] (const juce::var& v)
        {
            const auto json = v.hasProperty ("json") ? v["json"].toString() : juce::String();
            if (json.isNotEmpty())
                editor->audioProcessor.setSequencerState (json);
        })

        .withEventListener ("setSequencerPlaying", [editor] (const juce::var& v)
        {
            const bool playing = v.hasProperty ("playing") && static_cast<bool> (v["playing"]);
            const double bpm = v.hasProperty ("bpm") ? v["bpm"].toString().getDoubleValue() : 120.0;
            editor->audioProcessor.setSequencerPlaying (playing, bpm);
        })

        .withEventListener ("setFxParameter", [editor] (const juce::var& v)
        {
            const auto id = v.hasProperty ("id") ? v["id"].toString() : juce::String();
            const float value = v.hasProperty ("value") ? v["value"].toString().getFloatValue() : 0.0f;
            if (id.isNotEmpty())
                editor->audioProcessor.setAutomatableFxParameter (id, value);
        })

        .withEventListener ("setFxOrder", [editor] (const juce::var& v)
        {
            const auto rack = v.hasProperty ("rack") ? v["rack"].toString() : juce::String();
            if (rack.isNotEmpty() && v.hasProperty ("order"))
            {
                if (auto* arr = v["order"].getArray())
                    editor->audioProcessor.setRackFxOrder (rack, *arr);
            }
        })

        .withEventListener ("clearOutputClip", [editor] (const juce::var&)
        {
            editor->audioProcessor.clearOutputClip();
        })

        .withEventListener ("setWindowScale", [editor] (const juce::var& v)
        {
            const float scale = v.hasProperty ("scale") ? v["scale"].toString().getFloatValue() : 1.0f;
            editor->setWindowScale (scale);
        })

        .withEventListener ("savePatterns", [editor] (const juce::var& v)
        {
            const auto json = v.hasProperty ("json") ? v["json"].toString() : juce::String();
            if (json.isNotEmpty())
                editor->savePatternPresets (json);
        })

        .withEventListener ("setParam", [editor] (const juce::var& v)
        {
            juce::String nodeId = v.hasProperty ("nodeId") ? v["nodeId"].toString() : "";
            juce::String paramID = v.hasProperty ("id") ? v["id"].toString() : "";
            float val = v.hasProperty ("val") ? v["val"].toString().getFloatValue() : 0.0f;
            editor->audioProcessor.setNodeParameter (nodeId, paramID, val);
        })

        .withEventListener ("setVisualState", [editor] (const juce::var& v)
        {
            juce::String nodeId = v.hasProperty ("nodeId") ? v["nodeId"].toString() : "";
            const float x = v.hasProperty ("x") ? v["x"].toString().getFloatValue() : 0.0f;
            const float y = v.hasProperty ("y") ? v["y"].toString().getFloatValue() : 0.0f;
            const double seed = v.hasProperty ("seed") ? v["seed"].toString().getDoubleValue() : 0.0;
            const int type = v.hasProperty ("organismType") ? (int) v["organismType"] : 0;
            const int palette = v.hasProperty ("paletteIndex") ? (int) v["paletteIndex"] : 0;
            const float shapeRotation = v.hasProperty ("shapeRotation") ? v["shapeRotation"].toString().getFloatValue() : 0.0f;
            const auto shapeMemory = v.hasProperty ("shapeMemory") ? v["shapeMemory"].toString() : juce::String();
            const auto slicesJson = v.hasProperty ("slicesJson") ? v["slicesJson"].toString() : juce::String();
            editor->audioProcessor.setNodeVisualState (nodeId, x, y, seed, type, palette, shapeRotation, shapeMemory, slicesJson);
        })

        .withEventListener ("duplicateNode", [editor] (const juce::var& v)
        {
            juce::String parentNodeId = v.hasProperty ("parentNodeId") ? v["parentNodeId"].toString() : "";
            juce::String newNodeId = v.hasProperty ("newNodeId") ? v["newNodeId"].toString() : "";
            float mutationRate = v.hasProperty ("mutationRate") ? (float) v["mutationRate"] : 0.40f;
            int mutationType = v.hasProperty ("mutationType") ? (int) v["mutationType"] : 0;
            if (parentNodeId.isNotEmpty() && newNodeId.isNotEmpty())
            {
                if (editor->audioProcessor.duplicateNode (parentNodeId, newNodeId, mutationRate, mutationType))
                {
                    editor->sendNodeInfoToFrontend (newNodeId);
                }
            }
        })

        .withEventListener ("createChopNode", [editor] (const juce::var& v)
        {
            juce::String parentNodeId = v.hasProperty ("parentNodeId") ? v["parentNodeId"].toString() : "";
            juce::String newNodeId = v.hasProperty ("newNodeId") ? v["newNodeId"].toString() : "";
            float startRatio = v.hasProperty ("start") ? v["start"].toString().getFloatValue() : 0.0f;
            float endRatio = v.hasProperty ("end") ? v["end"].toString().getFloatValue() : 1.0f;
            if (parentNodeId.isNotEmpty() && newNodeId.isNotEmpty())
            {
                if (editor->audioProcessor.createChopNode (parentNodeId, newNodeId, startRatio, endRatio))
                {
                    editor->sendNodeInfoToFrontend (newNodeId);
                }
            }
        })

        .withEventListener ("removeNode", [editor] (const juce::var& v)
        {
            juce::String nodeId = v.hasProperty ("nodeId") ? v["nodeId"].toString() : "";
            editor->audioProcessor.removeNode (nodeId);
        })

        .withEventListener ("frontendReady", [editor] (const juce::var& v)
        {
            if (v.hasProperty ("windowScale"))
                editor->setWindowScale (v["windowScale"].toString().getFloatValue());
            editor->sendTransportContextToFrontend (true);
            editor->sendRestoredSceneToFrontend();
            editor->sendPatternPresetsToFrontend();
            editor->sendLicenseStatusToFrontend();
            const auto projectJson = editor->audioProcessor.getSequencerState();
            if (projectJson.isNotEmpty())
                editor->webBrowser.evaluateJavascript ("if (window.updateProjectState) { window.updateProjectState(" + projectJson + "); }");
            const auto fxJson = juce::JSON::toString (editor->audioProcessor.getAutomatableFxState());
            editor->lastSentFxJson = fxJson;
            editor->lastSentPeak = -1.0f;
            editor->lastVoicesNonEmpty = true;
            editor->webBrowser.evaluateJavascript ("if (window.updateAutomatableFx) { window.updateAutomatableFx(" + fxJson + "); }");
        })

        .withEventListener ("activateLicense", [editor] (const juce::var& v)
        {
            juce::String key = v.hasProperty ("key") ? v["key"].toString() : "";
            bool ok = editor->audioProcessor.setAndVerifyLicenseKey (key);
            editor->sendLicenseStatusToFrontend();

            juce::DynamicObject::Ptr res = new juce::DynamicObject();
            res->setProperty ("success", ok);
            res->setProperty ("licensed", ok);
            res->setProperty ("message", ok ? "License Activated Successfully" : "Invalid License Key");
            const auto resJson = juce::JSON::toString (juce::var (res.get()));
            editor->webBrowser.evaluateJavascript ("if (window.onLicenseActivationResult) { window.onLicenseActivationResult(" + resJson + "); }");
        })

        .withEventListener ("deactivateLicense", [editor] (const juce::var&)
        {
            editor->audioProcessor.deactivateLicense();
            editor->sendLicenseStatusToFrontend();
        })

        .withEventListener ("getLicenseStatus", [editor] (const juce::var&)
        {
            editor->sendLicenseStatusToFrontend();
        })

        .withEventListener ("loadSampleFile", [editor] (const juce::var& v)
        {
            juce::String nodeId = v.hasProperty ("nodeId") ? v["nodeId"].toString() : "";
            juce::String path = v.hasProperty ("path") ? v["path"].toString() : "";
            if (path.isNotEmpty())
            {
                if (editor->audioProcessor.loadAudioFileForNode (nodeId, juce::File (path)))
                    editor->sendNodeInfoToFrontend (nodeId);
            }
        })

        .withEventListener ("sampleData", [editor] (const juce::var& v)
        {
            juce::String nodeId = v.hasProperty ("nodeId") ? v["nodeId"].toString() : "";
            juce::String name = v.hasProperty ("name") ? v["name"].toString() : "sample.wav";
            juce::String b64 = v.hasProperty ("data") ? v["data"].toString() : "";

            if (b64.isNotEmpty())
            {
                juce::MemoryOutputStream mos;
                if (juce::Base64::convertFromBase64 (mos, b64))
                {
                    auto mb = mos.getMemoryBlock();
                    if (editor->audioProcessor.loadAudioFromMemoryForNode (nodeId, mb.getData(), mb.getSize(), name))
                    {
                        editor->sendNodeInfoToFrontend (nodeId);
                    }
                }
            }
        })

        .withEventListener ("saveScreenshotData", [editor] (const juce::var& v)
        {
            juce::String b64 = v.hasProperty ("data") ? v["data"].toString() : "";
            if (b64.isNotEmpty())
            {
                auto picturesDir = juce::File::getSpecialLocation (juce::File::userPicturesDirectory);
                if (! picturesDir.isDirectory())
                    picturesDir = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Pictures");
                if (! picturesDir.isDirectory())
                    picturesDir = juce::File::getSpecialLocation (juce::File::userDesktopDirectory);

                auto filename = "WHORL_" + juce::Time::getCurrentTime().formatted ("%Y-%m-%d_%H-%M-%S") + ".png";
                auto targetFile = picturesDir.getChildFile (filename);

                juce::MemoryOutputStream mos;
                if (juce::Base64::convertFromBase64 (mos, b64))
                {
                    if (targetFile.replaceWithData (mos.getData(), mos.getDataSize()))
                    {
                        const auto js = "if (window.showScreenshotToast) { window.showScreenshotToast('" 
                            + targetFile.getFileName().replace ("'", "\\'") + "'); }";
                        editor->webBrowser.evaluateJavascript (js);
                    }
                }
            }
        })

        .withEventListener ("saveVideoData", [editor] (const juce::var& v)
        {
            juce::String b64 = v.hasProperty ("data") ? v["data"].toString() : "";
            if (b64.isNotEmpty())
            {
                auto picturesDir = juce::File::getSpecialLocation (juce::File::userPicturesDirectory);
                if (! picturesDir.isDirectory())
                    picturesDir = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Pictures");
                if (! picturesDir.isDirectory())
                    picturesDir = juce::File::getSpecialLocation (juce::File::userDesktopDirectory);

                auto filename = v.hasProperty ("filename") ? v["filename"].toString() : "";
                if (filename.isEmpty())
                    filename = "WHORL_" + juce::Time::getCurrentTime().formatted ("%Y-%m-%d_%H-%M-%S") + ".webm";

                auto targetFile = picturesDir.getChildFile (filename);

                juce::MemoryOutputStream mos;
                if (juce::Base64::convertFromBase64 (mos, b64))
                {
                    if (targetFile.replaceWithData (mos.getData(), mos.getDataSize()))
                    {
                        const auto js = "if (window.showVideoToast) { window.showVideoToast('" 
                            + targetFile.getFileName().replace ("'", "\\'") + "'); }";
                        editor->webBrowser.evaluateJavascript (js);
                    }
                }
            }
        })

        .withEventListener ("saveImageData", [editor] (const juce::var& v)
        {
            juce::String b64 = v.hasProperty ("data") ? v["data"].toString() : "";
            if (b64.isNotEmpty())
            {
                auto picturesDir = juce::File::getSpecialLocation (juce::File::userPicturesDirectory);
                if (! picturesDir.isDirectory())
                    picturesDir = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Pictures");
                if (! picturesDir.isDirectory())
                    picturesDir = juce::File::getSpecialLocation (juce::File::userDesktopDirectory);

                auto filename = v.hasProperty ("filename") ? v["filename"].toString() : "";
                if (filename.isEmpty())
                    filename = "WHORL_" + juce::Time::getCurrentTime().formatted ("%Y-%m-%d_%H-%M-%S") + ".png";

                auto targetFile = picturesDir.getChildFile (filename);

                juce::MemoryOutputStream mos;
                if (juce::Base64::convertFromBase64 (mos, b64))
                {
                    if (targetFile.replaceWithData (mos.getData(), mos.getDataSize()))
                    {
                        const auto js = "if (window.showScreenshotToast) { window.showScreenshotToast('" 
                            + targetFile.getFileName().replace ("'", "\\'") + "'); }";
                        editor->webBrowser.evaluateJavascript (js);
                    }
                }
            }
        })

        .withEventListener ("takeScreenshot", [editor] (const juce::var&)
        {
            editor->takeProductScreenshot();
        });
}

// ============================================================================
// SamplerAudioProcessorEditor
// ============================================================================
SamplerAudioProcessorEditor::SamplerAudioProcessorEditor (SamplerAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p),
      webBrowser (buildWebOptions (this))
{
    setSize (648, 648);
    setResizable (false, false);

    juce::PropertiesFile::Options settingsOptions;
    settingsOptions.applicationName = "ScrapBrainSampler";
    settingsOptions.filenameSuffix = "settings";
    settingsOptions.folderName = "Scrap Brain Audio";
    settingsOptions.osxLibrarySubFolder = "Application Support";
    settingsOptions.storageFormat = juce::PropertiesFile::storeAsXML;
    settingsOptions.millisecondsBeforeSaving = 1200;
    userSettings = std::make_unique<juce::PropertiesFile> (settingsOptions);
    const auto savedDirectoryPath = userSettings->getValue ("lastSampleDirectory");
    const auto savedDirectory = juce::File (savedDirectoryPath);
    lastSampleDirectory = savedDirectoryPath.isNotEmpty() && savedDirectory.isDirectory()
        ? savedDirectory
        : juce::File::getSpecialLocation (juce::File::userMusicDirectory);

    setWindowScale ((float) userSettings->getDoubleValue ("windowScale", 1.0));

    addAndMakeVisible (webBrowser);
    webBrowser.goToURL (juce::WebBrowserComponent::getResourceProviderRoot());
    startTimerHz (30);
}

SamplerAudioProcessorEditor::~SamplerAudioProcessorEditor()
{
    stopTimer();
    audioProcessor.editorClosing();
}

void SamplerAudioProcessorEditor::timerCallback()
{
    // Native slice position drives the outer waveform highlight, so keep this
    // lightweight snapshot at 30 Hz and suppress redundant idle IPC messages.
    const auto voices = audioProcessor.getActiveVoicePlayheads();
    const bool hasVoices = ! voices.isEmpty();
    if (hasVoices || lastVoicesNonEmpty)
    {
        lastVoicesNonEmpty = hasVoices;
        const auto json = hasVoices ? juce::JSON::toString (juce::var (voices)) : juce::String ("[]");
        webBrowser.evaluateJavascript ("if (window.updateVoicePlayheads) { window.updateVoicePlayheads(" + json + "); }");
    }

    const float peak = audioProcessor.getOutputPeak();
    const bool clip = audioProcessor.isOutputClipping();
    if (std::abs (peak - lastSentPeak) > 0.002f
        || (peak <= 0.0001f && lastSentPeak > 0.0001f)
        || clip != lastSentClip)
    {
        lastSentPeak = peak <= 0.0001f ? 0.0f : peak;
        lastSentClip = clip;
        juce::DynamicObject::Ptr meter = new juce::DynamicObject();
        meter->setProperty ("peak", lastSentPeak);
        meter->setProperty ("clip", lastSentClip);
        const auto meterJson = juce::JSON::toString (juce::var (meter.get()));
        webBrowser.evaluateJavascript ("if (window.updateOutputMeter) { window.updateOutputMeter(" + meterJson + "); }");
    }

    if (++transportTimerTick % 3 == 0)
    {
        const auto fxJson = juce::JSON::toString (audioProcessor.getAutomatableFxState());
        if (fxJson != lastSentFxJson)
        {
            lastSentFxJson = fxJson;
            webBrowser.evaluateJavascript ("if (window.updateAutomatableFx) { window.updateAutomatableFx(" + fxJson + "); }");
        }
    }
    sendTransportContextToFrontend();
}

void SamplerAudioProcessorEditor::setWindowScale (float scale)
{
    static constexpr float allowedScales[] = { 0.7f, 0.85f, 1.0f, 1.2f, 1.4f };
    float selected = 1.0f;
    float smallestDistance = 1000.0f;
    for (const auto candidate : allowedScales)
    {
        const auto distance = std::abs (candidate - scale);
        if (distance < smallestDistance)
        {
            smallestDistance = distance;
            selected = candidate;
        }
    }

    const int editorSize = juce::roundToInt (648.0f * selected);
    if (getWidth() != editorSize || getHeight() != editorSize)
        setSize (editorSize, editorSize);

    if (userSettings != nullptr)
    {
        userSettings->setValue ("windowScale", selected);
        userSettings->saveIfNeeded();
    }
}

void SamplerAudioProcessorEditor::sendTransportContextToFrontend (bool force)
{
    const bool standalone = juce::JUCEApplicationBase::isStandaloneApp();
    double bpm = 120.0;
    double ppqPosition = 0.0;
    double barStartPpq = 0.0;
    bool hostPlaying = false;
    const auto midiGateRevision = audioProcessor.getMidiPatternGateRevision();
    const auto midiGate = audioProcessor.isMidiPatternGateOpen();
    const auto midiRecallRevision = audioProcessor.getMidiRecallRevision();
    const auto midiRecallSlot = audioProcessor.getMidiRecallSlot();
    const auto nativeSequencerRevision = audioProcessor.getNativeSequencerRevision();
    const auto nativeSequencerStep = audioProcessor.getNativeSequencerStep();
    const auto nativeSequencerHalf = audioProcessor.getNativeSequencerHalf();

    if (! standalone)
    {
        bpm = audioProcessor.getCachedHostBpm();
        ppqPosition = audioProcessor.getCachedHostPpq();
        barStartPpq = audioProcessor.getCachedHostBarStart();
        hostPlaying = audioProcessor.isCachedHostPlaying();
    }

    bpm = juce::jlimit (20.0, 400.0, bpm);
    if (! force
        && standalone == lastTransportStandalone
        && hostPlaying == lastHostPlaying
        && std::abs (bpm - lastTransportBpm) < 0.001
        && midiGateRevision == lastMidiGateRevision
        && midiRecallRevision == lastMidiRecallRevision
        && nativeSequencerRevision == lastNativeSequencerRevision)
        return;
    lastTransportStandalone = standalone;
    lastHostPlaying = hostPlaying;
    lastTransportBpm = bpm;
    lastMidiGateRevision = midiGateRevision;
    lastMidiRecallRevision = midiRecallRevision;
    lastNativeSequencerRevision = nativeSequencerRevision;

    juce::DynamicObject::Ptr context = new juce::DynamicObject();
    context->setProperty ("isStandalone", standalone);
    context->setProperty ("bpm", bpm);
    context->setProperty ("ppqPosition", ppqPosition);
    context->setProperty ("barStartPpq", barStartPpq);
    context->setProperty ("hostPlaying", hostPlaying);
    context->setProperty ("midiGate", midiGate);
    context->setProperty ("midiGateRevision", (double) midiGateRevision);
    context->setProperty ("midiRecallSlot", midiRecallSlot);
    context->setProperty ("midiRecallRevision", (double) midiRecallRevision);
    context->setProperty ("nativeSequencerStep", nativeSequencerStep);
    context->setProperty ("nativeSequencerHalf", nativeSequencerHalf);
    context->setProperty ("nativeSequencerRevision", (double) nativeSequencerRevision);
    const auto contextJson = juce::JSON::toString (juce::var (context.get()));
    webBrowser.evaluateJavascript ("if (window.updateTransportContext) { window.updateTransportContext(" + contextJson + "); }");
}

void SamplerAudioProcessorEditor::takeProductScreenshot()
{
    juce::Image snap;

   #if JUCE_WINDOWS
    if (auto* peer = getPeer())
    {
        HWND hwnd = (HWND) peer->getNativeHandle();
        if (hwnd != nullptr)
        {
            RECT rc;
            GetClientRect (hwnd, &rc);
            const int width = rc.right - rc.left;
            const int height = rc.bottom - rc.top;

            if (width > 0 && height > 0)
            {
                HDC hdcWindow = GetDC (hwnd);
                HDC hdcMem = CreateCompatibleDC (hdcWindow);
                HBITMAP hbm = CreateCompatibleBitmap (hdcWindow, width, height);
                HGDIOBJ hOld = SelectObject (hdcMem, hbm);

                // PrintWindow with PW_RENDERFULLCONTENT (2) grabs hardware accelerated child controls (WebView2)
                const BOOL printOk = PrintWindow (hwnd, hdcMem, 2);
                if (! printOk)
                    BitBlt (hdcMem, 0, 0, width, height, hdcWindow, 0, 0, SRCCOPY);

                BITMAPINFOHEADER bi = {};
                bi.biSize = sizeof (BITMAPINFOHEADER);
                bi.biWidth = width;
                bi.biHeight = -height; // top-down DIB
                bi.biPlanes = 1;
                bi.biBitCount = 32;
                bi.biCompression = BI_RGB;

                snap = juce::Image (juce::Image::ARGB, width, height, false);
                juce::Image::BitmapData bmpData (snap, juce::Image::BitmapData::writeOnly);

                GetDIBits (hdcMem, hbm, 0, height, bmpData.data, (BITMAPINFO*) &bi, DIB_RGB_COLORS);

                // Ensure opacity is solid
                for (int y = 0; y < height; ++y)
                {
                    auto* row = bmpData.getLinePointer (y);
                    for (int x = 0; x < width; ++x)
                        row[x * 4 + 3] = 255;
                }

                SelectObject (hdcMem, hOld);
                DeleteObject (hbm);
                DeleteDC (hdcMem);
                ReleaseDC (hwnd, hdcWindow);
            }
        }
    }
   #endif

    if (! snap.isValid())
        snap = createComponentSnapshot (getLocalBounds());

    if (snap.isValid())
    {
        auto picturesDir = juce::File::getSpecialLocation (juce::File::userPicturesDirectory);
        if (! picturesDir.isDirectory())
            picturesDir = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Pictures");
        if (! picturesDir.isDirectory())
            picturesDir = juce::File::getSpecialLocation (juce::File::userDesktopDirectory);

        auto filename = "WHORL_" + juce::Time::getCurrentTime().formatted ("%Y-%m-%d_%H-%M-%S") + ".png";
        auto targetFile = picturesDir.getChildFile (filename);

        juce::FileOutputStream stream (targetFile);
        if (stream.openedOk())
        {
            juce::PNGImageFormat png;
            png.writeImageToStream (snap, stream);

            const auto js = "if (window.showScreenshotToast) { window.showScreenshotToast('" 
                + targetFile.getFileName().replace ("'", "\\'") + "'); }";
            webBrowser.evaluateJavascript (js);
        }
    }
}

void SamplerAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff121214));
}

void SamplerAudioProcessorEditor::resized()
{
    webBrowser.setBounds (getLocalBounds());
}

bool SamplerAudioProcessorEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& file : files)
    {
        const auto ext = juce::File (file).getFileExtension().toLowerCase();
        if (ext == ".wav" || ext == ".mp3" || ext == ".flac" || ext == ".aiff" || ext == ".aif" || ext == ".ogg")
            return true;
    }
    return false;
}

void SamplerAudioProcessorEditor::filesDropped (const juce::StringArray& files, int /*x*/, int /*y*/)
{
    for (const auto& filePath : files)
    {
        const juce::File file (filePath);
        if (file.existsAsFile())
        {
            const auto ext = file.getFileExtension().toLowerCase();
            if (ext == ".wav" || ext == ".mp3" || ext == ".flac" || ext == ".aiff" || ext == ".aif" || ext == ".ogg")
            {
                const juce::String nodeId = "node_" + juce::String (juce::Time::currentTimeMillis());
                if (audioProcessor.loadAudioFileForNode (nodeId, file))
                {
                    sendNodeInfoToFrontend (nodeId);
                    break;
                }
            }
        }
    }
}

static juce::String waveformPeaksToCsv (const juce::Array<juce::var>& peaks)
{
    juce::StringArray values;
    values.ensureStorageAllocated (peaks.size());
    for (const auto& peak : peaks)
        values.add (juce::String ((double) peak, 7));
    return values.joinIntoString (",");
}

void SamplerAudioProcessorEditor::sendNodeInfoToFrontend (const juce::String& nodeId)
{
    auto meta = audioProcessor.getNodeMetadata (nodeId);
    if (meta.name.isEmpty()) return;

    juce::DynamicObject::Ptr obj = new juce::DynamicObject();
    obj->setProperty ("nodeId", nodeId);
    obj->setProperty ("name", meta.name);
    obj->setProperty ("sampleRate", meta.sampleRate);
    obj->setProperty ("channels", meta.channelCount);
    obj->setProperty ("duration", meta.durationSeconds);
    obj->setProperty ("rootNote", meta.rootNote);
    obj->setProperty ("peaksCsv", waveformPeaksToCsv (meta.waveformPeaks));
    obj->setProperty ("textureCsv", waveformPeaksToCsv (meta.waveformTexture));
    obj->setProperty ("lowBandCsv", waveformPeaksToCsv (meta.waveformLowBand));
    obj->setProperty ("midBandCsv", waveformPeaksToCsv (meta.waveformMidBand));
    obj->setProperty ("highBandCsv", waveformPeaksToCsv (meta.waveformHighBand));
    obj->setProperty ("peakPairs", true);
    obj->setProperty ("x", meta.uiX);
    obj->setProperty ("y", meta.uiY);
    obj->setProperty ("seed", meta.visualSeed);
    obj->setProperty ("organismType", meta.organismType);
    obj->setProperty ("paletteIndex", meta.paletteIndex);
    obj->setProperty ("shapeRotation", meta.shapeRotation);
    obj->setProperty ("missing", meta.isMissing);
    obj->setProperty ("shapeMemory", meta.shapeMemoryJson);

    juce::var dataVar (obj.get());
    juce::String jsonStr = juce::JSON::toString (dataVar);

    webBrowser.evaluateJavascript ("if (window.updateSampleData) { window.updateSampleData(" + jsonStr + "); }");
}

void SamplerAudioProcessorEditor::sendRestoredSceneToFrontend()
{
    // WHORL is a one-sample instrument. Restore only the newest entry
    // instead of serialising every legacy node and its waveform into the WebView.
    const auto nodeId = audioProcessor.getLastNodeId();
    if (nodeId.isNotEmpty())
        sendNodeInfoToFrontend (nodeId);
}

void SamplerAudioProcessorEditor::sendPatternPresetsToFrontend()
{
    auto presetFile = getPatternPresetFile();
    if (! presetFile.existsAsFile())
        presetFile = getBloomPatternPresetFile();
    if (! presetFile.existsAsFile())
        presetFile = getMicroSamplerPatternPresetFile();
    if (! presetFile.existsAsFile())
        return;

    const auto parsed = juce::JSON::parse (presetFile.loadFileAsString());
    if (parsed.isVoid())
        return;

    const auto json = juce::JSON::toString (parsed);
    webBrowser.evaluateJavascript ("if (window.updatePatternPresets) { window.updatePatternPresets(" + json + "); }");
}

void SamplerAudioProcessorEditor::savePatternPresets (const juce::String& json)
{
    const auto parsed = juce::JSON::parse (json);
    const auto presetFile = getPatternPresetFile();
    bool success = ! parsed.isVoid();

    if (success)
    {
        success = presetFile.getParentDirectory().createDirectory().wasOk();
        if (success)
            success = presetFile.replaceWithText (juce::JSON::toString (parsed, false));
    }

    juce::DynamicObject::Ptr result = new juce::DynamicObject();
    result->setProperty ("success", success);
    result->setProperty ("path", presetFile.getFullPathName());
    const auto resultJson = juce::JSON::toString (juce::var (result.get()));
    webBrowser.evaluateJavascript ("if (window.patternSaveResult) { window.patternSaveResult(" + resultJson + "); }");
}

void SamplerAudioProcessorEditor::openFileChooser (const juce::String& nodeId)
{
    pendingFileChooserNodeId = nodeId;

    fileChooser = std::make_unique<juce::FileChooser> (
        "Select Audio Sample...",
        lastSampleDirectory,
        "*.wav;*.mp3;*.flac;*.aiff;*.aif;*.ogg"
    );

    auto browseFlags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;

    fileChooser->launchAsync (browseFlags, [this] (const juce::FileChooser& fc)
    {
        auto result = fc.getResult();
        if (result.existsAsFile())
        {
            lastSampleDirectory = result.getParentDirectory();
            if (userSettings != nullptr)
            {
                userSettings->setValue ("lastSampleDirectory", lastSampleDirectory.getFullPathName());
                userSettings->saveIfNeeded();
            }
            juce::String targetId = pendingFileChooserNodeId;
            if (targetId.isEmpty())
                targetId = "node_" + juce::String (juce::Time::currentTimeMillis());

            if (audioProcessor.loadAudioFileForNode (targetId, result))
            {
                sendNodeInfoToFrontend (targetId);
            }
        }
    });
}

void SamplerAudioProcessorEditor::sendLicenseStatusToFrontend()
{
    const bool valid = audioProcessor.isLicenseValid();
    const juce::String key = audioProcessor.getRegisteredLicenseKey();

    juce::String masked;
    if (key.isNotEmpty())
    {
        if (key.length() > 8)
            masked = key.substring (0, 4) + "-****-****-" + key.substring (key.length() - 4);
        else
            masked = "WHORL-****";
    }

    juce::DynamicObject::Ptr obj = new juce::DynamicObject();
    obj->setProperty ("isLicensed", valid);
    obj->setProperty ("registeredKey", masked);

    const auto jsonStr = juce::JSON::toString (juce::var (obj.get()));
    webBrowser.evaluateJavascript ("if (window.updateLicenseStatus) { window.updateLicenseStatus(" + jsonStr + "); }");
}
