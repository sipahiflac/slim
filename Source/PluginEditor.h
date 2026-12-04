#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_data_structures/juce_data_structures.h>
#include "PluginProcessor.h"

class SamplerAudioProcessorEditor  : public juce::AudioProcessorEditor,
                                     public juce::FileDragAndDropTarget,
                                     private juce::Timer
{
public:
    SamplerAudioProcessorEditor (SamplerAudioProcessor&);
    ~SamplerAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

    void sendNodeInfoToFrontend (const juce::String& nodeId);
    void sendRestoredSceneToFrontend ();
    void sendPatternPresetsToFrontend();
    void sendLicenseStatusToFrontend();

private:
    SamplerAudioProcessor& audioProcessor;
    juce::WebBrowserComponent webBrowser;
    std::unique_ptr<juce::FileChooser> fileChooser;
    juce::String pendingFileChooserNodeId;
    std::unique_ptr<juce::PropertiesFile> userSettings;
    juce::File lastSampleDirectory;
    double lastTransportBpm = -1.0;
    bool lastTransportStandalone = false;
    bool lastHostPlaying = false;
    uint64_t lastMidiGateRevision = 0;
    uint64_t lastMidiRecallRevision = 0;
    uint64_t lastNativeSequencerRevision = 0;
    int transportTimerTick = 0;
    bool lastVoicesNonEmpty = true;
    float lastSentPeak = -1.0f;
    bool lastSentClip = false;
    juce::String lastSentFxJson;

    void openFileChooser (const juce::String& nodeId);
    void savePatternPresets (const juce::String& json);
    void setWindowScale (float scale);
    void sendTransportContextToFrontend (bool force = false);
    void takeProductScreenshot();
    void timerCallback() override;

    static juce::WebBrowserComponent::Options buildWebOptions (SamplerAudioProcessorEditor* editor);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SamplerAudioProcessorEditor)
};
