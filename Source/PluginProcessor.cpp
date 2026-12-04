#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    int rootNoteFromFileName (const juce::String& fileName)
    {
        const auto text = juce::File (fileName).getFileNameWithoutExtension().toUpperCase();
        const int semitones[] = { 9, 11, 0, 2, 4, 5, 7 }; // A..G
        juce::StringArray tokens;
        tokens.addTokens (text, " _-.()[]{}", "");
        tokens.removeEmptyStrings();

        // Search from the end: sample libraries commonly append the root note,
        // e.g. AB_AP_Fantastic_Bass_One_Shot_Louder_B.
        for (int tokenIndex = tokens.size() - 1; tokenIndex >= 0; --tokenIndex)
        {
            const auto token = tokens[tokenIndex];
            if (token.isEmpty() || token.length() > 3)
                continue;

            const auto letter = token[0];
            if (letter < 'A' || letter > 'G')
                continue;

            int cursor = 1;
            int accidental = 0;
            if (cursor < token.length() && token[cursor] == '#') { accidental = 1; ++cursor; }
            else if (cursor < token.length() && token[cursor] == 'B') { accidental = -1; ++cursor; }

            int octave = 3;
            if (cursor < token.length() && token[cursor] >= '0' && token[cursor] <= '9')
            {
                octave = (int) (token[cursor] - '0');
                ++cursor;
            }

            if (cursor != token.length())
                continue;

            int noteClass = (semitones[(int) (letter - 'A')] + accidental + 12) % 12;
            return juce::jlimit (0, 127, 12 * (octave + 1) + noteClass);
        }

        return -1;
    }

    int estimateRootNote (const juce::AudioBuffer<float>&, double, const juce::String& fileName)
    {
        const int namedNote = rootNoteFromFileName (fileName);
        return namedNote >= 0 ? namedNote : 60; // No reliable filename hint: C4.
    }
}

SamplerAudioProcessor::SamplerAudioProcessor()
    : AudioProcessor (BusesProperties()
#if ! JucePlugin_IsMidiEffect
 #if ! JucePlugin_IsSynth
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
 #endif
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
#endif
                      ),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    formatManager.registerBasicFormats();
#if JUCE_USE_MP3AUDIOFORMAT
    formatManager.registerFormat (new juce::MP3AudioFormat(), true);
#endif

    for (int i = 0; i < 32; ++i)
    {
        synth.addVoice (new CustomSamplerVoice());
    }

    outputGainParamPtr = apvts.getRawParameterValue ("outputGain");
    for (auto& packed : rackFxOrderPacked)
        packed.store (defaultPackedFxOrder, std::memory_order_relaxed);
    static const char* rackNamesInit[3] { "circle_", "triangle_", "square_" };
    for (int r = 0; r < 3; ++r)
    {
        const juce::String p (rackNamesInit[r]);
        auto& rp = rackParamPtrs[(size_t) r];
        rp.distortOn       = apvts.getRawParameterValue (p + "distortOn");
        rp.distortAmount   = apvts.getRawParameterValue (p + "distortAmount");
        rp.distortTone     = apvts.getRawParameterValue (p + "distortTone");
        rp.distortTypeV2   = apvts.getRawParameterValue (p + "distortTypeV2");
        rp.delayOn         = apvts.getRawParameterValue (p + "delayOn");
        rp.delayAmount     = apvts.getRawParameterValue (p + "delayAmount");
        rp.delayFeedback   = apvts.getRawParameterValue (p + "delayFeedback");
        rp.delayFilter     = apvts.getRawParameterValue (p + "delayFilter");
        rp.delayPingPong   = apvts.getRawParameterValue (p + "delayPingPong");
        rp.delayTimeV2     = apvts.getRawParameterValue (p + "delayTimeV2");
        rp.autoPanOn       = apvts.getRawParameterValue (p + "autoPanOn");
        rp.autoPanSpread   = apvts.getRawParameterValue (p + "autoPanSpread");
        rp.autoPanShape    = apvts.getRawParameterValue (p + "autoPanShape");
        rp.autoPanRate     = apvts.getRawParameterValue (p + "autoPanRate");
        rp.reverseOn       = apvts.getRawParameterValue (p + "reverseOn");
        rp.reverseLength   = apvts.getRawParameterValue (p + "reverseLength");
        rp.tapeStopOn      = apvts.getRawParameterValue (p + "tapeStopOn");
        rp.tapeStopSpeed   = apvts.getRawParameterValue (p + "tapeStopSpeed");
        rp.filterOn        = apvts.getRawParameterValue (p + "filterOn");
        rp.filterAmount    = apvts.getRawParameterValue (p + "filterAmount");
        rp.filterResonance = apvts.getRawParameterValue (p + "filterResonance");
        rp.filterType      = apvts.getRawParameterValue (p + "filterType");
        rp.filterSlope     = apvts.getRawParameterValue (p + "filterSlope");
        rp.reverbOn        = apvts.getRawParameterValue (p + "reverbOn");
        rp.reverbMix       = apvts.getRawParameterValue (p + "reverbMix");
        rp.reverbDecay     = apvts.getRawParameterValue (p + "reverbDecay");
        rp.reverbTone      = apvts.getRawParameterValue (p + "reverbTone");
        rp.reverbSize      = apvts.getRawParameterValue (p + "reverbSize");
    }

    initializeLicenseState();
}

SamplerAudioProcessor::~SamplerAudioProcessor()
{
    previewRequestSequence.fetch_add (1, std::memory_order_release);
    previewThreadPool.removeAllJobs (false, 0);
}

juce::AudioProcessorValueTreeState::ParameterLayout SamplerAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterInt>   ("rootNote", "Root Note", 0, 127, 60));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("attack",   "Attack",    0.001f, 5.0f, 0.01f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("decay",    "Decay",     0.001f, 5.0f, 0.5f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("sustain",  "Sustain",   0.0f,   1.0f, 1.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("release",  "Release",   0.001f, 5.0f, 0.3f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("gain",     "Gain",      0.0f,   2.0f, 0.8f));
    params.push_back (std::make_unique<juce::AudioParameterInt>   ("pitch",    "Pitch Tune", -12,    12,   0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("outputGain", "Output Gain",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.01f), 0.0f, "dB"));

    const juce::StringArray rackIds { "circle", "triangle", "square" };
    const juce::StringArray rackNames { "Circle", "Triangle", "Square" };
    for (int rack = 0; rack < rackIds.size(); ++rack)
    {
        const auto prefix = rackIds[rack] + "_";
        const auto name = rackNames[rack] + " ";
        const float defaultDistort = rack == 0 ? 0.22f : rack == 2 ? 0.20f : 0.0f;
        const int defaultDistortTypeV2 = rack == 0 ? 0 : rack == 2 ? 4 : 0;
        const float defaultDelay = rack == 0 ? 0.35f : rack == 2 ? 0.25f : 0.0f;
        const float defaultFeedback = rack == 0 ? 0.30f : rack == 2 ? 0.32f : 0.28f;
        const float defaultDelayFilter = rack == 0 ? 0.42f : rack == 2 ? 0.45f : 0.50f;
        const bool defaultPingPong = rack == 2;
        const int defaultDelayTimeV2 = rack == 0 ? 5 : rack == 2 ? 7 : 5;
        const float defaultPan = rack == 0 ? 0.50f : rack == 2 ? 0.25f : 0.0f;
        const bool defaultReverse = rack == 1;
        const float defaultFilter = rack == 1 ? 0.30f : rack == 2 ? 0.18f : 0.0f;

        params.push_back (std::make_unique<juce::AudioParameterBool> (prefix + "distortOn", name + "Distort Enable", true));
        params.push_back (std::make_unique<juce::AudioParameterFloat> (prefix + "distortAmount", name + "Distort Drive", 0.0f, 1.0f, defaultDistort));
        params.push_back (std::make_unique<juce::AudioParameterFloat> (prefix + "distortTone", name + "Distort Tone", 0.0f, 1.0f, 0.5f));
        params.push_back (std::make_unique<juce::AudioParameterChoice> (prefix + "distortTypeV2", name + "Distort Type", juce::StringArray { "TANH", "ATAN", "HARD", "RECT", "FOLD" }, defaultDistortTypeV2));

        params.push_back (std::make_unique<juce::AudioParameterBool> (prefix + "delayOn", name + "Delay Enable", true));
        params.push_back (std::make_unique<juce::AudioParameterFloat> (prefix + "delayAmount", name + "Delay Amount", 0.0f, 1.0f, defaultDelay));
        params.push_back (std::make_unique<juce::AudioParameterFloat> (prefix + "delayFeedback", name + "Delay Feedback", 0.0f, 1.0f, defaultFeedback));
        params.push_back (std::make_unique<juce::AudioParameterFloat> (prefix + "delayFilter", name + "Delay Tone", 0.0f, 1.0f, defaultDelayFilter));
        params.push_back (std::make_unique<juce::AudioParameterBool> (prefix + "delayPingPong", name + "Delay Ping Pong", defaultPingPong));
        params.push_back (std::make_unique<juce::AudioParameterChoice> (prefix + "delayTimeV2", name + "Delay Time", juce::StringArray { "1/32", "1/16T", "1/16", "1/8T", "1/16.", "1/8", "1/8.", "1/4", "1/2" }, defaultDelayTimeV2));

        params.push_back (std::make_unique<juce::AudioParameterBool> (prefix + "autoPanOn", name + "Auto Pan Enable", true));
        params.push_back (std::make_unique<juce::AudioParameterFloat> (prefix + "autoPanSpread", name + "Auto Pan Amount", 0.0f, 1.0f, defaultPan));
        params.push_back (std::make_unique<juce::AudioParameterChoice> (prefix + "autoPanShape", name + "Auto Pan Shape", juce::StringArray { "SIN", "TRI", "SAW", "SQR" }, 0));
        params.push_back (std::make_unique<juce::AudioParameterChoice> (prefix + "autoPanRate", name + "Auto Pan Rate", juce::StringArray { "1/16", "1/8", "1/4", "1/2", "1/1" }, 2));

        params.push_back (std::make_unique<juce::AudioParameterBool> (prefix + "reverseOn", name + "Reverse", defaultReverse));
        params.push_back (std::make_unique<juce::AudioParameterChoice> (prefix + "reverseLength", name + "Reverse Length", juce::StringArray { "Full", "Half" }, 0));

        params.push_back (std::make_unique<juce::AudioParameterBool> (prefix + "tapeStopOn", name + "Tape Stop", false));
        params.push_back (std::make_unique<juce::AudioParameterFloat> (prefix + "tapeStopSpeed", name + "Tape Stop Speed", 0.0f, 1.0f, 0.45f));

        params.push_back (std::make_unique<juce::AudioParameterBool> (prefix + "filterOn", name + "Filter Enable", true));
        params.push_back (std::make_unique<juce::AudioParameterFloat> (prefix + "filterAmount", name + "Filter Cutoff", 0.0f, 1.0f, defaultFilter));
        params.push_back (std::make_unique<juce::AudioParameterFloat> (prefix + "filterResonance", name + "Filter Resonance", 0.0f, 1.0f, 0.15f));
        params.push_back (std::make_unique<juce::AudioParameterChoice> (prefix + "filterType", name + "Filter Type", juce::StringArray { "LP", "HP", "BP", "NOTCH" }, 0));
        params.push_back (std::make_unique<juce::AudioParameterChoice> (prefix + "filterSlope", name + "Filter Slope", juce::StringArray { "12dB", "24dB" }, 0));

        params.push_back (std::make_unique<juce::AudioParameterBool> (prefix + "reverbOn", name + "Reverb Enable", false));
        params.push_back (std::make_unique<juce::AudioParameterFloat> (prefix + "reverbMix", name + "Reverb Amount", 0.0f, 1.0f, 0.35f));
        params.push_back (std::make_unique<juce::AudioParameterFloat> (prefix + "reverbDecay", name + "Reverb Decay", 0.0f, 1.0f, 0.50f));
        params.push_back (std::make_unique<juce::AudioParameterFloat> (prefix + "reverbTone", name + "Reverb Tone", 0.0f, 1.0f, 0.55f));
        params.push_back (std::make_unique<juce::AudioParameterChoice> (prefix + "reverbSize", name + "Reverb Size", juce::StringArray { "SMALL", "MED", "LARGE" }, 1));
    }

    return { params.begin(), params.end() };
}

const juce::String SamplerAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool SamplerAudioProcessor::acceptsMidi() const { return true; }
bool SamplerAudioProcessor::producesMidi() const { return false; }
bool SamplerAudioProcessor::isMidiEffect() const { return false; }
double SamplerAudioProcessor::getTailLengthSeconds() const { return 5.0; }

bool SamplerAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* SamplerAudioProcessor::createEditor()
{
    return new SamplerAudioProcessorEditor (*this);
}

int SamplerAudioProcessor::getNumPrograms() { return 1; }
int SamplerAudioProcessor::getCurrentProgram() { return 0; }
void SamplerAudioProcessor::setCurrentProgram (int) {}
const juce::String SamplerAudioProcessor::getProgramName (int) { return {}; }
void SamplerAudioProcessor::changeProgramName (int, const juce::String&) {}

void SamplerAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);
    delayRing.setSize (2, juce::jmax (2, (int) std::ceil (sampleRate * 4.0)), false, true, false);
    nativeScratch.setSize (2, juce::jmax (1, samplesPerBlock), false, true, false);
    delaySendScratch.setSize (2, juce::jmax (1, samplesPerBlock), false, true, false);
    reverbSendScratch.setSize (2, juce::jmax (1, samplesPerBlock), false, true, false);
    delayRing.clear();
    delayWritePosition = 0;
    delayFilterState[0] = delayFilterState[1] = 0.0f;
    delayTiltState[0] = delayTiltState[1] = 0.0f;

    autoPanPhase = 0.0;
    autoPanSqrSmooth = 0.0f;

    for (int i = 0; i < fdnNumLines; ++i)
    {
        fdnLines[(size_t) i].assign ((size_t) fdnMaxDelay, 0.0f);
        fdnWritePos[(size_t) i] = 0;
        fdnLpState[(size_t) i] = 0.0f;
    }
    smoothedReverbMix = 0.0f;
    delayTailRackIndex = 0;
    reverbTailRackIndex = 0;
    delayBusAwake = false;
    reverbBusAwake = false;
    delaySilentSamples = 0;
    reverbSilentSamples = 0;
    for (int ch = 0; ch < 2; ++ch)
    {
        tailDistortPrevIn[ch] = 0.0f;
        tailDistortDcPrevIn[ch] = 0.0f;
        tailDistortDcPrevOut[ch] = 0.0f;
        tailDistortToneState[ch] = 0.0f;
        for (int st = 0; st < 2; ++st)
            for (int k = 0; k < 2; ++k)
                tailFilterState[ch][st][k] = 0.0;
    }
    tailCurFilterG = 0.0;
    tailCurFilterWet = 0.0f;
    tailFilterInit = false;
    standaloneSamplesToBoundary = 0.0;
    standaloneHalfStep = 0;
    nativeWasRunning = false;
    lastHostHalfStep = -1;
    heldMidiNotes.fill (false);
    heldMidiRecallNotes.fill (false);
    heldMidiNoteCount = 0;
    midiPatternGate.store (false, std::memory_order_release);
}

void SamplerAudioProcessor::releaseResources()
{
    const juce::ScopedLock sl (audioLock);
    heldMidiNotes.fill (false);
    heldMidiRecallNotes.fill (false);
    heldMidiNoteCount = 0;
    if (midiPatternGate.exchange (false, std::memory_order_acq_rel))
        midiPatternGateRevision.fetch_add (1, std::memory_order_release);
    stopNativeVoices();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool SamplerAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return true;
}
#endif

void SamplerAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    // Hardware/DSP-Level DRM Enforcement: Without a valid cryptographic license,
    // all audio processing and synthesis is strictly silenced.
    if (! isLicensed.load (std::memory_order_acquire))
    {
        for (auto i = 0; i < totalNumOutputChannels; ++i)
            buffer.clear (i, 0, buffer.getNumSamples());
        outputPeak.store (0.0f, std::memory_order_release);
        return;
    }

    juce::MidiBuffer processedMidi;
    const bool gateWasOpen = heldMidiNoteCount > 0;
    for (const auto metadata : midiMessages)
    {
        const auto message = metadata.getMessage();
        const auto pos = metadata.samplePosition;

        if (message.isAllNotesOff() || message.isAllSoundOff())
        {
            heldMidiNotes.fill (false);
            heldMidiRecallNotes.fill (false);
            heldMidiNoteCount = 0;
            processedMidi.addEvent (message, pos);
            continue;
        }
        if (! message.isNoteOnOrOff())
        {
            processedMidi.addEvent (message, pos);
            continue;
        }

        const auto note = juce::jlimit (0, 127, message.getNoteNumber());
        // C#0, D0, D#0 and E0 are control keys for the four slice-memory slots.
        // We catch all octave variations (pitch class 1..4, note <= 48).
        // They are strictly consumed here and NEVER enter the audio path.
        const int pitchClass = note % 12;
        if (note <= 48 && pitchClass >= 1 && pitchClass <= 4)
        {
            const int recallIndex = pitchClass - 1;
            const auto idx = (size_t) recallIndex;
            if (message.isNoteOn())
            {
                if (! heldMidiRecallNotes[idx])
                {
                    heldMidiRecallNotes[idx] = true;
                    queuedMemorySlot.store (recallIndex, std::memory_order_release);
                    midiRecallSlot.store (recallIndex, std::memory_order_release);
                    midiRecallRevision.fetch_add (1, std::memory_order_release);
                }
            }
            else
            {
                heldMidiRecallNotes[idx] = false;
            }
            continue;
        }

        if (message.isNoteOn())
        {
            if (! heldMidiNotes[(size_t) note])
            {
                heldMidiNotes[(size_t) note] = true;
                ++heldMidiNoteCount;
            }
        }
        else if (heldMidiNotes[(size_t) note])
        {
            heldMidiNotes[(size_t) note] = false;
            heldMidiNoteCount = juce::jmax (0, heldMidiNoteCount - 1);
        }

        processedMidi.addEvent (message, pos);
    }

    const bool gateIsOpen = heldMidiNoteCount > 0;
    if (gateIsOpen != gateWasOpen)
    {
        midiPatternGate.store (gateIsOpen, std::memory_order_release);
        midiPatternGateRevision.fetch_add (1, std::memory_order_release);
    }

    applyPendingNativeSequence();

    bool hostPlaying = false;
    double hostBpm = standaloneSequencerBpm.load (std::memory_order_acquire);
    double hostPpq = 0.0;
    bool hasHostPosition = false;
    if (auto* hostPlayHead = getPlayHead())
        if (const auto position = hostPlayHead->getPosition())
        {
            if (const auto bpm = position->getBpm())
            {
                hostBpm = *bpm;
                standaloneSequencerBpm.store (hostBpm, std::memory_order_release);
                cachedHostBpm.store (hostBpm, std::memory_order_release);
            }
            if (const auto ppq = position->getPpqPosition())
            {
                hostPpq = *ppq;
                hasHostPosition = true;
                cachedHostPpq.store (hostPpq, std::memory_order_release);
            }
            if (const auto barStart = position->getPpqPositionOfLastBarStart())
            {
                cachedHostBarStart.store (*barStart, std::memory_order_release);
            }
            hostPlaying = position->getIsPlaying();
            cachedHostPlaying.store (hostPlaying, std::memory_order_release);
        }

    hostBpm = juce::jlimit (20.0, 400.0, hostBpm);
    activeNativeSequence.bpm = hostBpm;
    const bool midiGateOpen = heldMidiNoteCount > 0;
    const bool manuallyRunning = standaloneSequencerPlaying.load (std::memory_order_acquire);
    const bool activeSampleExists = activeNativeSequence.nodeId.isNotEmpty() || activeNodeId.isNotEmpty();
    const bool nativeRunning = activeSampleExists && (manuallyRunning || midiGateOpen);

    processedMidi.clear();
    buffer.clear();
    const juce::ScopedLock sl (audioLock);
    synth.renderNextBlock (buffer, processedMidi, 0, buffer.getNumSamples());

    bool anyVoiceActive = realtimeVoice.active;
    for (int v = 0; v < maxFadingVoices; ++v)
        if (fadingVoices[v].active) anyVoiceActive = true;

    if (! nativeRunning)
    {
        if (nativeWasRunning)
            stopNativeVoices();
        nativeWasRunning = false;
        lastHostHalfStep = -1;

        if (anyVoiceActive || delayBusAwake || reverbBusAwake)
            renderNativeVoices (buffer, 0, buffer.getNumSamples());
    }
    else
    {
        int cursor = 0;

        // Use the host PPQ clock when the DAW transport is playing.
        // It provides 100% sample-accurate, drift-free synchronization with the DAW grid.
        if (hasHostPosition && hostPlaying && ! juce::JUCEApplicationBase::isStandaloneApp())
        {
            const double ppqPerSample = (hostBpm / 60.0) / juce::jmax (1.0, getSampleRate());
            const double halfStepsPerSample = ppqPerSample * 8.0;

            while (cursor < buffer.getNumSamples())
            {
                const double currentPpq = hostPpq + cursor * ppqPerSample;
                const double absoluteHalf = currentPpq * 8.0;
                const int currentHalf = (int) std::floor (absoluteHalf + 1.0e-9);

                if (currentHalf != lastHostHalfStep)
                {
                    triggerNativeEvent ((currentHalf % 32 + 32) % 32);
                    lastHostHalfStep = currentHalf;
                }

                const double fraction = absoluteHalf - std::floor (absoluteHalf);
                const double samplesRemaining = (1.0 - fraction) / juce::jmax (1.0e-12, halfStepsPerSample);
                const int samplesToNext = juce::jlimit (1, buffer.getNumSamples() - cursor,
                                                        (int) std::ceil (samplesRemaining));

                renderNativeVoices (buffer, cursor, samplesToNext);
                cursor += samplesToNext;
            }
        }
        else
        {
            const double samplesPerHalfStep = getSampleRate() * 60.0 / hostBpm / 8.0;

            if (! nativeWasRunning)
            {
                standaloneHalfStep = 0;
                standaloneSamplesToBoundary = 0.0;
            }

            while (cursor < buffer.getNumSamples())
            {
                if (standaloneSamplesToBoundary <= 0.0)
                {
                    triggerNativeEvent (standaloneHalfStep);
                    standaloneHalfStep = (standaloneHalfStep + 1) % 32;
                    standaloneSamplesToBoundary += samplesPerHalfStep;
                }

                const int segment = juce::jmin (buffer.getNumSamples() - cursor,
                                                juce::jmax (1, (int) std::ceil (standaloneSamplesToBoundary)));
                renderNativeVoices (buffer, cursor, segment);
                cursor += segment;
                standaloneSamplesToBoundary -= segment;
            }
        }
        nativeWasRunning = true;
    }

    const float outputDb = outputGainParamPtr != nullptr
        ? outputGainParamPtr->load (std::memory_order_relaxed) : 0.0f;
    buffer.applyGain (juce::Decibels::decibelsToGain (outputDb));

    float blockPeak = 0.0f;
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        blockPeak = juce::jmax (blockPeak, buffer.getMagnitude (channel, 0, buffer.getNumSamples()));
    const float decay = (float) std::exp (-buffer.getNumSamples()
        / juce::jmax (1.0, getSampleRate() * 0.34));
    float previousPeak = outputPeak.load (std::memory_order_relaxed);
    const float displayedPeak = juce::jmax (blockPeak, previousPeak * decay);
    outputPeak.store (displayedPeak, std::memory_order_release);
    if (blockPeak >= 0.999f)
        outputClip.store (true, std::memory_order_release);
}

bool SamplerAudioProcessor::loadAudioFileForNode (const juce::String& nodeId, const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr)
        return false;

    {
        const juce::ScopedLock sl (audioLock);
        auto data = std::make_shared<NodeAudioData>();
        data->id = nodeId;
        data->name = file.getFileName();
        data->sourceFilePath = file.getFullPathName();
        data->sampleRate = reader->sampleRate;
        int numSamples = (int) reader->lengthInSamples;
        int channels = (int) reader->numChannels;

        data->rawBuffer.setSize (channels, numSamples);
        reader->read (&data->rawBuffer, 0, numSamples, 0, true, true);
        data->durationSeconds = (double) numSamples / reader->sampleRate;
        generateWaveformAnalysis (data->rawBuffer, data->sampleRate,
                                  data->waveformPeaks, data->waveformTexture,
                                  data->waveformLowBand, data->waveformMidBand, data->waveformHighBand);
        data->rootNote = estimateRootNote (data->rawBuffer, data->sampleRate, data->name);
        nodeMap[nodeId] = data;
        activeNodeId = nodeId;
        updateSamplerSoundForNode (nodeId);
    }
    return true;
}

bool SamplerAudioProcessor::loadAudioFromMemoryForNode (const juce::String& nodeId, const void* data, size_t size, const juce::String& fileName)
{
    auto memoryStream = std::make_unique<juce::MemoryInputStream> (data, size, false);
    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (std::move (memoryStream)));

    if (reader == nullptr)
        return false;

    {
        const juce::ScopedLock sl (audioLock);
        auto nodeData = std::make_shared<NodeAudioData>();
        nodeData->id = nodeId;
        nodeData->name = fileName;
        nodeData->sampleRate = reader->sampleRate;
        int numSamples = (int) reader->lengthInSamples;
        int channels = (int) reader->numChannels;

        nodeData->rawBuffer.setSize (channels, numSamples);
        reader->read (&nodeData->rawBuffer, 0, numSamples, 0, true, true);
        nodeData->durationSeconds = (double) numSamples / reader->sampleRate;
        generateWaveformAnalysis (nodeData->rawBuffer, nodeData->sampleRate,
                                  nodeData->waveformPeaks, nodeData->waveformTexture,
                                  nodeData->waveformLowBand, nodeData->waveformMidBand, nodeData->waveformHighBand);
        nodeData->rootNote = estimateRootNote (nodeData->rawBuffer, nodeData->sampleRate, nodeData->name);
        nodeMap[nodeId] = nodeData;
        activeNodeId = nodeId;
        updateSamplerSoundForNode (nodeId);
    }
    return true;
}

bool SamplerAudioProcessor::duplicateNode (const juce::String& parentNodeId, const juce::String& newNodeId, float mutationRate, int mutationType)
{
    const juce::ScopedLock sl (audioLock);
    auto it = nodeMap.find (parentNodeId);
    if (it == nodeMap.end() || it->second == nullptr)
        return false;

    auto parentData = it->second;
    auto newAudioData = std::make_shared<NodeAudioData> (*parentData);
    newAudioData->id = newNodeId;

    // Apply Biological Sound Mutation if mutationRate > 0.001f
    if (mutationRate > 0.001f && newAudioData->rawBuffer.getNumSamples() > 64)
    {
        applyAudioMutation (newAudioData->rawBuffer, newAudioData->sampleRate, mutationRate, mutationType, (float) newAudioData->visualSeed);
        generateWaveformAnalysis (newAudioData->rawBuffer, newAudioData->sampleRate,
                                  newAudioData->waveformPeaks, newAudioData->waveformTexture,
                                  newAudioData->waveformLowBand, newAudioData->waveformMidBand, newAudioData->waveformHighBand);
    }

    nodeMap[newNodeId] = newAudioData;
    activeNodeId = newNodeId;
    updateSamplerSoundForNode (newNodeId);
    return true;
}

bool SamplerAudioProcessor::createChopNode (const juce::String& parentNodeId, const juce::String& newNodeId, float chopStartRatio, float chopEndRatio)
{
    const juce::ScopedLock sl (audioLock);
    auto it = nodeMap.find (parentNodeId);
    if (it == nodeMap.end() || it->second == nullptr)
        return false;

    auto parentData = it->second;
    const int parentTotalSamples = parentData->rawBuffer.getNumSamples();
    const int parentChannels = parentData->rawBuffer.getNumChannels();

    if (parentTotalSamples < 16 || parentChannels == 0)
        return false;

    float sFrac = juce::jlimit (0.0f, 0.9999f, chopStartRatio);
    float eFrac = juce::jlimit (sFrac + 0.0001f, 1.0f, chopEndRatio);

    int startSample = juce::jlimit (0, juce::jmax (0, parentTotalSamples - 1), (int) (parentTotalSamples * sFrac));
    int endSample   = juce::jlimit (startSample + 1, parentTotalSamples, (int) (parentTotalSamples * eFrac));
    int croppedLength = juce::jmax (2, endSample - startSample);

    auto newAudioData = std::make_shared<NodeAudioData>();
    newAudioData->id = newNodeId;
    newAudioData->name = parentData->name;
    newAudioData->sampleRate = parentData->sampleRate;
    newAudioData->rootNote = parentData->rootNote;
    newAudioData->rawBuffer.setSize (parentChannels, croppedLength);

    for (int ch = 0; ch < parentChannels; ++ch)
    {
        newAudioData->rawBuffer.clear (ch, 0, croppedLength);
        const int samplesToCopy = juce::jmin (croppedLength, parentTotalSamples - startSample);
        newAudioData->rawBuffer.copyFrom (ch, 0, parentData->rawBuffer, ch, startSample, samplesToCopy);
    }

    newAudioData->durationSeconds = (double) croppedLength / parentData->sampleRate;
    generateWaveformAnalysis (newAudioData->rawBuffer, newAudioData->sampleRate,
                              newAudioData->waveformPeaks, newAudioData->waveformTexture,
                              newAudioData->waveformLowBand, newAudioData->waveformMidBand, newAudioData->waveformHighBand);

    // Reset trim ratios to full cropped bounds (0.0 to 1.0)
    newAudioData->startRatio = 0.0f;
    newAudioData->endRatio = 1.0f;
    newAudioData->attackSecs = parentData->attackSecs;
    newAudioData->decaySecs = parentData->decaySecs;
    newAudioData->sustainLevel = parentData->sustainLevel;
    newAudioData->releaseSecs = parentData->releaseSecs;
    newAudioData->volumeDb = parentData->volumeDb;
    newAudioData->pan = parentData->pan;
    newAudioData->semitoneOffset = parentData->semitoneOffset;
    newAudioData->fineCents = parentData->fineCents;
    newAudioData->playbackMode = 2; // One-shot

    nodeMap[newNodeId] = newAudioData;
    activeNodeId = newNodeId;
    updateSamplerSoundForNode (newNodeId);
    return true;
}

void SamplerAudioProcessor::applyAudioMutation (juce::AudioBuffer<float>& buffer, double sampleRate, float mutationRate, int mutationType, float seed)
{
    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    if (numChannels == 0 || numSamples < 64 || mutationRate < 0.001f)
        return;

    const float rate = juce::jlimit (0.0f, 1.0f, mutationRate);

    int activeType = mutationType;
    if (activeType == 0)
    {
        juce::Random rng ((int) (seed * 1000.0f) + 7);
        activeType = 1 + rng.nextInt (7); // Exactly 1 random algorithm (1..7)
    }

    applySingleAudioMutation (buffer, sampleRate, rate, activeType, seed);
}

void SamplerAudioProcessor::applySingleAudioMutation (juce::AudioBuffer<float>& buffer, double sampleRate, float mutationRate, int activeType, float seed)
{
    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    if (numChannels == 0 || numSamples < 64) return;
    const float rate = juce::jlimit (0.0f, 1.0f, mutationRate);

    auto getSeedVal = [seed] (float offset) -> float {
        float val = std::sin (seed * 12.9898f + offset * 78.233f) * 43758.5453f;
        return val - std::floor (val);
    };

    switch (activeType)
    {
        case 1: // Waveform Warping (Non-linear drive, asymmetric bias & phase warp)
        {
            float warpDrive = 1.0f + rate * (2.0f + getSeedVal(1.0f) * 4.0f);
            float phaseShift = getSeedVal(2.0f) * juce::MathConstants<float>::twoPi;
            float asymmetry = (getSeedVal(3.0f) - 0.5f) * rate * 0.5f;

            for (int ch = 0; ch < numChannels; ++ch)
            {
                float* data = buffer.getWritePointer (ch);
                for (int i = 0; i < numSamples; ++i)
                {
                    float x = data[i] + asymmetry;
                    float warped = std::tanh (x * warpDrive) + 0.25f * rate * std::sin (x * juce::MathConstants<float>::pi * warpDrive + phaseShift);
                    data[i] = juce::jlimit (-1.0f, 1.0f, warped - asymmetry * 0.5f);
                }
            }
            break;
        }

        case 2: // Waveform Folding (Sine & Chebyshev Wavefolding)
        {
            float foldDrive = 1.0f + rate * (2.0f + getSeedVal(4.0f) * 6.0f);
            float foldBias = (getSeedVal(5.0f) - 0.5f) * rate * 0.3f;
            float harmonicFactor = 0.5f + getSeedVal(6.0f) * 1.5f;

            for (int ch = 0; ch < numChannels; ++ch)
            {
                float* data = buffer.getWritePointer (ch);
                for (int i = 0; i < numSamples; ++i)
                {
                    float x = (data[i] + foldBias) * foldDrive;
                    float folded = std::sin (x * juce::MathConstants<float>::pi * harmonicFactor);
                    data[i] = juce::jlimit (-1.0f, 1.0f, folded);
                }
            }
            break;
        }

        case 3: // Modern Granular Engine (Grain Size Continuum: 5ms to 400ms+)
        {
            juce::AudioBuffer<float> sourceBuffer (buffer);
            buffer.clear();

            // Stage mapping driven by rate and seed:
            // 5–20 ms: Digital sand, glitch, metallic noise
            // 20–60 ms: Granular texture, particle sound
            // 60–150 ms: Cinematic fog, organic layer
            // 150–400 ms: Fragmented echo, ghost copies
            // 400 ms+: Time collage & ambient repeats
            float seedOffset = (getSeedVal(7.0f) - 0.5f) * 0.15f;
            float effectiveStageRate = juce::jlimit (0.0f, 1.0f, rate + seedOffset);
            float grainSizeMs = 5.0f;

            if (effectiveStageRate < 0.20f) {
                float t = effectiveStageRate / 0.20f;
                grainSizeMs = 5.0f + t * 15.0f; // 5 - 20 ms
            } else if (effectiveStageRate < 0.40f) {
                float t = (effectiveStageRate - 0.20f) / 0.20f;
                grainSizeMs = 20.0f + t * 40.0f; // 20 - 60 ms
            } else if (effectiveStageRate < 0.60f) {
                float t = (effectiveStageRate - 0.40f) / 0.20f;
                grainSizeMs = 60.0f + t * 90.0f; // 60 - 150 ms
            } else if (effectiveStageRate < 0.80f) {
                float t = (effectiveStageRate - 0.60f) / 0.20f;
                grainSizeMs = 150.0f + t * 250.0f; // 150 - 400 ms
            } else {
                float t = (effectiveStageRate - 0.80f) / 0.20f;
                grainSizeMs = 400.0f + t * 450.0f; // 400 - 850 ms
            }

            int grainLengthSamples = (int) juce::jlimit (128.0, sampleRate * 0.85, sampleRate * (grainSizeMs / 1000.0f));

            std::vector<float> hannWindow ((size_t) grainLengthSamples);
            for (int k = 0; k < grainLengthSamples; ++k)
            {
                hannWindow[(size_t) k] = 0.5f * (1.0f - std::cos (juce::MathConstants<float>::twoPi * (float) k / (float) grainLengthSamples));
            }

            float density = 2.0f + rate * 10.0f;
            int numGrains = (int) ((float) numSamples / (float) grainLengthSamples * density);
            numGrains = std::max (2, std::min (512, numGrains));

            juce::Random rng ((int) (seed * 10000.0f) + 42);

            for (int g = 0; g < numGrains; ++g)
            {
                int grainStartDst = rng.nextInt (std::max (1, numSamples - grainLengthSamples));
                int grainStartSrc = rng.nextInt (std::max (1, numSamples - grainLengthSamples));

                float pitchRatio = 1.0f;
                if (grainSizeMs < 20.0f) {
                    pitchRatio = 0.5f + rng.nextFloat() * 1.5f;
                } else if (grainSizeMs < 60.0f) {
                    float pitchChoices[] = { 0.75f, 1.0f, 1.25f, 1.5f };
                    pitchRatio = pitchChoices[rng.nextInt (4)];
                } else if (grainSizeMs < 150.0f) {
                    float pitchChoices[] = { 0.5f, 1.0f, 1.5f, 2.0f };
                    pitchRatio = pitchChoices[rng.nextInt (4)];
                } else {
                    float pitchChoices[] = { 0.5f, 1.0f, 1.0f, 2.0f };
                    pitchRatio = pitchChoices[rng.nextInt (4)];
                }

                bool reverseGrain = (grainSizeMs >= 150.0f) ? (rng.nextFloat() < (rate * 0.5f)) : (rng.nextFloat() < 0.15f);
                float grainPan = rng.nextFloat();

                float leftGain = std::cos (grainPan * juce::MathConstants<float>::halfPi);
                float rightGain = std::sin (grainPan * juce::MathConstants<float>::halfPi);

                for (int i = 0; i < grainLengthSamples; ++i)
                {
                    int dstIndex = grainStartDst + i;
                    if (dstIndex >= numSamples) break;

                    float srcPosIndex = (float) (reverseGrain ? (grainLengthSamples - 1 - i) : i) * pitchRatio;
                    int srcIndex = grainStartSrc + (int) srcPosIndex;
                    if (srcIndex >= numSamples) srcIndex = srcIndex % numSamples;

                    float win = hannWindow[(size_t) i];

                    for (int ch = 0; ch < numChannels; ++ch)
                    {
                        float channelGain = (numChannels == 1) ? 1.0f : (ch == 0 ? leftGain : rightGain);
                        float sampleVal = sourceBuffer.getSample (ch % sourceBuffer.getNumChannels(), srcIndex);
                        buffer.addSample (ch, dstIndex, sampleVal * win * channelGain * 0.50f);
                    }
                }
            }

            float maxPeak = buffer.getMagnitude (0, numSamples);
            if (maxPeak > 0.001f)
            {
                buffer.applyGain (0.92f / maxPeak);
            }
            break;
        }

        case 4: // Spectral Blur (Phase Diffusion & Allpass Smearing)
        {
            float delayMs = 5.0f + getSeedVal(8.0f) * 25.0f + rate * 30.0f;
            int delayLen = (int) juce::jlimit (10.0, sampleRate * 0.08, sampleRate * (delayMs / 1000.0f));
            float feedback = 0.3f + rate * 0.55f;

            for (int ch = 0; ch < numChannels; ++ch)
            {
                float* data = buffer.getWritePointer (ch);
                std::vector<float> delayBuf ((size_t) delayLen, 0.0f);
                int dPos = 0;

                for (int i = 0; i < numSamples; ++i)
                {
                    float in = data[i];
                    float dVal = delayBuf[(size_t) dPos];
                    float v = in - feedback * dVal;
                    float out = dVal + feedback * v;
                    delayBuf[(size_t) dPos] = v;
                    dPos = (dPos + 1) % delayLen;
                    data[i] = juce::jlimit (-1.0f, 1.0f, out);
                }
            }
            break;
        }

        case 5: // Sinusoidal Reconstruction (Harmonic envelope resynthesis)
        {
            double baseFreq = 80.0 + getSeedVal(9.0f) * 350.0 + rate * 400.0;
            double phaseInc = (juce::MathConstants<double>::twoPi * baseFreq) / sampleRate;

            for (int ch = 0; ch < numChannels; ++ch)
            {
                float* data = buffer.getWritePointer (ch);
                double phase = getSeedVal(10.0f + ch) * juce::MathConstants<double>::twoPi;

                for (int i = 0; i < numSamples; ++i)
                {
                    float orig = data[i];
                    float envelope = std::abs (orig);
                    float fmMod = std::sin ((float) phase * 2.0f) * rate * (1.0f + getSeedVal(11.0f) * 3.0f);
                    float synth = std::sin ((float) phase + fmMod);

                    data[i] = juce::jmap (rate * 0.75f, orig, synth * envelope * 1.15f);
                    phase += phaseInc;
                }
            }
            break;
        }

        case 6: // Autocorrelation Drone (Sustained harmonic loop extension)
        {
            float pitchHz = 60.0f + getSeedVal(12.0f) * 240.0f + (1.0f - rate) * 200.0f;
            int cycleLen = (int) juce::jlimit (64.0, sampleRate * 0.04, sampleRate / (double) pitchHz);
            juce::AudioBuffer<float> temp (buffer);

            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float* rData = temp.getReadPointer (ch);
                float* wData = buffer.getWritePointer (ch);

                int startOffset = numSamples / 4;
                for (int i = 0; i < numSamples; ++i)
                {
                    int cIdx = startOffset + (i % cycleLen);
                    wData[i] = juce::jmap (rate * 0.85f, rData[i], rData[cIdx]);
                }
            }
            break;
        }

        case 7: // Waveform Corruption (Bitcrush & Sample-and-Hold Downsampling)
        {
            float step = std::pow (2.0f, 1.0f + rate * (4.0f + getSeedVal(13.0f) * 4.0f));
            int holdSamples = (int) (1.0f + rate * (4.0f + getSeedVal(14.0f) * 28.0f));
            juce::Random rng ((int) (seed * 7777.0f) + 13);

            for (int ch = 0; ch < numChannels; ++ch)
            {
                float* data = buffer.getWritePointer (ch);
                float heldVal = 0.0f;

                for (int i = 0; i < numSamples; ++i)
                {
                    if (i % holdSamples == 0)
                    {
                        heldVal = std::round (data[i] * step) / step;
                        if (rng.nextFloat() < (rate * 0.04f)) heldVal = 0.0f;
                    }
                    data[i] = heldVal;
                }
            }
            break;
        }

        default:
            break;
    }
}

bool SamplerAudioProcessor::removeNode (const juce::String& nodeId)
{
    const juce::ScopedLock sl (audioLock);
    auto it = nodeMap.find (nodeId);
    if (it == nodeMap.end())
        return false;

    // Detach all voices playing this node to prevent dangling pointer crashes on audio thread!
    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto* voice = dynamic_cast<CustomSamplerVoice*> (synth.getVoice (i)))
        {
            if (voice->getPlayingNodeId() == nodeId)
                voice->detachSound();
        }
    }

    // Remove only target sound for nodeId from synth (preserve all other pads!)
    for (int i = synth.getNumSounds() - 1; i >= 0; --i)
    {
        if (auto* sound = dynamic_cast<CustomSamplerSound*> (synth.getSound (i).get()))
        {
            if (sound->nodeId == nodeId)
            {
                synth.removeSound (i);
            }
        }
    }

    nodeMap.erase (it);

    if (activeNodeId == nodeId)
        activeNodeId = nodeMap.empty() ? juce::String() : nodeMap.begin()->first;

    return true;
}

void SamplerAudioProcessor::selectActiveNode (const juce::String& nodeId)
{
    const juce::ScopedLock sl (audioLock);
    if (nodeMap.find (nodeId) != nodeMap.end())
    {
        activeNodeId = nodeId;
    }
}

static inline int getMidiNoteForNodeId (const juce::String& id)
{
    return 36 + (std::abs (id.hashCode()) % 80);
}

void SamplerAudioProcessor::updateSamplerSoundForNode (const juce::String& nodeId)
{
    auto it = nodeMap.find (nodeId);
    if (it == nodeMap.end() || it->second == nullptr)
        return;

    auto data = it->second;
    int totalSamples = data->rawBuffer.getNumSamples();
    if (totalSamples == 0)
        return;

    float sFrac = juce::jlimit (0.0f, 0.9999f, data->startRatio);
    float eFrac = juce::jlimit (sFrac + 0.0001f, 1.0f, data->endRatio);

    int startSample = juce::jlimit (0, juce::jmax (0, totalSamples - 1), (int) (totalSamples * sFrac));
    int endSample   = juce::jlimit (startSample + 1, totalSamples, (int) (totalSamples * eFrac));
    // Never ask AudioBuffer::copyFrom() for samples past the source buffer.
    // Very narrow trim ranges otherwise produced invalid sampler buffers.
    int lengthSamples = juce::jmax (2, endSample - startSample);

    data->processedBuffer.setSize (data->rawBuffer.getNumChannels(), lengthSamples, false, false, true);
    data->processedBuffer.clear();
    const int samplesToCopy = juce::jmin (lengthSamples, totalSamples - startSample);

    for (int ch = 0; ch < data->rawBuffer.getNumChannels(); ++ch)
    {
        data->processedBuffer.copyFrom (ch, 0, data->rawBuffer, ch, startSample, samplesToCopy);
        if (data->isReversed)
        {
            float* channelData = data->processedBuffer.getWritePointer (ch);
            std::reverse (channelData, channelData + lengthSamples);
        }
    }

    // Anti-click equal-power micro-fade-in (3ms) and fade-out (3ms) at buffer boundaries
    int fadeSamples = std::min ((int) (data->sampleRate * 0.003), lengthSamples / 4);
    if (fadeSamples > 0)
    {
        for (int ch = 0; ch < data->processedBuffer.getNumChannels(); ++ch)
        {
            float* channelData = data->processedBuffer.getWritePointer (ch);
            for (int i = 0; i < fadeSamples; ++i)
            {
                const float t = fadeSamples > 1 ? (float) i / (float) (fadeSamples - 1) : 1.0f;
                const float fadeInRatio = 0.5f * (1.0f - std::cos (juce::MathConstants<float>::pi * t));
                const float fadeOutRatio = 0.5f * (1.0f + std::cos (juce::MathConstants<float>::pi * t));

                // The final sample must actually reach zero. The previous
                // reverse-indexed fade left the last sample at full gain,
                // creating a discontinuity at a trim/chop boundary.
                channelData[i] *= fadeInRatio;
                channelData[lengthSamples - fadeSamples + i] *= fadeOutRatio;
            }
        }
    }

    // Detach voices playing this node before replacing sound
    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto* voice = dynamic_cast<CustomSamplerVoice*> (synth.getVoice (i)))
        {
            if (voice->getPlayingNodeId() == nodeId)
                voice->detachSound();
        }
    }

    // Remove existing sound for this specific nodeId only (preserve all other pads!)
    for (int i = synth.getNumSounds() - 1; i >= 0; --i)
    {
        if (auto* sound = dynamic_cast<CustomSamplerSound*> (synth.getSound (i).get()))
        {
            if (sound->nodeId == nodeId)
            {
                synth.removeSound (i);
            }
        }
    }

    int targetMidiNote = getMidiNoteForNodeId (nodeId);
    int effectiveRootNote = juce::jlimit (0, 127, data->rootNote + pitchTuneSemitones);
    const float trimRange = juce::jmax (0.0001f, eFrac - sFrac);
    float loopStartInTrim = (data->loopStartRatio - sFrac) / trimRange;
    float loopEndInTrim = (data->loopEndRatio - sFrac) / trimRange;
    if (data->isReversed)
    {
        const float reversedStart = 1.0f - loopEndInTrim;
        loopEndInTrim = 1.0f - loopStartInTrim;
        loopStartInTrim = reversedStart;
    }
    loopStartInTrim = juce::jlimit (0.0f, 0.9999f, loopStartInTrim);
    loopEndInTrim = juce::jlimit (loopStartInTrim + 0.0001f, 1.0f, loopEndInTrim);
    const int loopStartSample = juce::jlimit (0, lengthSamples - 2, (int) std::floor (loopStartInTrim * lengthSamples));
    const int loopEndSample = juce::jlimit (loopStartSample + 1, lengthSamples, (int) std::ceil (loopEndInTrim * lengthSamples));

    synth.addSound (new CustomSamplerSound (nodeId,
                                             data->processedBuffer,
                                             data->sampleRate,
                                             targetMidiNote,
                                             effectiveRootNote,
                                             data->attackSecs,
                                             data->decaySecs,
                                             data->sustainLevel,
                                             data->releaseSecs,
                                             juce::Decibels::decibelsToGain (data->volumeDb),
                                             data->pan,
                                             data->semitoneOffset,
                                             data->fineCents,
                                             data->isLooping,
                                             data->playbackMode == 1,
                                             data->isPingPong,
                                             loopStartSample,
                                             loopEndSample));

    updateLoopSettingsForNode (nodeId);
}

void SamplerAudioProcessor::updateLoopSettingsForNode (const juce::String& nodeId)
{
    auto it = nodeMap.find (nodeId);
    if (it == nodeMap.end() || it->second == nullptr)
        return;

    auto data = it->second;
    const int lengthSamples = data->processedBuffer.getNumSamples();
    if (lengthSamples < 2)
        return;

    const float trimRange = juce::jmax (0.0001f, data->endRatio - data->startRatio);
    float loopStart = (data->loopStartRatio - data->startRatio) / trimRange;
    float loopEnd = (data->loopEndRatio - data->startRatio) / trimRange;
    if (data->isReversed)
    {
        const float reversedStart = 1.0f - loopEnd;
        loopEnd = 1.0f - loopStart;
        loopStart = reversedStart;
    }
    loopStart = juce::jlimit (0.0f, 0.9999f, loopStart);
    loopEnd = juce::jlimit (loopStart + 0.0001f, 1.0f, loopEnd);
    const int startSample = juce::jlimit (0, lengthSamples - 2, (int) std::floor (loopStart * lengthSamples));
    const int endSample = juce::jlimit (startSample + 1, lengthSamples, (int) std::ceil (loopEnd * lengthSamples));

    for (int i = 0; i < synth.getNumSounds(); ++i)
        if (auto* sound = dynamic_cast<CustomSamplerSound*> (synth.getSound (i).get()))
            if (sound->nodeId == nodeId)
            {
                sound->isLooping = data->isLooping;
                sound->isOneShot = data->playbackMode == 1;
                sound->isPingPong = data->isPingPong;
                sound->loopStartSample = startSample;
                sound->loopEndSample = endSample;
                sound->attackSecs = data->attackSecs;
                sound->decaySecs = data->decaySecs;
                sound->sustainLevel = data->sustainLevel;
                sound->releaseSecs = data->releaseSecs;
                sound->volumeGain = juce::Decibels::decibelsToGain (data->volumeDb);
                sound->pan = data->pan;
                sound->semitoneOffset = data->semitoneOffset;
                sound->fineCents = data->fineCents;
            }

    const float gain = juce::Decibels::decibelsToGain (data->volumeDb);
    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* voice = dynamic_cast<CustomSamplerVoice*> (synth.getVoice (i)))
            if (voice->getPlayingNodeId() == nodeId)
                voice->updatePerformanceSettings (gain, data->pan, data->semitoneOffset, data->fineCents);
}

void SamplerAudioProcessor::updatePerformanceSettingsForNode (const juce::String& nodeId)
{
    auto it = nodeMap.find (nodeId);
    if (it == nodeMap.end() || it->second == nullptr)
        return;
    auto data = it->second;
    const float gain = juce::Decibels::decibelsToGain (data->volumeDb);

    for (int i = 0; i < synth.getNumSounds(); ++i)
        if (auto* sound = dynamic_cast<CustomSamplerSound*> (synth.getSound (i).get()))
            if (sound->nodeId == nodeId)
            {
                sound->volumeGain = gain;
                sound->pan = data->pan;
                sound->semitoneOffset = data->semitoneOffset;
                sound->fineCents = data->fineCents;
            }

    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* voice = dynamic_cast<CustomSamplerVoice*> (synth.getVoice (i)))
            if (voice->getPlayingNodeId() == nodeId)
                voice->updatePerformanceSettings (gain, data->pan, data->semitoneOffset, data->fineCents);
}

void SamplerAudioProcessor::triggerNoteOn (const juce::String& nodeId, int midiNoteNumber, float velocity)
{
    const juce::ScopedLock sl (audioLock);
    if (nodeMap.find (nodeId) == nodeMap.end())
        return;

    activeNodeId = nodeId;

    // Only create/update the sound if it doesn't already exist in the synth.
    // Calling updateSamplerSoundForNode every time kills all active voices for this node!
    CustomSamplerSound* targetSound = nullptr;
    for (int i = 0; i < synth.getNumSounds(); ++i)
    {
        if (auto* sound = dynamic_cast<CustomSamplerSound*> (synth.getSound (i).get()))
        {
            if (sound->nodeId == nodeId)
            {
                targetSound = sound;
                break;
            }
        }
    }

    if (targetSound == nullptr)
    {
        updateSamplerSoundForNode (nodeId);

        // Re-find the newly created sound
        for (int i = 0; i < synth.getNumSounds(); ++i)
        {
            if (auto* sound = dynamic_cast<CustomSamplerSound*> (synth.getSound (i).get()))
            {
                if (sound->nodeId == nodeId)
                {
                    targetSound = sound;
                    break;
                }
            }
        }
    }

    if (targetSound != nullptr)
    {
        // Find a free voice (true polyphony - never steal from same nodeId)
        CustomSamplerVoice* targetVoice = nullptr;
        for (int i = 0; i < synth.getNumVoices(); ++i)
        {
            if (auto* v = dynamic_cast<CustomSamplerVoice*> (synth.getVoice (i)))
            {
                if (! v->isVoiceActive())
                {
                    targetVoice = v;
                    break;
                }
            }
        }

        // Voice stealing: only steal the oldest non-matching voice as last resort
        if (targetVoice == nullptr)
        {
            uint64_t oldestSeq = UINT64_MAX;
            for (int i = 0; i < synth.getNumVoices(); ++i)
            {
                if (auto* v = dynamic_cast<CustomSamplerVoice*> (synth.getVoice (i)))
                {
                    if (v->getStartSequence() < oldestSeq)
                    {
                        oldestSeq = v->getStartSequence();
                        targetVoice = v;
                    }
                }
            }
        }

        if (targetVoice != nullptr)
        {
            int noteToPlay = (midiNoteNumber > 0) ? midiNoteNumber : targetSound->rootNote;
            // Use Synthesiser::startVoice so JUCE records the note/sound as
            // active. Calling the voice directly leaves isVoiceActive() false,
            // causing every subsequent note to reuse the same voice.
            synth.startVoice (targetVoice, targetSound, 1, noteToPlay, velocity);
        }
    }
}

void SamplerAudioProcessor::triggerNoteOff (const juce::String& nodeId, int midiNoteNumber)
{
    const juce::ScopedLock sl (audioLock);
    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto* voice = dynamic_cast<CustomSamplerVoice*> (synth.getVoice (i)))
        {
            if (voice->getPlayingNodeId() == nodeId && voice->isVoiceActive())
            {
                int voiceNote = voice->getPlayingMidiNote();
                if (midiNoteNumber <= 0 || voiceNote == midiNoteNumber)
                {
                    voice->stopNote (0.0f, true);
                }
            }
        }
    }
}

void SamplerAudioProcessor::setSequencerState (const juce::String& json)
{
    const auto parsed = juce::JSON::parse (json);
    if (! parsed.isObject())
        return;

    NativeSequence next;
    next.nodeId = parsed.getProperty ("nodeId", juce::var()).toString();
    if (next.nodeId.isEmpty() && activeNodeId.isNotEmpty())
        next.nodeId = activeNodeId;
    next.bpm = juce::jlimit (20.0, 400.0, (double) parsed.getProperty ("bpm", 120.0));
    if (auto* events = parsed.getProperty ("events", juce::var()).getArray())
    {
        for (const auto& value : *events)
        {
            const int unit = juce::jlimit (0, 31, (int) value.getProperty ("unit", 0));
            auto& event = next.events[(size_t) unit];
            const float rawStart = (float) value.getProperty ("start", 0.0);
            const float rawEnd = (float) value.getProperty ("end", 0.0);
            event.active = rawEnd > rawStart + 0.000001f;
            event.startRatio = juce::jlimit (0.0f, 0.99999f, rawStart);
            event.endRatio = event.active ? juce::jlimit (event.startRatio + 0.00001f, 1.0f, rawEnd) : event.startRatio;
            const auto rack = value.getProperty ("rack", juce::var()).toString();
            event.rack = rack == "circle" ? 1 : rack == "triangle" ? 2 : rack == "square" ? 3 : 0;
            event.displayStep = juce::jlimit (0, 15, (int) value.getProperty ("step", unit / 2));
            event.displayHalf = juce::jlimit (0, 1, (int) value.getProperty ("half", 0));
            const auto slot = value.getProperty ("slot", juce::var()).toString();
            event.slot = slot == "A" ? 'A' : slot == "B" ? 'B' : slot == "C" ? 'C' : 0;
            event.hold = static_cast<bool> (value.getProperty ("hold", false));
            event.stepGain = juce::jlimit (0.0f, 1.0f, (float) value.getProperty ("gain", 0.7));
            event.stepPitch = juce::jlimit (-12.0f, 12.0f, (float) value.getProperty ("pitch", 0.0));
            event.stepPan = juce::jlimit (-1.0f, 1.0f, (float) value.getProperty ("pan", 0.0));
        }
    }

    if (auto* memEventsArr = parsed.getProperty ("sliceMemoryEvents", juce::var()).getArray())
    {
        for (int m = 0; m < juce::jmin (4, memEventsArr->size()); ++m)
        {
            if (auto* events = (*memEventsArr)[m].getArray())
            {
                auto& memSeq = memorySequences[m];
                memSeq.nodeId = next.nodeId;
                memSeq.bpm = next.bpm;
                for (const auto& value : *events)
                {
                    const int unit = juce::jlimit (0, 31, (int) value.getProperty ("unit", 0));
                    auto& event = memSeq.events[(size_t) unit];
                    const float rawStart = (float) value.getProperty ("start", 0.0);
                    const float rawEnd = (float) value.getProperty ("end", 0.0);
                    event.active = rawEnd > rawStart + 0.000001f;
                    event.startRatio = juce::jlimit (0.0f, 0.99999f, rawStart);
                    event.endRatio = event.active ? juce::jlimit (event.startRatio + 0.00001f, 1.0f, rawEnd) : event.startRatio;
                    const auto rack = value.getProperty ("rack", juce::var()).toString();
                    event.rack = rack == "circle" ? 1 : rack == "triangle" ? 2 : rack == "square" ? 3 : 0;
                    event.displayStep = juce::jlimit (0, 15, (int) value.getProperty ("step", unit / 2));
                    event.displayHalf = juce::jlimit (0, 1, (int) value.getProperty ("half", 0));
                    const auto slot = value.getProperty ("slot", juce::var()).toString();
                    event.slot = slot == "A" ? 'A' : slot == "B" ? 'B' : slot == "C" ? 'C' : 0;
                    event.hold = static_cast<bool> (value.getProperty ("hold", false));
                    event.stepGain = juce::jlimit (0.0f, 1.0f, (float) value.getProperty ("gain", 0.7));
                    event.stepPitch = juce::jlimit (-12.0f, 12.0f, (float) value.getProperty ("pitch", 0.0));
                    event.stepPan = juce::jlimit (-1.0f, 1.0f, (float) value.getProperty ("pan", 0.0));
                }
            }
        }
    }

    if (const auto fxRacksVar = parsed.getProperty ("fxRacks", juce::var()); fxRacksVar.isObject())
    {
        static const char* rNames[3] { "circle", "triangle", "square" };
        for (int r = 0; r < 3; ++r)
        {
            const auto rackObj = fxRacksVar.getProperty (rNames[r], juce::var());
            if (rackObj.isObject())
            {
                if (auto* ordArr = rackObj.getProperty ("fxOrder", juce::var()).getArray())
                    setRackFxOrder (rNames[r], *ordArr);
            }
        }
    }

    {
        const std::lock_guard<std::mutex> lock (sequencerStateMutex);
        next.generation = pendingNativeSequence.generation + 1;
        pendingNativeSequence = next;
        sequencerProjectJson = json;
        pendingNativeGeneration.store (next.generation, std::memory_order_release);
    }
}

void SamplerAudioProcessor::setRackFxOrder (const juce::String& rackName, const juce::Array<juce::var>& moduleNames)
{
    int rackIdx = -1;
    if (rackName == "circle") rackIdx = 0;
    else if (rackName == "triangle") rackIdx = 1;
    else if (rackName == "square") rackIdx = 2;
    if (rackIdx < 0) return;

    std::array<uint8_t, 7> order {};
    bool seen[7] {};
    int writePos = 0;
    for (const auto& item : moduleNames)
    {
        const auto name = item.toString();
        int id = -1;
        if (name == "distort") id = FxDistort;
        else if (name == "delay") id = FxDelay;
        else if (name == "autoPan") id = FxAutoPan;
        else if (name == "reverse") id = FxReverse;
        else if (name == "tapeStop") id = FxTapeStop;
        else if (name == "filter") id = FxFilter;
        else if (name == "reverb") id = FxReverb;
        if (id >= 0 && id < 7 && ! seen[id] && writePos < 7)
        {
            seen[id] = true;
            order[(size_t) writePos++] = (uint8_t) id;
        }
    }
    for (int id = 0; id < 7 && writePos < 7; ++id)
    {
        if (! seen[id])
            order[(size_t) writePos++] = (uint8_t) id;
    }
    rackFxOrderPacked[(size_t) rackIdx].store (packFxOrder (order), std::memory_order_release);
}

void SamplerAudioProcessor::setSequencerPlaying (bool shouldPlay, double bpm)
{
    standaloneSequencerBpm.store (juce::jlimit (20.0, 400.0, bpm), std::memory_order_release);
    standaloneSequencerPlaying.store (shouldPlay, std::memory_order_release);
}

void SamplerAudioProcessor::editorClosing()
{
    standaloneSequencerPlaying.store (false, std::memory_order_release);
    stopSlicePreview();
    nativeWasRunning = false;
}

juce::String SamplerAudioProcessor::getSequencerState() const
{
    const std::lock_guard<std::mutex> lock (sequencerStateMutex);
    return sequencerProjectJson;
}

void SamplerAudioProcessor::setAutomatableFxParameter (const juce::String& parameterId, float normalisedValue)
{
    if (auto* parameter = apvts.getParameter (parameterId))
    {
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, normalisedValue));
        parameter->endChangeGesture();
    }
}

juce::var SamplerAudioProcessor::getAutomatableFxState()
{
    juce::DynamicObject::Ptr result = new juce::DynamicObject();
    const juce::StringArray racks { "circle", "triangle", "square" };
    const juce::StringArray names {
        "distortOn", "distortAmount", "distortTone", "distortTypeV2",
        "delayOn", "delayAmount", "delayFeedback", "delayFilter", "delayPingPong", "delayTimeV2",
        "autoPanOn", "autoPanSpread", "autoPanShape", "autoPanRate",
        "reverseOn", "reverseLength",
        "tapeStopOn", "tapeStopSpeed",
        "filterOn", "filterAmount", "filterResonance", "filterType", "filterSlope",
        "reverbOn", "reverbMix", "reverbDecay", "reverbTone", "reverbSize"
    };
    for (const auto& rack : racks)
        for (const auto& name : names)
            if (auto* parameter = apvts.getParameter (rack + "_" + name))
                result->setProperty (rack + "_" + name, parameter->getValue());
    if (auto* parameter = apvts.getParameter ("outputGain"))
        result->setProperty ("outputGain", parameter->getValue());
    return juce::var (result.get());
}

void SamplerAudioProcessor::applyPendingNativeSequence()
{
    const auto wanted = pendingNativeGeneration.load (std::memory_order_acquire);
    if (wanted == appliedNativeGeneration)
        return;
    std::unique_lock<std::mutex> lock (sequencerStateMutex, std::try_to_lock);
    if (! lock.owns_lock())
        return;
    activeNativeSequence = pendingNativeSequence;
    appliedNativeGeneration = activeNativeSequence.generation;
}

SamplerAudioProcessor::PreviewEffects SamplerAudioProcessor::effectsForNativeEvent (const NativeStepEvent& event, double bpm) const
{
    PreviewEffects effects;
    if (event.rack <= 0 || event.rack > 3)
        return effects;
    const auto& rp = rackParamPtrs[(size_t) (event.rack - 1)];
    const auto raw = [] (std::atomic<float>* ptr, float fallback) -> float
    {
        return ptr != nullptr ? ptr->load (std::memory_order_relaxed) : fallback;
    };
    const bool distortOn = raw (rp.distortOn, 1.0f) >= 0.5f;
    effects.distortAmount = distortOn ? raw (rp.distortAmount, 0.0f) : 0.0f;
    effects.distortTone = raw (rp.distortTone, 0.5f);
    effects.distortTypeV2 = juce::jlimit (0, 4, juce::roundToInt (raw (rp.distortTypeV2, 0.0f)));

    const bool delayOn = raw (rp.delayOn, 1.0f) >= 0.5f;
    effects.delayAmount = delayOn ? raw (rp.delayAmount, 0.0f) : 0.0f;
    effects.delayFeedback = raw (rp.delayFeedback, 0.28f);
    effects.delayFilter = raw (rp.delayFilter, 0.5f);
    effects.delayPingPong = raw (rp.delayPingPong, 0.0f) >= 0.5f;
    const int delayChoiceV2 = juce::jlimit (0, 8, juce::roundToInt (raw (rp.delayTimeV2, 5.0f)));
    static const double delayBeatsV2[] { 0.125, 0.1666667, 0.25, 0.3333333, 0.375, 0.5, 0.75, 1.0, 2.0 };
    effects.delayTimeMs = (float) (60000.0 / juce::jlimit (20.0, 400.0, bpm) * delayBeatsV2[delayChoiceV2]);

    const bool autoPanOn = raw (rp.autoPanOn, 1.0f) >= 0.5f;
    effects.autoPanAmount = autoPanOn ? raw (rp.autoPanSpread, 0.0f) : 0.0f;
    effects.autoPanShape = juce::jlimit (0, 3, juce::roundToInt (raw (rp.autoPanShape, 0.0f)));
    effects.autoPanRate = juce::jlimit (0, 4, juce::roundToInt (raw (rp.autoPanRate, 2.0f)));

    effects.reverseOn = raw (rp.reverseOn, 0.0f) >= 0.5f;
    effects.reverseLength = juce::roundToInt (raw (rp.reverseLength, 0.0f));

    effects.tapeStopOn = raw (rp.tapeStopOn, 0.0f) >= 0.5f;
    effects.tapeStopSpeed = raw (rp.tapeStopSpeed, 0.45f);

    const bool filterOn = raw (rp.filterOn, 1.0f) >= 0.5f;
    effects.filterAmount = filterOn ? raw (rp.filterAmount, 0.0f) : 0.0f;
    effects.filterResonance = raw (rp.filterResonance, 0.15f);
    effects.filterType = juce::jlimit (0, 3, juce::roundToInt (raw (rp.filterType, 0.0f)));
    effects.filterSlope = juce::jlimit (0, 1, juce::roundToInt (raw (rp.filterSlope, 0.0f)));

    effects.reverbOn = raw (rp.reverbOn, 0.0f) >= 0.5f;
    effects.reverbMix = effects.reverbOn ? raw (rp.reverbMix, 0.35f) : 0.0f;
    effects.reverbDecay = raw (rp.reverbDecay, 0.50f);
    effects.reverbTone = raw (rp.reverbTone, 0.55f);
    effects.reverbSize = juce::jlimit (0, 2, juce::roundToInt (raw (rp.reverbSize, 1.0f)));
    effects.fxOrder = unpackFxOrder (rackFxOrderPacked[(size_t) (event.rack - 1)].load (std::memory_order_acquire));
    return effects;
}

void SamplerAudioProcessor::fadeoutVoice (const RealtimeSliceVoice& voiceToFade, int fadeSamples)
{
    if (! voiceToFade.active || voiceToFade.source == nullptr)
        return;

    int slot = 0;
    int minRemaining = 10000000;
    for (int i = 0; i < maxFadingVoices; ++i)
    {
        if (! fadingVoices[i].active)
        {
            slot = i;
            break;
        }
        if (fadingVoices[i].fadeOutRemaining < minRemaining)
        {
            minRemaining = fadingVoices[i].fadeOutRemaining;
            slot = i;
        }
    }

    fadingVoices[slot] = voiceToFade;
    fadingVoices[slot].fadeOutTotal = juce::jmax (8, fadeSamples);
    fadingVoices[slot].fadeOutRemaining = fadingVoices[slot].fadeOutTotal;
}

void SamplerAudioProcessor::triggerNativeEvent (int halfStep)
{
    if (halfStep == 0)
    {
        const int queued = queuedMemorySlot.exchange (-1, std::memory_order_acq_rel);
        if (queued >= 0 && queued < 4 && memorySequences[queued].events[0].active)
            activeNativeSequence = memorySequences[queued];
    }

    const auto& event = activeNativeSequence.events[(size_t) juce::jlimit (0, 31, halfStep)];
    nativeVisibleStep.store (event.displayStep, std::memory_order_release);
    nativeVisibleHalf.store (event.displayHalf, std::memory_order_release);
    nativeVisibleRevision.fetch_add (1, std::memory_order_release);
    if (! event.active)
    {
        if (realtimeVoice.active)
        {
            fadeoutVoice (realtimeVoice, (int) std::round (getSampleRate() * 0.020));
            realtimeVoice.active = false;
        }
        return;
    }

    juce::String targetId = activeNativeSequence.nodeId;
    if (targetId.isEmpty() || nodeMap.find (targetId) == nodeMap.end())
        targetId = activeNodeId;

    const auto sourceIt = nodeMap.find (targetId);
    if (sourceIt == nodeMap.end() || sourceIt->second == nullptr || sourceIt->second->rawBuffer.getNumSamples() < 2)
        return;

    const float mappedGain = event.stepGain <= 0.001f
        ? 0.0f
        : std::pow (juce::jlimit (0.0f, 1.0f, event.stepGain) / 0.7f, 1.35f);
    const double mappedPitch = std::pow (2.0, (double) juce::jlimit (-12.0f, 12.0f, event.stepPitch) / 12.0);
    const float mappedPan = juce::jlimit (-1.0f, 1.0f, event.stepPan);

    // A hold step is the same physical playback stream with a new rack / mod state.
    if (event.hold && realtimeVoice.active && realtimeVoice.source == sourceIt->second)
    {
        realtimeVoice.rackIndex = event.rack;
        realtimeVoice.targetEffects = effectsForNativeEvent (event, activeNativeSequence.bpm);
        realtimeVoice.targetStepGain = mappedGain;
        realtimeVoice.targetStepPan = mappedPan;
        realtimeVoice.targetPitchRatio = mappedPitch;
        realtimeVoice.slot = event.slot;
        realtimeVoice.endPosition = juce::jmax (realtimeVoice.endPosition,
            (double) event.endRatio * realtimeVoice.source->rawBuffer.getNumSamples());
        if (realtimeVoice.targetEffects.delayAmount > 0.0001f)
        {
            delayTailEffects = realtimeVoice.targetEffects;
            delayTailRackIndex = event.rack;
            delayBusAwake = true;
            delaySilentSamples = 0;
        }
        if (realtimeVoice.targetEffects.reverbOn && realtimeVoice.targetEffects.reverbMix > 0.0001f)
        {
            reverbTailEffects = realtimeVoice.targetEffects;
            reverbTailRackIndex = event.rack;
            reverbBusAwake = true;
            reverbSilentSamples = 0;
        }
        return;
    }

    if (realtimeVoice.active)
        fadeoutVoice (realtimeVoice, (int) std::round (getSampleRate() * 0.012));

    realtimeVoice = {};
    realtimeVoice.source = sourceIt->second;
    realtimeVoice.nodeId = activeNativeSequence.nodeId;
    realtimeVoice.rackIndex = event.rack;
    realtimeVoice.effects = effectsForNativeEvent (event, activeNativeSequence.bpm);
    realtimeVoice.targetEffects = realtimeVoice.effects;
    realtimeVoice.stepGain = mappedGain;
    realtimeVoice.targetStepGain = mappedGain;
    realtimeVoice.stepPan = mappedPan;
    realtimeVoice.targetStepPan = mappedPan;
    realtimeVoice.pitchRatio = mappedPitch;
    realtimeVoice.targetPitchRatio = mappedPitch;
    realtimeVoice.slot = event.slot;
    const int total = realtimeVoice.source->rawBuffer.getNumSamples();
    realtimeVoice.startPosition = juce::jlimit (0.0, (double) total - 1.0, (double) event.startRatio * total);
    realtimeVoice.endPosition = juce::jlimit (realtimeVoice.startPosition + 1.0, (double) total, (double) event.endRatio * total);
    realtimeVoice.reversePivot = realtimeVoice.startPosition + (realtimeVoice.endPosition - realtimeVoice.startPosition) * 0.5;
    realtimeVoice.baseIncrement = realtimeVoice.source->sampleRate / juce::jmax (1.0, getSampleRate());
    if (realtimeVoice.effects.reverseOn)
        realtimeVoice.position = (realtimeVoice.effects.reverseLength == 1 ? realtimeVoice.reversePivot : realtimeVoice.endPosition) - 1.0;
    else
        realtimeVoice.position = realtimeVoice.startPosition;
    realtimeVoice.grainPhase = 0.5;
    realtimeVoice.grainPos[0] = realtimeVoice.position;
    realtimeVoice.grainPos[1] = realtimeVoice.position;
    realtimeVoice.active = true;

    if (realtimeVoice.effects.delayAmount > 0.0001f)
    {
        delayTailEffects = realtimeVoice.effects;
        delayTailRackIndex = event.rack;
        delayBusAwake = true;
        delaySilentSamples = 0;
    }
    if (realtimeVoice.effects.reverbOn && realtimeVoice.effects.reverbMix > 0.0001f)
    {
        reverbTailEffects = realtimeVoice.effects;
        reverbTailRackIndex = event.rack;
        reverbBusAwake = true;
        reverbSilentSamples = 0;
    }
}

static inline float cubicHermite4 (float y0, float y1, float y2, float y3, float frac)
{
    const float c0 = y1;
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * frac + c2) * frac + c1) * frac + c0;
}

static inline float shapeDistortV2 (float v, int type)
{
    switch (type)
    {
        case 0: // TANH
            return std::tanh (v);
        case 1: // ATAN
            return (2.0f / juce::MathConstants<float>::pi) * std::atan (v * juce::MathConstants<float>::halfPi);
        case 2: // HARD
            return juce::jlimit (-1.0f, 1.0f, v);
        case 3: // RECT (full-wave rectifier with soft ceiling)
            return std::tanh (std::abs (v));
        case 4: // FOLD (true West-Coast reflection wavefolder)
        {
            float fv = juce::jlimit (-16.0f, 16.0f, v);
            while (fv > 1.0f || fv < -1.0f)
                fv = (fv > 1.0f) ? (2.0f - fv) : (-2.0f - fv);
            return fv;
        }
        default:
            return std::tanh (v);
    }
}

void SamplerAudioProcessor::renderRealtimeVoice (RealtimeSliceVoice& voice, juce::AudioBuffer<float>& dryOutput,
                                                  juce::AudioBuffer<float>& delaySendOutput, juce::AudioBuffer<float>& reverbSendOutput,
                                                  int startSample, int numSamples, bool fadingVoice, double bpm)
{
    if (! voice.active || voice.source == nullptr || voice.source->rawBuffer.getNumSamples() < 2 || voice.source->rawBuffer.getNumChannels() == 0)
        return;

    // Live-refresh the active rack's FX order & insert parameters so dragging modules
    // or tweaking knobs while audio plays responds immediately without waiting for the next step.
    if (! fadingVoice && voice.rackIndex >= 1 && voice.rackIndex <= 3)
    {
        NativeStepEvent liveEvt;
        liveEvt.rack = voice.rackIndex;
        voice.targetEffects = effectsForNativeEvent (liveEvt, bpm);
    }

    // Smooth parameter transitions across hold steps & live drags (~18ms time constant, buffer-size independent)
    const double sr = juce::jmax (1.0, getSampleRate());
    const float smoothAlpha = 1.0f - std::exp (-(float) numSamples / (float) (sr * 0.018));
    voice.effects.filterAmount += (voice.targetEffects.filterAmount - voice.effects.filterAmount) * smoothAlpha;
    voice.effects.filterResonance += (voice.targetEffects.filterResonance - voice.effects.filterResonance) * smoothAlpha;
    voice.effects.distortAmount += (voice.targetEffects.distortAmount - voice.effects.distortAmount) * smoothAlpha;
    voice.effects.distortTone += (voice.targetEffects.distortTone - voice.effects.distortTone) * smoothAlpha;
    voice.effects.distortTypeV2 = voice.targetEffects.distortTypeV2;
    voice.effects.reverseOn = voice.targetEffects.reverseOn;
    voice.effects.reverseLength = voice.targetEffects.reverseLength;
    voice.effects.tapeStopOn = voice.targetEffects.tapeStopOn;
    voice.effects.tapeStopSpeed = voice.targetEffects.tapeStopSpeed;
    voice.effects.delayAmount = voice.targetEffects.delayAmount;
    voice.effects.delayFeedback = voice.targetEffects.delayFeedback;
    voice.effects.delayFilter = voice.targetEffects.delayFilter;
    voice.effects.delayPingPong = voice.targetEffects.delayPingPong;
    voice.effects.delayTimeMs = voice.targetEffects.delayTimeMs;
    voice.effects.autoPanAmount = voice.targetEffects.autoPanAmount;
    voice.effects.autoPanShape = voice.targetEffects.autoPanShape;
    voice.effects.autoPanRate = voice.targetEffects.autoPanRate;
    voice.effects.filterType = voice.targetEffects.filterType;
    voice.effects.filterSlope = voice.targetEffects.filterSlope;
    voice.effects.reverbOn = voice.targetEffects.reverbOn;
    voice.effects.reverbMix = voice.targetEffects.reverbMix;
    voice.effects.reverbDecay = voice.targetEffects.reverbDecay;
    voice.effects.reverbTone = voice.targetEffects.reverbTone;
    voice.effects.reverbSize = voice.targetEffects.reverbSize;
    voice.effects.fxOrder = voice.targetEffects.fxOrder;

    const auto& source = voice.source->rawBuffer;
    const int sourceTotal = source.getNumSamples();
    const int sourceChannels = source.getNumChannels();
    const int fadeInSamples = juce::jmax (16, (int) std::round (sr * 0.0035));
    const int naturalFadeSamples = juce::jmax (48, (int) std::round (voice.source->sampleRate * 0.016));
    const double grainWindowSamples = juce::jmax (256.0, voice.source->sampleRate * 0.036);
    const double stopSeconds = 4.5 - 4.15 * std::pow ((double) juce::jlimit (0.0f, 1.0f, voice.effects.tapeStopSpeed), 0.82);
    const int stopSamples = juce::jmax (1, (int) std::round (sr * stopSeconds));
    const float targetFilterAmt = juce::jlimit (0.0f, 1.0f, voice.targetEffects.filterAmount);
    const bool wantFilter = targetFilterAmt > 0.0001f;
    const float targetFilterWet = wantFilter ? 1.0f : 0.0f;
    const double targetCutoff = 20000.0 * std::pow (0.001, (double) targetFilterAmt);
    const double safeCutoff = juce::jlimit (16.0, juce::jmin (20000.0, sr * 0.45), targetCutoff);
    const double targetG = std::tan (juce::MathConstants<double>::pi * safeCutoff / sr);

    // 12 dB or 24 dB cascaded TPT SVF with LP/HP/BP/NOTCH — per-sample smoothed to prevent clicks
    const double resQ = juce::jlimit (0.5, 5.0, 0.5 * std::pow (10.0, (double) juce::jlimit (0.0f, 1.0f, voice.targetEffects.filterResonance)));
    const bool wantFilter24 = voice.targetEffects.filterSlope == 1;
    const double qStage1 = wantFilter24 ? juce::jlimit (0.5, 5.0, 0.5412 * (resQ / 0.7071)) : resQ;
    const double qStage2 = juce::jlimit (0.5, 5.0, 1.3066 * (resQ / 0.7071));
    const double targetKS1 = 1.0 / qStage1;
    const double targetKS2 = 1.0 / qStage2;

    if (! voice.filterCoeffsInit)
    {
        voice.curFilterG = targetG;
        voice.curFilterK1 = targetKS1;
        voice.curFilterK2 = targetKS2;
        voice.curFilterWet = targetFilterWet;
        voice.activeFilterType = voice.targetEffects.filterType;
        voice.activeFilter24 = wantFilter24;
        voice.filterCoeffsInit = true;
    }
    else if (wantFilter)
    {
        // Only adopt new filter mode/slope when filter is actively engaged (never snap type during fade-out!)
        voice.activeFilterType = voice.targetEffects.filterType;
        voice.activeFilter24 = wantFilter24;
    }
    const double filterCoeffSmooth = 1.0 - std::exp (-1.0 / (sr * 0.006));
    const float filterWetSmooth = 1.0f - std::exp (-1.0f / (float) (sr * 0.006));

    const float driveAmount = juce::jlimit (0.0f, 1.0f, voice.effects.distortAmount);
    const bool hasDistort = driveAmount > 0.0001f;
    const float distortTiltPole = hasDistort ? (float) std::exp (-juce::MathConstants<double>::twoPi * 1200.0 / sr) : 0.0f;
    const float driveGain = hasDistort ? std::pow (10.0f, (driveAmount * 36.0f) / 20.0f) : 1.0f;
    const float distortTilt = (juce::jlimit (0.0f, 1.0f, voice.effects.distortTone) - 0.5f) * 2.0f;
    const float distortLowGain = distortTilt < 0.0f ? (1.0f - distortTilt * 0.45f) : (1.0f - distortTilt * 0.72f);
    const float distortHighGain = distortTilt > 0.0f ? (1.0f + distortTilt * 0.85f) : (1.0f + distortTilt * 0.82f);
    const float distortComp = hasDistort ? (1.0f / std::sqrt (1.0f + driveAmount * 2.4f)) : 1.0f;

    // Per-voice Auto Pan LFO setup (reads block-aligned phase so ONLY voices with Auto Pan get panned)
    const bool hasAutoPan = voice.effects.autoPanAmount > 0.0001f;
    static const double panBeats[] { 0.25, 0.5, 1.0, 2.0, 4.0 };
    const double panRateHz = (juce::jlimit (20.0, 400.0, bpm) / 60.0) / panBeats[juce::jlimit (0, 4, voice.effects.autoPanRate)];
    const double panPhaseInc = panRateHz / sr;
    const double blockStartPanPhase = autoPanPhase;

    // Strict per-voice send gains (zero bleed from previous/next steps)
    const float voiceDelaySend = juce::jlimit (0.0f, 1.0f, voice.effects.delayAmount);
    const float voiceReverbSend = voice.effects.reverbOn ? juce::jlimit (0.0f, 1.0f, voice.effects.reverbMix) : 0.0f;
    const float voiceDryScale = voiceReverbSend > 0.0001f ? (1.0f - 0.35f * voiceReverbSend) : 1.0f;

    auto readSourceInterp = [&source, sourceTotal] (int srcCh, double pos) -> float
    {
        const double clamped = juce::jlimit (0.0, (double) (sourceTotal - 1), pos);
        const int idx0 = (int) clamped;
        const int idx1 = juce::jmin (sourceTotal - 1, idx0 + 1);
        const float frac = (float) (clamped - (double) idx0);
        return source.getSample (srcCh, idx0) + (source.getSample (srcCh, idx1) - source.getSample (srcCh, idx0)) * frac;
    };

    // WSOLA (Waveform Similarity Overlap-Add) phase-lock search:
    // Finds the candidate grain start near `targetPos` whose waveform aligns
    // in phase with the currently audible `refPos`, eliminating chorus/flanging.
    auto findPhaseLockedPos = [&source, sourceTotal] (double targetPos, double refPos, double dir, double srcSampleRate) -> double
    {
        const int searchRad = juce::jmax (128, (int) std::round (srcSampleRate * 0.009)); // +-9 ms (~110 Hz+ fundamental)
        const int corrLen = 128;
        const int corrStride = 4;
        const int refBase = juce::jlimit (0, sourceTotal - 1, (int) std::round (refPos));
        const int targetBase = juce::jlimit (0, sourceTotal - 1, (int) std::round (targetPos));
        const int stepDir = dir >= 0.0 ? 1 : -1;
        const float* ch0 = source.getReadPointer (0);

        auto scoreCandidate = [ch0, sourceTotal, refBase, stepDir, corrLen, corrStride] (int candBase) -> float
        {
            float dot = 0.0f;
            float eCand = 0.0f;
            for (int m = 0; m < corrLen; m += corrStride)
            {
                const int rIdx = juce::jlimit (0, sourceTotal - 1, refBase + stepDir * m);
                const int cIdx = juce::jlimit (0, sourceTotal - 1, candBase + stepDir * m);
                const float rv = ch0[rIdx];
                const float cv = ch0[cIdx];
                dot += rv * cv;
                eCand += cv * cv;
            }
            return dot / (std::sqrt (eCand) + 1.0e-5f);
        };

        int bestCand = targetBase;
        float bestScore = -1.0e9f;
        const int minCand = juce::jmax (0, targetBase - searchRad);
        const int maxCand = juce::jmin (sourceTotal - 1, targetBase + searchRad);

        // Coarse scan (every 4 samples)
        for (int c = minCand; c <= maxCand; c += 4)
        {
            const float sc = scoreCandidate (c);
            if (sc > bestScore)
            {
                bestScore = sc;
                bestCand = c;
            }
        }
        // Fine 1-sample refinement around best match
        const int fineMin = juce::jmax (minCand, bestCand - 3);
        const int fineMax = juce::jmin (maxCand, bestCand + 3);
        for (int c = fineMin; c <= fineMax; ++c)
        {
            const float sc = scoreCandidate (c);
            if (sc > bestScore)
            {
                bestScore = sc;
                bestCand = c;
            }
        }
        return (double) bestCand;
    };

    for (int i = 0; i < numSamples && voice.active; ++i)
    {
        if (voice.effects.reverseOn && voice.effects.reverseLength == 1
            && ! voice.partialReverseForward && voice.position <= voice.startPosition)
        {
            voice.position = voice.reversePivot;
            voice.grainPos[0] = voice.position;
            voice.grainPos[1] = voice.position;
            voice.partialReverseForward = true;
        }
        const bool reverse = voice.effects.reverseOn && ! voice.partialReverseForward;
        const double remaining = reverse ? voice.position - voice.startPosition : voice.endPosition - voice.position;
        if (remaining <= 0.0)
        {
            voice.active = false;
            break;
        }

        // Equal-power / smooth cosine micro fade-in & natural end fade-out applied BEFORE the FX chain
        // so non-zero slice edges NEVER hit the resonant Filter or Distort with a step-impulse click!
        const float inRatio = juce::jlimit (0.0f, 1.0f, (float) voice.fadeInPosition / (float) fadeInSamples);
        float preEnvelope = 0.5f * (1.0f - std::cos (juce::MathConstants<float>::pi * inRatio));

        const float outRatio = juce::jlimit (0.0f, 1.0f, (float) (remaining / naturalFadeSamples));
        preEnvelope *= 0.5f * (1.0f - std::cos (juce::MathConstants<float>::pi * outRatio));

        // Voice-steal crossfade stays POST-FX so resonant filter rings fade out cleanly without clicks
        float postEnvelope = 1.0f;
        if (fadingVoice)
        {
            const float crossRatio = juce::jlimit (0.0f, 1.0f, (float) voice.fadeOutRemaining / (float) voice.fadeOutTotal);
            postEnvelope = 0.5f * (1.0f - std::cos (juce::MathConstants<float>::pi * crossRatio));
        }

        // Per-sample smooth step Gain, Pitch, and Pan (click-free glides across hold steps)
        voice.stepGain += (voice.targetStepGain - voice.stepGain) * 0.003f;
        voice.stepPan += (voice.targetStepPan - voice.stepPan) * 0.003f;
        voice.pitchRatio += (voice.targetPitchRatio - voice.pitchRatio) * 0.003;

        const float stepPanClamped = juce::jlimit (-1.0f, 1.0f, voice.stepPan);
        const float stepPanTheta = (stepPanClamped + 1.0f) * (juce::MathConstants<float>::pi * 0.25f);
        const float stepPanL = std::cos (stepPanTheta) * 1.41421356f;
        const float stepPanR = std::sin (stepPanTheta) * 1.41421356f;

        float autoPanL = 1.0f;
        float autoPanR = 1.0f;
        if (hasAutoPan)
        {
            const double ph = std::fmod (blockStartPanPhase + (double) i * panPhaseInc, 1.0);
            float lfo = 0.0f;
            switch (voice.effects.autoPanShape)
            {
                case 0: lfo = (float) std::sin (juce::MathConstants<double>::twoPi * ph); break;
                case 1: lfo = (float) (4.0 * std::abs (ph - 0.5) - 1.0); break;
                case 2: lfo = (float) (2.0 * ph - 1.0); break;
                case 3:
                {
                    constexpr double edge = 0.03;
                    if (ph < edge) lfo = (float) (-1.0 + 2.0 * (ph / edge));
                    else if (ph < 0.5 - edge) lfo = 1.0f;
                    else if (ph < 0.5 + edge) lfo = (float) (1.0 - 2.0 * ((ph - (0.5 - edge)) / (2.0 * edge)));
                    else if (ph < 1.0 - edge) lfo = -1.0f;
                    else lfo = (float) (-1.0 + 2.0 * ((ph - (1.0 - edge)) / edge));
                    break;
                }
                default: lfo = (float) std::sin (juce::MathConstants<double>::twoPi * ph); break;
            }
            const float ap = juce::jlimit (-1.0f, 1.0f, voice.effects.autoPanAmount * lfo);
            const float apTheta = (ap + 1.0f) * (juce::MathConstants<float>::pi * 0.25f);
            autoPanL = std::cos (apTheta) * 1.41421356f;
            autoPanR = std::sin (apTheta) * 1.41421356f;
        }

        // Time-accurate playback increment (exact original tempo/duration regardless of pitch!)
        double increment = voice.baseIncrement;
        if (voice.effects.tapeStopOn)
        {
            const float progress = juce::jlimit (0.0f, 1.0f, (float) voice.renderedSamples / (float) stopSamples);
            increment *= std::pow (juce::jmax (0.0f, 1.0f - progress * progress * (3.0f - 2.0f * progress)), 1.08f);
            preEnvelope *= juce::jlimit (0.0f, 1.0f, (1.0f - progress) * 4.0f);
        }

        const bool usePitchShift = std::abs (voice.pitchRatio - 1.0) >= 0.0005;
        const double p0 = voice.grainPhase;
        const double p1 = p0 >= 0.5 ? (p0 - 0.5) : (p0 + 0.5);
        const float w0 = usePitchShift ? (0.5f * (1.0f - (float) std::cos (juce::MathConstants<double>::twoPi * p0))) : 1.0f;
        const float w1 = usePitchShift ? (0.5f * (1.0f - (float) std::cos (juce::MathConstants<double>::twoPi * p1))) : 0.0f;

        const int numOutCh = juce::jmin (2, dryOutput.getNumChannels());
        float sCh[2] { 0.0f, 0.0f };
        for (int ch = 0; ch < numOutCh; ++ch)
        {
            const int srcCh = juce::jmin (ch, sourceChannels - 1);
            const float rawS = usePitchShift
                ? (readSourceInterp (srcCh, voice.grainPos[0]) * w0 + readSourceInterp (srcCh, voice.grainPos[1]) * w1)
                : readSourceInterp (srcCh, voice.position);
            sCh[ch] = rawS * preEnvelope;
        }
        if (numOutCh == 1) sCh[1] = sCh[0];

        float delayTap[2] { sCh[0], sCh[1] };
        float reverbTap[2] { sCh[0], sCh[1] };

        // Per-sample smooth filter cutoff, resonance, and dry/wet crossfade (zero zipper or bypass clicks)
        if (wantFilter)
        {
            voice.curFilterG += (targetG - voice.curFilterG) * filterCoeffSmooth;
            voice.curFilterK1 += (targetKS1 - voice.curFilterK1) * filterCoeffSmooth;
            voice.curFilterK2 += (targetKS2 - voice.curFilterK2) * filterCoeffSmooth;
        }
        voice.curFilterWet += (targetFilterWet - voice.curFilterWet) * filterWetSmooth;

        const double fg = voice.curFilterG;
        auto runTptStage = [fg] (double x, double k, double invDen, double& s1, double& s2, int type) -> double
        {
            const double hp = (x - (k + fg) * s1 - s2) * invDen;
            const double bp = fg * hp + s1;
            s1 = std::tanh ((fg * hp + bp) * 0.45) * (1.0 / 0.45);
            const double lp = fg * bp + s2;
            s2 = fg * bp + lp;
            const double notch = x - k * bp;
            switch (type)
            {
                case 1: return hp;
                case 2: return bp;
                case 3: return notch;
                default: return lp;
            }
        };

        // Execute voice FX in exact user-defined slot order & tap Delay/Reverb sends at their exact chain positions
        for (int slot = 0; slot < FxModuleCount; ++slot)
        {
            switch (voice.effects.fxOrder[(size_t) slot])
            {
                case FxDistort:
                    if (hasDistort)
                    {
                        for (int ch = 0; ch < numOutCh; ++ch)
                        {
                            const float inS = sCh[ch];
                            const float midIn = 0.5f * (voice.distortPrevIn[ch] + inS);
                            voice.distortPrevIn[ch] = inS;

                            float wet = 0.5f * (shapeDistortV2 (midIn * driveGain, voice.effects.distortTypeV2)
                                              + shapeDistortV2 (inS * driveGain, voice.effects.distortTypeV2));

                            const float dcOut = wet - voice.distortDcPrevIn[ch] + 0.995f * voice.distortDcPrevOut[ch];
                            voice.distortDcPrevIn[ch] = wet;
                            voice.distortDcPrevOut[ch] = dcOut;
                            wet = dcOut;

                            voice.distortToneState[ch] += (1.0f - distortTiltPole) * (wet - voice.distortToneState[ch]);
                            const float lpPart = voice.distortToneState[ch];
                            const float hpPart = wet - lpPart;
                            wet = lpPart * distortLowGain + hpPart * distortHighGain;

                            sCh[ch] = (inS + (wet - inS) * driveAmount) * distortComp;
                        }
                    }
                    break;

                case FxFilter:
                    if (voice.curFilterWet > 0.0005f)
                    {
                        const double den1 = 1.0 / (1.0 + fg * voice.curFilterK1 + fg * fg);
                        const double den2 = voice.activeFilter24 ? (1.0 / (1.0 + fg * voice.curFilterK2 + fg * fg)) : 1.0;
                        for (int ch = 0; ch < numOutCh; ++ch)
                        {
                            const float dryIn = sCh[ch];
                            double y = runTptStage ((double) dryIn, voice.curFilterK1, den1,
                                                    voice.filterState[ch][0][0], voice.filterState[ch][0][1],
                                                    voice.activeFilterType);
                            if (voice.activeFilter24)
                            {
                                y = runTptStage (y, voice.curFilterK2, den2,
                                                 voice.filterState[ch][1][0], voice.filterState[ch][1][1],
                                                 voice.activeFilterType);
                            }
                            sCh[ch] = dryIn + ((float) y - dryIn) * voice.curFilterWet;
                        }
                    }
                    else
                    {
                        for (int ch = 0; ch < numOutCh; ++ch)
                        {
                            voice.filterState[ch][0][0] *= 0.92;
                            voice.filterState[ch][0][1] *= 0.92;
                            voice.filterState[ch][1][0] *= 0.92;
                            voice.filterState[ch][1][1] *= 0.92;
                        }
                    }
                    break;

                case FxAutoPan:
                    if (hasAutoPan)
                    {
                        sCh[0] *= autoPanL;
                        sCh[1] *= autoPanR;
                    }
                    break;

                case FxDelay:
                    delayTap[0] = sCh[0];
                    delayTap[1] = sCh[1];
                    break;

                case FxReverb:
                    reverbTap[0] = sCh[0];
                    reverbTap[1] = sCh[1];
                    break;

                default:
                    break;
            }
        }

        const float envStep = postEnvelope * voice.stepGain;
        for (int ch = 0; ch < numOutCh; ++ch)
        {
            const float sp = ch == 0 ? stepPanL : stepPanR;
            const float gain = envStep * sp;
            dryOutput.addSample (ch, startSample + i, sCh[ch] * gain * voiceDryScale);
            if (voiceDelaySend > 0.0001f)
                delaySendOutput.addSample (ch, startSample + i, delayTap[ch] * gain * voiceDelaySend);
            if (voiceReverbSend > 0.0001f)
                reverbSendOutput.addSample (ch, startSample + i, reverbTap[ch] * gain * voiceReverbSend);
        }

        const double dir = reverse ? -1.0 : 1.0;
        voice.position += dir * increment;
        if (usePitchShift)
        {
            voice.grainPos[0] += dir * increment * voice.pitchRatio;
            voice.grainPos[1] += dir * increment * voice.pitchRatio;
            const double prevPhase = voice.grainPhase;
            voice.grainPhase += increment / grainWindowSamples;
            if (prevPhase < 0.5 && voice.grainPhase >= 0.5)
                voice.grainPos[1] = findPhaseLockedPos (voice.position, voice.grainPos[0], dir, voice.source->sampleRate);
            if (voice.grainPhase >= 1.0)
            {
                voice.grainPhase -= std::floor (voice.grainPhase);
                voice.grainPos[0] = findPhaseLockedPos (voice.position, voice.grainPos[1], dir, voice.source->sampleRate);
            }
        }
        else
        {
            voice.grainPos[0] = voice.position;
            voice.grainPos[1] = voice.position;
        }

        ++voice.fadeInPosition;
        ++voice.renderedSamples;
        if (fadingVoice)
        {
            if (--voice.fadeOutRemaining <= 0)
            {
                voice.active = false;
                break;
            }
        }
    }
}

void SamplerAudioProcessor::renderNativeVoices (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    if (numSamples <= 0) return;
    if (nativeScratch.getNumSamples() < numSamples)
        nativeScratch.setSize (2, numSamples, false, false, true);
    if (delaySendScratch.getNumSamples() < numSamples)
        delaySendScratch.setSize (2, numSamples, false, false, true);
    if (reverbSendScratch.getNumSamples() < numSamples)
        reverbSendScratch.setSize (2, numSamples, false, false, true);

    nativeScratch.clear (0, numSamples);
    delaySendScratch.clear (0, numSamples);
    reverbSendScratch.clear (0, numSamples);

    const double sr = juce::jmax (1.0, getSampleRate());
    const double bpm = juce::jlimit (20.0, 400.0, activeNativeSequence.bpm);

    for (int v = 0; v < maxFadingVoices; ++v)
        if (fadingVoices[v].active)
            renderRealtimeVoice (fadingVoices[v], nativeScratch, delaySendScratch, reverbSendScratch, 0, numSamples, true, bpm);

    if (realtimeVoice.active)
        renderRealtimeVoice (realtimeVoice, nativeScratch, delaySendScratch, reverbSendScratch, 0, numSamples, false, bpm);

    // Advance shared Auto Pan LFO clock once per block
    if (realtimeVoice.active && realtimeVoice.effects.autoPanAmount > 0.0001f)
    {
        static const double panBeats[] { 0.25, 0.5, 1.0, 2.0, 4.0 };
        const double panRateHz = (bpm / 60.0) / panBeats[juce::jlimit (0, 4, realtimeVoice.effects.autoPanRate)];
        autoPanPhase = std::fmod (autoPanPhase + (panRateHz / sr) * (double) numSamples, 1.0);
    }

    // Live-refresh active tail racks so reordering or tweaking FX while playing affects tails immediately
    if (delayTailRackIndex >= 1 && delayTailRackIndex <= 3)
    {
        NativeStepEvent ev;
        ev.rack = delayTailRackIndex;
        delayTailEffects = effectsForNativeEvent (ev, bpm);
    }
    if (reverbTailRackIndex >= 1 && reverbTailRackIndex <= 3)
    {
        NativeStepEvent ev;
        ev.rack = reverbTailRackIndex;
        reverbTailEffects = effectsForNativeEvent (ev, bpm);
    }

    // Wake buses only when non-zero send energy enters; auto-sleep once tails decay below -100 dB
    const float delaySendPeak = juce::jmax (delaySendScratch.getMagnitude (0, 0, numSamples),
                                            delaySendScratch.getMagnitude (1, 0, numSamples));
    const float reverbSendPeak = juce::jmax (reverbSendScratch.getMagnitude (0, 0, numSamples),
                                             reverbSendScratch.getMagnitude (1, 0, numSamples));
    if (delaySendPeak > 1.0e-6f) { delayBusAwake = true; delaySilentSamples = 0; }
    if (reverbSendPeak > 1.0e-6f) { reverbBusAwake = true; reverbSilentSamples = 0; }

    const bool runDelayBus = delayBusAwake;
    const bool runReverbBus = reverbTailEffects.reverbOn && reverbBusAwake;

    // Determine active tail rack's live FX slot order
    const PreviewEffects& tailRef = (runReverbBus ? reverbTailEffects : delayTailEffects);
    int slotPos[FxModuleCount] { 0, 1, 2, 3, 4, 5, 6 };
    for (int s = 0; s < FxModuleCount; ++s)
        slotPos[tailRef.fxOrder[(size_t) s]] = s;

    const int posDelay = slotPos[FxDelay];
    const int posReverb = slotPos[FxReverb];
    const bool reverbBeforeDelay = posReverb < posDelay;
    const bool crossFeedDelayToReverb = runDelayBus && runReverbBus && ! reverbBeforeDelay
        && delayTailRackIndex > 0 && delayTailRackIndex == reverbTailRackIndex;
    const bool crossFeedReverbToDelay = runDelayBus && runReverbBus && reverbBeforeDelay
        && delayTailRackIndex > 0 && delayTailRackIndex == reverbTailRackIndex;
    const float d2rGain = crossFeedDelayToReverb ? juce::jlimit (0.0f, 0.7f, reverbTailEffects.reverbMix * 0.6f) : 0.0f;
    const float r2dGain = crossFeedReverbToDelay ? juce::jlimit (0.0f, 0.7f, delayTailEffects.delayAmount * 0.6f) : 0.0f;

    // Post-tail insert FX setup (Distort / Filter / AutoPan sitting downstream of Delay or Reverb)
    const int earliestTailPos = (runDelayBus && runReverbBus) ? juce::jmin (posDelay, posReverb)
                              : (runDelayBus ? posDelay : posReverb);
    const bool tailHasDistort = (runDelayBus || runReverbBus) && tailRef.distortAmount > 0.0001f && slotPos[FxDistort] > earliestTailPos;
    const bool tailHasFilter  = (runDelayBus || runReverbBus) && tailRef.filterAmount  > 0.0001f && slotPos[FxFilter]  > earliestTailPos;
    const bool tailHasAutoPan = (runDelayBus || runReverbBus) && tailRef.autoPanAmount > 0.0001f && slotPos[FxAutoPan] > earliestTailPos;

    const float tailDriveAmt = tailHasDistort ? juce::jlimit (0.0f, 1.0f, tailRef.distortAmount) : 0.0f;
    const float tailDriveGain = tailHasDistort ? std::pow (10.0f, (tailDriveAmt * 36.0f) / 20.0f) : 1.0f;
    const float tailDistortPole = tailHasDistort ? (float) std::exp (-juce::MathConstants<double>::twoPi * 1200.0 / sr) : 0.0f;
    const float tailDistTilt = (juce::jlimit (0.0f, 1.0f, tailRef.distortTone) - 0.5f) * 2.0f;
    const float tailDistLowG = tailDistTilt < 0.0f ? (1.0f - tailDistTilt * 0.45f) : (1.0f - tailDistTilt * 0.72f);
    const float tailDistHighG = tailDistTilt > 0.0f ? (1.0f + tailDistTilt * 0.85f) : (1.0f + tailDistTilt * 0.82f);
    const float tailDistComp = tailHasDistort ? (1.0f / std::sqrt (1.0f + tailDriveAmt * 2.4f)) : 1.0f;

    double tailTargetG = 0.0, tailKS1 = 1.0, tailKS2 = 1.0;
    const bool tailFilter24 = tailRef.filterSlope == 1;
    const float tailTargetFilterWet = tailHasFilter ? 1.0f : 0.0f;
    if (tailHasFilter)
    {
        const double fc = juce::jlimit (16.0, juce::jmin (20000.0, sr * 0.45),
            20000.0 * std::pow (0.001, (double) juce::jlimit (0.0f, 1.0f, tailRef.filterAmount)));
        tailTargetG = std::tan (juce::MathConstants<double>::pi * fc / sr);
        const double resQ = juce::jlimit (0.5, 5.0, 0.5 * std::pow (10.0, (double) juce::jlimit (0.0f, 1.0f, tailRef.filterResonance)));
        const double q1 = tailFilter24 ? juce::jlimit (0.5, 5.0, 0.5412 * (resQ / 0.7071)) : resQ;
        const double q2 = juce::jlimit (0.5, 5.0, 1.3066 * (resQ / 0.7071));
        tailKS1 = 1.0 / q1; tailKS2 = 1.0 / q2;
        if (! tailFilterInit)
        {
            tailCurFilterG = tailTargetG;
            tailCurFilterWet = tailTargetFilterWet;
            tailFilterInit = true;
        }
    }
    const double tailFilterSmooth = 1.0 - std::exp (-1.0 / (sr * 0.006));
    const float tailFilterWetSmooth = 1.0f - std::exp (-1.0f / (float) (sr * 0.006));

    static const double panBeatsTail[] { 0.25, 0.5, 1.0, 2.0, 4.0 };
    const double tailPanInc = tailHasAutoPan ? ((bpm / 60.0) / panBeatsTail[juce::jlimit (0, 4, tailRef.autoPanRate)]) / sr : 0.0;
    const double tailPanStart = autoPanPhase;

    // ------------------------------------------------------------------------
    // 1. Delay Bus Setup (4-point Hermite + Bipolar Tilt Tone + Soft-Clip Feedback)
    // ------------------------------------------------------------------------
    const int ringLength = delayRing.getNumSamples();
    float targetDelaySamples = 1.0f;
    float targetFeedback = 0.0f;
    float delayTiltPole = 0.0f;
    float delayLowG = 1.0f;
    float delayHighG = 1.0f;
    if (runDelayBus)
    {
        targetDelaySamples = juce::jlimit (1.0f, (float) juce::jmax (1, ringLength - 1),
            (float) (sr * delayTailEffects.delayTimeMs / 1000.0));
        targetFeedback = juce::jlimit (0.0f, 0.96f, delayTailEffects.delayFeedback);
        const float filter = juce::jlimit (0.0f, 1.0f, delayTailEffects.delayFilter);
        delayTiltPole = (float) std::exp (-juce::MathConstants<double>::twoPi * 1100.0 / sr);
        const float tilt = (filter - 0.5f) * 2.0f;
        delayLowG = tilt < 0.0f ? 1.0f : (1.0f - tilt * 0.78f);
        delayHighG = tilt > 0.0f ? 1.0f : (1.0f + tilt * 0.85f);
        if (smoothedDelaySamples <= 0.0f)
            smoothedDelaySamples = targetDelaySamples;
    }

    // ------------------------------------------------------------------------
    // 2. Reverb Bus Setup (Boosted 8-Line Hadamard FDN)
    // ------------------------------------------------------------------------
    float revLpPole = 0.5f;
    int cleanDelaySamples[8] { 1087, 1283, 1481, 1709, 1931, 2153, 2381, 2609 };
    float cleanGains[8] { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    if (runReverbBus)
    {
        const double rt60 = 0.4 + 6.8 * std::pow ((double) juce::jlimit (0.0f, 1.0f, reverbTailEffects.reverbDecay), 1.45);
        const float revTone = juce::jlimit (0.0f, 1.0f, reverbTailEffects.reverbTone);
        revLpPole = juce::jlimit (0.04f, 0.88f, 0.86f - revTone * 0.80f);

        static const int cleanBaseDelays[8] { 1087, 1283, 1481, 1709, 1931, 2153, 2381, 2609 };
        static const double sizeScales[3] { 0.65, 1.0, 1.45 };
        const double srScale = sr / 44100.0;
        const double sizeScale = sizeScales[juce::jlimit (0, 2, reverbTailEffects.reverbSize)];

        for (int k = 0; k < 8; ++k)
        {
            cleanDelaySamples[k] = juce::jlimit (64, fdnMaxDelay - 4, (int) std::round (cleanBaseDelays[k] * sizeScale * srScale));
            cleanGains[k] = (float) juce::jlimit (0.0, 0.997, std::pow (10.0, -3.0 * (double) cleanDelaySamples[k] / (rt60 * sr)));
        }
    }

    auto processDelaySample = [&] (float inL, float inR, float& outDL, float& outDR)
    {
        smoothedDelaySamples += (targetDelaySamples - smoothedDelaySamples) * 0.005f;
        smoothedDelayFeedback += (targetFeedback - smoothedDelayFeedback) * 0.005f;

        const float readFloat = (float) delayWritePosition - smoothedDelaySamples + (float) ringLength * 4.0f;
        const int i1 = ((int) std::floor (readFloat)) % ringLength;
        const int i0 = (i1 - 1 + ringLength) % ringLength;
        const int i2 = (i1 + 1) % ringLength;
        const int i3 = (i1 + 2) % ringLength;
        const float frac = readFloat - std::floor (readFloat);

        float dL = cubicHermite4 (delayRing.getSample (0, i0), delayRing.getSample (0, i1),
                                  delayRing.getSample (0, i2), delayRing.getSample (0, i3), frac);
        float dR = cubicHermite4 (delayRing.getSample (1, i0), delayRing.getSample (1, i1),
                                  delayRing.getSample (1, i2), delayRing.getSample (1, i3), frac);

        delayTiltState[0] += (1.0f - delayTiltPole) * (dL - delayTiltState[0]);
        delayTiltState[1] += (1.0f - delayTiltPole) * (dR - delayTiltState[1]);
        dL = delayTiltState[0] * delayLowG + (dL - delayTiltState[0]) * delayHighG;
        dR = delayTiltState[1] * delayLowG + (dR - delayTiltState[1]) * delayHighG;

        const float wL = std::tanh (inL + (delayTailEffects.delayPingPong ? dR : dL) * smoothedDelayFeedback);
        const float wR = std::tanh (inR + (delayTailEffects.delayPingPong ? dL : dR) * smoothedDelayFeedback);

        delayRing.setSample (0, delayWritePosition, wL);
        delayRing.setSample (1, delayWritePosition, wR);
        delayWritePosition = (delayWritePosition + 1) % ringLength;
        outDL = dL;
        outDR = dR;
    };

    auto processReverbSample = [&] (float inL, float inR, float& outRL, float& outRR)
    {
        float y[8];
        for (int k = 0; k < 8; ++k)
        {
            const int wp = fdnWritePos[(size_t) k];
            const int rp = (wp - cleanDelaySamples[k] + fdnMaxDelay) % fdnMaxDelay;
            float tap = fdnLines[(size_t) k][(size_t) rp];
            fdnLpState[(size_t) k] = (1.0f - revLpPole) * tap + revLpPole * fdnLpState[(size_t) k];
            y[k] = fdnLpState[(size_t) k] * cleanGains[k];
        }
        float h[8] { y[0], y[1], y[2], y[3], y[4], y[5], y[6], y[7] };
        for (int stride = 1; stride < 8; stride <<= 1)
            for (int base = 0; base < 8; base += (stride << 1))
                for (int j = 0; j < stride; ++j)
                {
                    const float a = h[base + j];
                    const float b = h[base + j + stride];
                    h[base + j] = a + b;
                    h[base + j + stride] = a - b;
                }
        constexpr float invSqrt8 = 0.35355339f;
        for (int k = 0; k < 8; ++k)
        {
            const float inCh = (k & 1) == 0 ? inL : inR;
            fdnLines[(size_t) k][(size_t) fdnWritePos[(size_t) k]] = std::tanh (inCh * 0.85f + h[k] * invSqrt8);
            fdnWritePos[(size_t) k] = (fdnWritePos[(size_t) k] + 1) % fdnMaxDelay;
        }
        outRL = (y[0] - y[1] + y[2] - y[3] + y[4] - y[5] + y[6] - y[7]) * 0.72f;
        outRR = (y[0] + y[1] - y[2] - y[3] + y[4] + y[5] - y[6] - y[7]) * 0.72f;
    };

    auto runTailTpt = [] (double fg, double x, double k, double invDen, double& s1, double& s2, int type) -> double
    {
        const double hp = (x - (k + fg) * s1 - s2) * invDen;
        const double bp = fg * hp + s1;
        s1 = std::tanh ((fg * hp + bp) * 0.45) * (1.0 / 0.45);
        const double lp = fg * bp + s2;
        s2 = fg * bp + lp;
        const double notch = x - k * bp;
        switch (type)
        {
            case 1: return hp;
            case 2: return bp;
            case 3: return notch;
            default: return lp;
        }
    };

    float delayWetPeak = 0.0f;
    float reverbWetPeak = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        float outLeft = nativeScratch.getSample (0, i);
        float outRight = nativeScratch.getNumChannels() > 1 ? nativeScratch.getSample (1, i) : outLeft;

        float dWetL = 0.0f, dWetR = 0.0f;
        float rWetL = 0.0f, rWetR = 0.0f;

        if (! reverbBeforeDelay)
        {
            if (runDelayBus)
            {
                processDelaySample (delaySendScratch.getSample (0, i), delaySendScratch.getSample (1, i), dWetL, dWetR);
                delayWetPeak = juce::jmax (delayWetPeak, juce::jmax (std::abs (dWetL), std::abs (dWetR)));
            }
            if (runReverbBus)
            {
                processReverbSample (reverbSendScratch.getSample (0, i) + dWetL * d2rGain,
                                     reverbSendScratch.getSample (1, i) + dWetR * d2rGain, rWetL, rWetR);
                reverbWetPeak = juce::jmax (reverbWetPeak, juce::jmax (std::abs (rWetL), std::abs (rWetR)));
            }
        }
        else
        {
            if (runReverbBus)
            {
                processReverbSample (reverbSendScratch.getSample (0, i), reverbSendScratch.getSample (1, i), rWetL, rWetR);
                reverbWetPeak = juce::jmax (reverbWetPeak, juce::jmax (std::abs (rWetL), std::abs (rWetR)));
            }
            if (runDelayBus)
            {
                processDelaySample (delaySendScratch.getSample (0, i) + rWetL * r2dGain,
                                    delaySendScratch.getSample (1, i) + rWetR * r2dGain, dWetL, dWetR);
                delayWetPeak = juce::jmax (delayWetPeak, juce::jmax (std::abs (dWetL), std::abs (dWetR)));
            }
        }

        // Apply any insert FX (Distort / Filter / AutoPan) placed downstream of Delay/Reverb in exact slot order
        if (tailHasDistort || tailHasFilter || tailHasAutoPan || tailCurFilterWet > 0.0005f)
        {
            float tCh[2] { 0.0f, 0.0f };
            float directTailL = 0.0f, directTailR = 0.0f;
            const bool dAfterFirst = runDelayBus;
            const bool rAfterFirst = runReverbBus;

            // Walk downstream slots after earliest active tail
            float apL = 1.0f, apR = 1.0f;
            if (tailHasAutoPan)
            {
                const double ph = std::fmod (tailPanStart + (double) i * tailPanInc, 1.0);
                float lfo = 0.0f;
                switch (tailRef.autoPanShape)
                {
                    case 0: lfo = (float) std::sin (juce::MathConstants<double>::twoPi * ph); break;
                    case 1: lfo = (float) (4.0 * std::abs (ph - 0.5) - 1.0); break;
                    case 2: lfo = (float) (2.0 * ph - 1.0); break;
                    case 3: lfo = (ph < 0.5) ? 1.0f : -1.0f; break;
                    default: lfo = (float) std::sin (juce::MathConstants<double>::twoPi * ph); break;
                }
                const float ap = juce::jlimit (-1.0f, 1.0f, tailRef.autoPanAmount * lfo);
                const float apT = (ap + 1.0f) * (juce::MathConstants<float>::pi * 0.25f);
                apL = std::cos (apT) * 1.41421356f;
                apR = std::sin (apT) * 1.41421356f;
            }

            for (int s = earliestTailPos; s < FxModuleCount; ++s)
            {
                const uint8_t mod = tailRef.fxOrder[(size_t) s];
                if (mod == FxDelay && dAfterFirst) { tCh[0] += dWetL; tCh[1] += dWetR; }
                else if (mod == FxReverb && rAfterFirst) { tCh[0] += rWetL; tCh[1] += rWetR; }
                else if (mod == FxDistort && tailHasDistort)
                {
                    for (int ch = 0; ch < 2; ++ch)
                    {
                        const float inS = tCh[ch];
                        const float midIn = 0.5f * (tailDistortPrevIn[ch] + inS);
                        tailDistortPrevIn[ch] = inS;
                        float wet = 0.5f * (shapeDistortV2 (midIn * tailDriveGain, tailRef.distortTypeV2)
                                          + shapeDistortV2 (inS * tailDriveGain, tailRef.distortTypeV2));
                        const float dcOut = wet - tailDistortDcPrevIn[ch] + 0.995f * tailDistortDcPrevOut[ch];
                        tailDistortDcPrevIn[ch] = wet;
                        tailDistortDcPrevOut[ch] = dcOut;
                        wet = dcOut;
                        tailDistortToneState[ch] += (1.0f - tailDistortPole) * (wet - tailDistortToneState[ch]);
                        const float lpP = tailDistortToneState[ch];
                        wet = lpP * tailDistLowG + (wet - lpP) * tailDistHighG;
                        tCh[ch] = (inS + (wet - inS) * tailDriveAmt) * tailDistComp;
                    }
                }
                else if (mod == FxFilter && (tailHasFilter || tailCurFilterWet > 0.0005f))
                {
                    if (tailHasFilter)
                        tailCurFilterG += (tailTargetG - tailCurFilterG) * tailFilterSmooth;
                    tailCurFilterWet += (tailTargetFilterWet - tailCurFilterWet) * tailFilterWetSmooth;
                    if (tailCurFilterWet > 0.0005f)
                    {
                        const double tfg = tailCurFilterG;
                        const double tDen1 = 1.0 / (1.0 + tfg * tailKS1 + tfg * tfg);
                        const double tDen2 = tailFilter24 ? (1.0 / (1.0 + tfg * tailKS2 + tfg * tfg)) : 1.0;
                        for (int ch = 0; ch < 2; ++ch)
                        {
                            const float dryT = tCh[ch];
                            double y = runTailTpt (tfg, (double) dryT, tailKS1, tDen1,
                                                   tailFilterState[ch][0][0], tailFilterState[ch][0][1], tailRef.filterType);
                            if (tailFilter24)
                                y = runTailTpt (tfg, y, tailKS2, tDen2,
                                                tailFilterState[ch][1][0], tailFilterState[ch][1][1], tailRef.filterType);
                            tCh[ch] = dryT + ((float) y - dryT) * tailCurFilterWet;
                        }
                    }
                }
                else if (mod == FxAutoPan && tailHasAutoPan)
                {
                    tCh[0] *= apL;
                    tCh[1] *= apR;
                }
            }
            outLeft += tCh[0] + directTailL;
            outRight += tCh[1] + directTailR;
        }
        else
        {
            outLeft += dWetL + rWetL;
            outRight += dWetR + rWetR;
        }

        buffer.addSample (0, startSample + i, outLeft);
        if (buffer.getNumChannels() > 1)
            buffer.addSample (1, startSample + i, outRight);
    }

    const int sleepThreshold = (int) std::round (sr * 0.35);
    if (runDelayBus)
    {
        if (delaySendPeak < 1.0e-6f && delayWetPeak < 1.0e-5f)
        {
            delaySilentSamples += numSamples;
            if (delaySilentSamples >= sleepThreshold)
                delayBusAwake = false;
        }
        else
        {
            delaySilentSamples = 0;
        }
    }
    if (runReverbBus)
    {
        if (reverbSendPeak < 1.0e-6f && reverbWetPeak < 1.0e-5f)
        {
            reverbSilentSamples += numSamples;
            if (reverbSilentSamples >= sleepThreshold)
                reverbBusAwake = false;
        }
        else
        {
            reverbSilentSamples = 0;
        }
    }
}

void SamplerAudioProcessor::stopNativeVoices()
{
    if (realtimeVoice.active)
    {
        fadeoutVoice (realtimeVoice, (int) std::round (getSampleRate() * 0.015));
        realtimeVoice.active = false;
    }
    nativeVisibleStep.store (-1, std::memory_order_release);
    nativeVisibleRevision.fetch_add (1, std::memory_order_release);
}

void SamplerAudioProcessor::previewSlice (const juce::String& nodeId, float startRatio, float endRatio,
                                          const PreviewEffects& effects)
{
    const auto requestSequence = previewRequestSequence.fetch_add (1, std::memory_order_acq_rel) + 1;

    // Drop queued stale steps. A currently running preparation is allowed to
    // finish off-thread, but its sequence guard prevents it from reaching the
    // synth after a newer trigger has arrived.
    previewThreadPool.removeAllJobs (false, 0);
    previewThreadPool.addJob ([this, nodeId, startRatio, endRatio, effects, requestSequence]
    {
        if (requestSequence != previewRequestSequence.load (std::memory_order_acquire))
            return;
        preparePreviewSlice (nodeId, startRatio, endRatio, effects, requestSequence);
    });
}

void SamplerAudioProcessor::preparePreviewSlice (const juce::String& nodeId, float startRatio, float endRatio,
                                                 const PreviewEffects& effects, uint64_t requestSequence)
{
    const auto requestIsStale = [this, requestSequence]
    {
        return requestSequence != previewRequestSequence.load (std::memory_order_acquire);
    };
    // Snapshot the immutable source under the lock, then perform all buffer
    // allocation and DSP away from the real-time synthesiser. Previously this
    // whole method held audioLock, making processBlock output a silent block
    // whenever a delay/tape-stop slice was being prepared.
    std::shared_ptr<NodeAudioData> source;
    {
        const juce::ScopedLock sl (audioLock);
        const auto it = nodeMap.find (nodeId);
        if (it == nodeMap.end() || it->second == nullptr)
            return;
        source = it->second;
    }
    const int totalSamples = source->rawBuffer.getNumSamples();
    const int channels = source->rawBuffer.getNumChannels();
    if (totalSamples < 2 || channels == 0)
        return;

    const float start = juce::jlimit (0.0f, 0.9999f, startRatio);
    const float end = juce::jlimit (start + 0.0001f, 1.0f, endRatio);
    const int first = juce::jlimit (0, totalSamples - 1, (int) std::floor (start * totalSamples));
    const float tapeStopSpeed = juce::jlimit (0.0f, 1.0f, effects.tapeStopSpeed);
    const double tapeStopSeconds = 4.5 - 4.15 * std::pow ((double) tapeStopSpeed, 0.82);
    int requestedLast = juce::jlimit (first + 1, totalSamples, (int) std::ceil (end * totalSamples));
    if (effects.tapeStopOn)
    {
        // A slow transport needs source material beyond a short transient
        // boundary. Pull a bounded continuation from the original recording
        // instead of forcing every stop to end at the slice's original size.
        const int tapeSourceWindow = (int) std::round (source->sampleRate
                                                       * juce::jmin (3.2, tapeStopSeconds * 0.72));
        requestedLast = juce::jmin (totalSamples, juce::jmax (requestedLast, first + tapeSourceWindow));
    }
    // A 4/4 sequencer cannot expose an unbounded song-length preview before
    // another trigger replaces it. Capping the prepared window prevents a
    // sparse transient map from allocating and processing tens of seconds on
    // every step (eight seconds still exceeds a full bar at the minimum BPM).
    const int maxPreviewSamples = juce::jmax (2, (int) std::round (source->sampleRate * 8.0));
    const int last = juce::jmin (requestedLast, first + maxPreviewSamples);
    const int sourceLength = juce::jmax (2, last - first);
    const float distortAmount = juce::jlimit (0.0f, 1.0f, effects.distortAmount);
    const float delayAmount = juce::jlimit (0.0f, 1.0f, effects.delayAmount);
    const float delayFeedback = juce::jlimit (0.0f, 0.92f, effects.delayFeedback);
    const float delayFilter = juce::jlimit (0.0f, 1.0f, effects.delayFilter);
    const float filterAmount = juce::jlimit (0.0f, 1.0f, effects.filterAmount);
    const float previewPan = juce::jlimit (-1.0f, 1.0f, source->pan + effects.panOffset);
    const int delaySamples = delayAmount > 0.0001f
        ? juce::jmax (1, (int) std::round (source->sampleRate
                                           * juce::jlimit (20.0f, 2000.0f, effects.delayTimeMs) / 1000.0))
        : 0;
    const int outputLength = effects.tapeStopOn
        ? juce::jmin (maxPreviewSamples,
                      juce::jmax (sourceLength, (int) std::round (source->sampleRate * tapeStopSeconds)))
        : sourceLength;

    previewData = std::make_shared<NodeAudioData>();
    previewData->processedBuffer.setSize (channels, outputLength);
    previewData->processedBuffer.clear();
    for (int channel = 0; channel < channels; ++channel)
        previewData->processedBuffer.copyFrom (channel, 0, source->rawBuffer, channel, first,
                                               juce::jmin (sourceLength, totalSamples - first));

    if (requestIsStale())
        return;

    if (effects.reverseOn)
    {
        const int reverseSamples = effects.reverseLength == 1 ? sourceLength / 2 : sourceLength;
        for (int channel = 0; channel < channels; ++channel)
        {
            auto* samples = previewData->processedBuffer.getWritePointer (channel);
            for (int leftIndex = 0; leftIndex < reverseSamples / 2; ++leftIndex)
                std::swap (samples[leftIndex], samples[reverseSamples - 1 - leftIndex]);

            // Partial reverse creates a new internal edit point. Bridge a tiny
            // region around it to avoid a discontinuity while keeping the hit sharp.
            if (effects.reverseLength == 1 && reverseSamples > 4 && reverseSamples < sourceLength - 1)
            {
                const int bridge = juce::jmin (reverseSamples / 4,
                                               juce::jmax (2, (int) std::round (source->sampleRate * 0.002)));
                const int bridgeStart = juce::jmax (0, reverseSamples - bridge);
                const int bridgeEnd = juce::jmin (sourceLength - 1, reverseSamples + bridge);
                const float leftValue = samples[juce::jmax (0, bridgeStart - 1)];
                const float rightValue = samples[bridgeEnd];
                const int bridgeLength = juce::jmax (1, bridgeEnd - bridgeStart);
                for (int i = bridgeStart; i <= bridgeEnd; ++i)
                {
                    const float mix = (float) (i - bridgeStart) / (float) bridgeLength;
                    samples[i] = leftValue + (rightValue - leftValue) * mix;
                }
            }
        }
    }

    if (effects.tapeStopOn)
    {
        // Classic transport slowdown: playback rate bends continuously toward
        // zero, with a restrained wow and a progressively darker pickup tone.
        // The SPEED control runs slow-to-fast (roughly 4.5 s down to 350 ms).
        juce::AudioBuffer<float> unwarped (channels, sourceLength);
        for (int channel = 0; channel < channels; ++channel)
            unwarped.copyFrom (channel, 0, previewData->processedBuffer, channel, 0, sourceLength);

        const int stopSamples = juce::jlimit (2, outputLength,
                                              (int) std::round (source->sampleRate * tapeStopSeconds));
        const int tailFadeSamples = juce::jmin (stopSamples / 3,
                                                juce::jmax (2, (int) std::round (source->sampleRate * 0.045)));
        std::vector<float> pickupState ((size_t) channels, 0.0f);
        double sourcePosition = 0.0;

        for (int outputSample = 0; outputSample < outputLength; ++outputSample)
        {
            if (outputSample >= stopSamples || sourcePosition >= sourceLength - 1)
            {
                for (int channel = 0; channel < channels; ++channel)
                    previewData->processedBuffer.setSample (channel, outputSample, 0.0f);
                continue;
            }

            const float progress = (float) outputSample / (float) juce::jmax (1, stopSamples - 1);
            const float brake = progress * progress * (3.0f - 2.0f * progress);
            const float transportRate = std::pow (juce::jmax (0.0f, 1.0f - brake), 1.08f);
            const float wow = 1.0f + std::sin ((float) outputSample
                                               * juce::MathConstants<float>::twoPi * 5.2f
                                               / (float) source->sampleRate)
                                      * 0.018f * progress;
            const int firstIndex = juce::jlimit (0, sourceLength - 1, (int) sourcePosition);
            const int secondIndex = juce::jmin (sourceLength - 1, firstIndex + 1);
            const float fraction = (float) (sourcePosition - firstIndex);
            const float pickup = juce::jlimit (0.055f, 0.92f, 0.92f - progress * 0.865f);
            const float tailGain = outputSample >= stopSamples - tailFadeSamples
                ? (float) (stopSamples - 1 - outputSample) / (float) juce::jmax (1, tailFadeSamples - 1)
                : 1.0f;

            for (int channel = 0; channel < channels; ++channel)
            {
                const float sample = unwarped.getSample (channel, firstIndex)
                    + fraction * (unwarped.getSample (channel, secondIndex)
                                  - unwarped.getSample (channel, firstIndex));
                pickupState[(size_t) channel] += pickup * (sample - pickupState[(size_t) channel]);
                previewData->processedBuffer.setSample (channel, outputSample,
                                                        pickupState[(size_t) channel] * juce::jmax (0.0f, tailGain));
            }
            sourcePosition += transportRate * wow;
        }
    }

    if (requestIsStale())
        return;

    if (distortAmount > 0.0001f)
    {
        const float driveGain = std::pow (10.0f, (distortAmount * 36.0f) / 20.0f);
        const float tiltPole = (float) std::exp (-juce::MathConstants<double>::twoPi * 1200.0 / juce::jmax (1.0, source->sampleRate));
        const float tilt = (juce::jlimit (0.0f, 1.0f, effects.distortTone) - 0.5f) * 2.0f;
        const float lowGain = tilt < 0.0f ? (1.0f - tilt * 0.45f) : (1.0f - tilt * 0.72f);
        const float highGain = tilt > 0.0f ? (1.0f + tilt * 0.85f) : (1.0f + tilt * 0.82f);
        const float compensation = 1.0f / std::sqrt (1.0f + distortAmount * 2.4f);

        for (int channel = 0; channel < channels; ++channel)
        {
            auto* samples = previewData->processedBuffer.getWritePointer (channel);
            float prevIn = 0.0f, dcPrevIn = 0.0f, dcPrevOut = 0.0f, toneState = 0.0f;
            for (int i = 0; i < outputLength; ++i)
            {
                const float dry = samples[i];
                const float midIn = 0.5f * (prevIn + dry);
                prevIn = dry;
                float wet = 0.5f * (shapeDistortV2 (midIn * driveGain, effects.distortTypeV2)
                                  + shapeDistortV2 (dry * driveGain, effects.distortTypeV2));
                const float dcOut = wet - dcPrevIn + 0.995f * dcPrevOut;
                dcPrevIn = wet;
                dcPrevOut = dcOut;
                wet = dcOut;
                toneState += (1.0f - tiltPole) * (wet - toneState);
                wet = toneState * lowGain + (wet - toneState) * highGain;
                samples[i] = (dry + (wet - dry) * distortAmount) * compensation;
            }
        }
    }

    if (requestIsStale())
        return;

    if (filterAmount > 0.0001f)
    {
        const double sr = source->sampleRate;
        const double cutoff = 20000.0 * std::pow (0.001, (double) filterAmount);
        const double safeCutoff = juce::jlimit (16.0, juce::jmin (20000.0, sr * 0.49), cutoff);
        const double g = std::tan (juce::MathConstants<double>::pi * safeCutoff / sr);
        const double resQ = juce::jlimit (0.5, 5.0, 0.5 * std::pow (10.0, (double) juce::jlimit (0.0f, 1.0f, effects.filterResonance)));
        const bool is24 = effects.filterSlope == 1;
        const double k1 = 1.0 / (is24 ? juce::jlimit (0.5, 5.0, 0.5412 * (resQ / 0.7071)) : resQ);
        const double k2 = 1.0 / juce::jlimit (0.5, 5.0, 1.3066 * (resQ / 0.7071));
        const double invD1 = 1.0 / (1.0 + g * k1 + g * g);
        const double invD2 = 1.0 / (1.0 + g * k2 + g * g);

        auto runStage = [g] (double x, double k, double invD, double& s1, double& s2, int type) -> double
        {
            const double hp = (x - (k + g) * s1 - s2) * invD;
            const double bp = g * hp + s1;
            s1 = std::tanh ((g * hp + bp) * 0.45) * (1.0 / 0.45);
            const double lp = g * bp + s2;
            s2 = g * bp + lp;
            const double notch = x - k * bp;
            switch (type)
            {
                case 1: return hp;
                case 2: return bp;
                case 3: return notch;
                default: return lp;
            }
        };

        for (int channel = 0; channel < channels; ++channel)
        {
            auto* samples = previewData->processedBuffer.getWritePointer (channel);
            double s1a = 0.0, s2a = 0.0, s1b = 0.0, s2b = 0.0;
            for (int i = 0; i < outputLength; ++i)
            {
                double y = runStage ((double) samples[i], k1, invD1, s1a, s2a, effects.filterType);
                if (is24)
                    y = runStage (y, k2, invD2, s1b, s2b, effects.filterType);
                samples[i] = (float) y;
            }
        }
    }

    // Fade the effected source before creating delay taps. The dry slice and
    // every echo then inherit click-free boundaries independently.
    const int fadeInSamples = juce::jmin (outputLength / 2,
                                         juce::jmax (4, (int) std::round (source->sampleRate * 0.004)));
    const int fadeOutSamples = juce::jmin (outputLength / 2,
                                          juce::jmax (8, (int) std::round (source->sampleRate * 0.010)));
    for (int channel = 0; channel < channels; ++channel)
    {
        auto* samples = previewData->processedBuffer.getWritePointer (channel);
        for (int i = 0; i < fadeInSamples; ++i)
        {
            const float t = (float) i / (float) juce::jmax (1, fadeInSamples - 1);
            samples[i] *= 0.5f * (1.0f - std::cos (juce::MathConstants<float>::pi * t));
        }
        for (int i = 0; i < fadeOutSamples; ++i)
        {
            const int sampleIndex = outputLength - fadeOutSamples + i;
            const float t = (float) (fadeOutSamples - 1 - i) / (float) juce::jmax (1, fadeOutSamples - 1);
            samples[sampleIndex] *= 0.5f * (1.0f - std::cos (juce::MathConstants<float>::pi * t));
        }
    }

    std::shared_ptr<NodeAudioData> delayData;
    CustomSamplerSound* delaySound = nullptr;
    if (delaySamples > 0)
    {
        int repeatCount = 1;
        float nextGain = delayAmount * delayFeedback;
        while (repeatCount < 8 && nextGain > 0.012f)
        {
            ++repeatCount;
            nextGain *= delayFeedback;
        }

        const int delayChannels = effects.delayPingPong ? juce::jmax (2, channels) : channels;
        // Capture only the musically relevant beginning of a sequenced hit.
        // Copying an entire long song slice once per feedback repeat was the
        // largest remaining CPU and memory spike.
        const int delayCaptureLength = juce::jmin (outputLength,
                                                   juce::jmax (2, (int) std::round (source->sampleRate * 2.0)));
        const int tailLength = delayCaptureLength + delaySamples * repeatCount;
        delayData = std::make_shared<NodeAudioData>();
        delayData->processedBuffer.setSize (delayChannels, tailLength);
        delayData->processedBuffer.clear();

        juce::AudioBuffer<float> delaySource (channels, delayCaptureLength);
        for (int channel = 0; channel < channels; ++channel)
            delaySource.copyFrom (channel, 0, previewData->processedBuffer, channel, 0, delayCaptureLength);

        const double delayCutoff = 18000.0 * std::pow (0.035, (double) delayFilter);
        const float delayPole = (float) std::exp (-juce::MathConstants<double>::twoPi
                                                   * delayCutoff / source->sampleRate);
        for (int repeat = 1; repeat <= repeatCount; ++repeat)
        {
            if (requestIsStale())
                return;

            // The wet filter sits inside the feedback path, so later repeats
            // become progressively darker like a conventional delay circuit.
            if (delayFilter > 0.0001f)
                for (int channel = 0; channel < channels; ++channel)
                {
                    auto* samples = delaySource.getWritePointer (channel);
                    float filtered = samples[0];
                    for (int i = 0; i < delayCaptureLength; ++i)
                    {
                        filtered = (1.0f - delayPole) * samples[i] + delayPole * filtered;
                        samples[i] = filtered;
                    }
                }

            const float echoGain = delayAmount * std::pow (delayFeedback, (float) (repeat - 1));
            if (effects.delayPingPong)
            {
                const int targetChannel = (repeat - 1) % 2;
                const float sourceMix = echoGain / (float) juce::jmax (1, channels);
                for (int sourceChannel = 0; sourceChannel < channels; ++sourceChannel)
                    delayData->processedBuffer.addFrom (targetChannel, delaySamples * repeat,
                                                         delaySource, sourceChannel, 0,
                                                         delayCaptureLength, sourceMix);
            }
            else
            {
                for (int channel = 0; channel < channels; ++channel)
                    delayData->processedBuffer.addFrom (channel, delaySamples * repeat,
                                                         delaySource, channel, 0,
                                                         delayCaptureLength, echoGain);
            }
        }

        if (requestIsStale())
            return;

        delaySound = new CustomSamplerSound ("__slice_delay__",
                                             delayData->processedBuffer,
                                             source->sampleRate,
                                             60,
                                             source->rootNote,
                                             0.001f,
                                             0.01f,
                                             1.0f,
                                             0.025f,
                                             juce::Decibels::decibelsToGain (source->volumeDb),
                                             effects.delayPingPong ? 0.0f : previewPan,
                                             0.0f,
                                             0.0f,
                                             false,
                                             true,
                                             false,
                                             0,
                                             tailLength);
    }

    auto* previewSound = new CustomSamplerSound ("__slice_preview__",
                                                  previewData->processedBuffer,
                                                  source->sampleRate,
                                                  60,
                                                  source->rootNote,
                                                  0.002f,
                                                  0.01f,
                                                  1.0f,
                                                  0.025f,
                                                  juce::Decibels::decibelsToGain (source->volumeDb),
                                                  previewPan,
                                                  0.0f,
                                                  0.0f,
                                                  false,
                                                  true,
                                                  false,
                                                  0,
                                                  outputLength);

    if (requestIsStale())
    {
        delete previewSound;
        delete delaySound;
        return;
    }

    // Commit the prepared sounds atomically. This is the only substantial
    // synth mutation and intentionally contains no allocation-heavy DSP.
    const juce::ScopedLock sl (audioLock);
    if (requestIsStale())
    {
        delete previewSound;
        delete delaySound;
        return;
    }

    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* voice = dynamic_cast<CustomSamplerVoice*> (synth.getVoice (i)))
            if (voice->getPlayingNodeId() == "__slice_preview__")
                voice->stopForPreview();

    // Old preview sounds remain owned until their six millisecond tail has
    // completed. Removing them first would leave a fading voice with a stale
    // sound pointer and reintroduce a click.
    for (int i = synth.getNumSounds() - 1; i >= 0; --i)
        if (auto* sound = dynamic_cast<CustomSamplerSound*> (synth.getSound (i).get()))
            if (sound->nodeId == "__slice_preview__" || sound->nodeId == "__slice_delay__")
            {
                bool inUse = false;
                for (int voiceIndex = 0; voiceIndex < synth.getNumVoices(); ++voiceIndex)
                    if (auto* voice = dynamic_cast<CustomSamplerVoice*> (synth.getVoice (voiceIndex)))
                        inUse = inUse || voice->isPlayingSound (sound);

                if (! inUse)
                {
                    previewBuffers.erase (sound);
                    synth.removeSound (i);
                }
            }

    if (delaySound != nullptr)
    {
        synth.addSound (delaySound);
        previewBuffers[delaySound] = delayData;
    }
    synth.addSound (previewSound);
    previewBuffers[previewSound] = previewData;

    CustomSamplerVoice* voiceToUse = nullptr;
    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* voice = dynamic_cast<CustomSamplerVoice*> (synth.getVoice (i)))
            if (! voice->isVoiceActive()) { voiceToUse = voice; break; }

    if (voiceToUse == nullptr && synth.getNumVoices() > 0)
        voiceToUse = dynamic_cast<CustomSamplerVoice*> (synth.getVoice (0));

    if (voiceToUse != nullptr)
        synth.startVoice (voiceToUse, previewSound, 1, source->rootNote, 0.95f);

    // Delay owns another voice and is deliberately not stopped by the next
    // sequencer step. New dry slices stay monophonic while existing echoes
    // decay independently according to feedback.
    if (delaySound != nullptr)
    {
        CustomSamplerVoice* delayVoice = nullptr;
        for (int i = 0; i < synth.getNumVoices(); ++i)
            if (auto* voice = dynamic_cast<CustomSamplerVoice*> (synth.getVoice (i)))
                if (! voice->isVoiceActive()) { delayVoice = voice; break; }

        if (delayVoice != nullptr)
            synth.startVoice (delayVoice, delaySound, 1, source->rootNote, 0.95f);
    }
}

void SamplerAudioProcessor::stopDrySlicePreview()
{
    previewRequestSequence.fetch_add (1, std::memory_order_release);
    previewThreadPool.removeAllJobs (false, 0);
    const juce::ScopedLock sl (audioLock);
    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* voice = dynamic_cast<CustomSamplerVoice*> (synth.getVoice (i)))
            if (voice->getPlayingNodeId() == "__slice_preview__")
                voice->stopForPreview();
}

void SamplerAudioProcessor::stopSlicePreview()
{
    stopDrySlicePreview();
    const juce::ScopedLock sl (audioLock);
    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* voice = dynamic_cast<CustomSamplerVoice*> (synth.getVoice (i)))
            if (voice->getPlayingNodeId() == "__slice_delay__")
                voice->stopForPreview();
}

void SamplerAudioProcessor::setNodeParameter (const juce::String& nodeId, const juce::String& paramID, float newValue)
{
    const juce::ScopedLock sl (audioLock);
    auto it = nodeMap.find (nodeId);
    if (it == nodeMap.end() || it->second == nullptr)
        return;

    auto data = it->second;
    const bool isLiveLoopEdit = paramID == "loop" || paramID == "loopMode"
                             || paramID == "loopStart" || paramID == "loopEnd"
                             || paramID == "playMode";
    const bool isLivePerformanceEdit = paramID == "volume" || paramID == "pan"
                                    || paramID == "semitone" || paramID == "fine";

    if (paramID == "attack")       data->attackSecs = newValue;
    else if (paramID == "decay")   data->decaySecs = newValue;
    else if (paramID == "sustain") data->sustainLevel = newValue;
    else if (paramID == "release") data->releaseSecs = newValue;
    else if (paramID == "rootNote") data->rootNote = juce::jlimit (0, 127, (int) std::round (newValue));
    else if (paramID == "loop")
    {
        data->isLooping = (newValue > 0.5f);
        data->playbackMode = data->isLooping ? 0 : 2;
    }
    else if (paramID == "playMode")
    {
        data->playbackMode = juce::jlimit (0, 2, (int) std::round (newValue));
        data->isLooping = data->playbackMode == 0;
    }
    else if (paramID == "loopMode") data->isPingPong = (newValue > 0.5f);
    else if (paramID == "volume")   data->volumeDb = juce::jlimit (-60.0f, 6.0f, newValue);
    else if (paramID == "pan")      data->pan = juce::jlimit (-1.0f, 1.0f, newValue);
    else if (paramID == "semitone") data->semitoneOffset = juce::jlimit (-24.0f, 24.0f, newValue);
    else if (paramID == "fine")     data->fineCents = juce::jlimit (-100.0f, 100.0f, newValue);
    else if (paramID == "reverse")  data->isReversed = (newValue > 0.5f);
    else if (paramID == "start")    data->startRatio = juce::jlimit (0.0f, 0.9999f, newValue);
    else if (paramID == "end")      data->endRatio = juce::jlimit (0.0001f, 1.0f, newValue);
    else if (paramID == "loopStart") data->loopStartRatio = newValue;
    else if (paramID == "loopEnd")   data->loopEndRatio = newValue;
    else if (paramID == "length")   data->endRatio = juce::jlimit (data->startRatio + 0.0001f, 1.0f, data->startRatio + newValue);

    data->endRatio = juce::jmax (data->startRatio + 0.0001f, data->endRatio);
    const float loopWidth = juce::jmin (0.0005f, data->endRatio - data->startRatio);
    data->loopStartRatio = juce::jlimit (data->startRatio, data->endRatio - loopWidth, data->loopStartRatio);
    data->loopEndRatio = juce::jlimit (data->loopStartRatio + loopWidth, data->endRatio, data->loopEndRatio);

    if (isLiveLoopEdit)
        updateLoopSettingsForNode (nodeId);
    else if (isLivePerformanceEdit)
        updatePerformanceSettingsForNode (nodeId);
    else
        updateSamplerSoundForNode (nodeId);
}

void SamplerAudioProcessor::setNodeVisualState (const juce::String& nodeId, float x, float y, double seed, int type, int palette,
                                                float shapeRotation, const juce::String& shapeMemoryJson, const juce::String& slicesJson)
{
    const juce::ScopedLock sl (audioLock);
    auto it = nodeMap.find (nodeId);
    if (it == nodeMap.end() || it->second == nullptr)
        return;

    auto& data = *it->second;
    data.uiX = x;
    data.uiY = y;
    data.visualSeed = seed;
    data.organismType = juce::jlimit (0, 3, type);
    data.paletteIndex = juce::jlimit (0, 3, palette);
    data.shapeRotation = shapeRotation;
    data.shapeMemoryJson = shapeMemoryJson;
    if (slicesJson.isNotEmpty())
        data.slicesJson = slicesJson;
}

juce::Array<juce::var> SamplerAudioProcessor::getActiveVoicePlayheads()
{
    const juce::ScopedLock sl (audioLock);
    juce::Array<juce::var> result;

    if (realtimeVoice.active && realtimeVoice.source != nullptr)
    {
        const double total = juce::jmax (1, realtimeVoice.source->rawBuffer.getNumSamples());
        juce::DynamicObject::Ptr item = new juce::DynamicObject();
        item->setProperty ("nodeId", realtimeVoice.nodeId);
        item->setProperty ("position", juce::jlimit (0.0, 1.0, realtimeVoice.position / total));
        item->setProperty ("start", juce::jlimit (0.0, 1.0, realtimeVoice.startPosition / total));
        item->setProperty ("end", juce::jlimit (0.0, 1.0, realtimeVoice.endPosition / total));
        item->setProperty ("slot", realtimeVoice.slot == 'A' ? "A" : realtimeVoice.slot == 'B' ? "B" : realtimeVoice.slot == 'C' ? "C" : "");
        item->setProperty ("reverse", realtimeVoice.effects.reverseOn && ! realtimeVoice.partialReverseForward);
        item->setProperty ("native", true);
        result.add (juce::var (item.get()));
    }

    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        auto* voice = dynamic_cast<CustomSamplerVoice*> (synth.getVoice (i));
        if (voice == nullptr || ! voice->isActiveForPlayhead())
            continue;

        const auto nodeId = voice->getPlayingNodeId();
        auto it = nodeMap.find (nodeId);
        if (it == nodeMap.end() || it->second == nullptr)
            continue;

        const auto& node = *it->second;
        const int processedLength = juce::jmax (1, node.processedBuffer.getNumSamples());
        const double processedRatio = juce::jlimit (0.0, 1.0, voice->getSourcePosition() / processedLength);
        const double trimRange = juce::jmax (0.0001, (double) node.endRatio - node.startRatio);
        const double sourceRatio = node.isReversed
            ? node.endRatio - processedRatio * trimRange
            : node.startRatio + processedRatio * trimRange;

        juce::DynamicObject::Ptr item = new juce::DynamicObject();
        item->setProperty ("nodeId", nodeId);
        item->setProperty ("note", voice->getPlayingMidiNote());
        item->setProperty ("position", sourceRatio);
        item->setProperty ("order", juce::String (voice->getStartSequence()));
        result.add (juce::var (item.get()));
    }

    return result;
}

static SamplerAudioProcessor::NodeMetadata makeNodeMetadata (const SamplerAudioProcessor::NodeAudioData& source)
{
    SamplerAudioProcessor::NodeMetadata meta;
    meta.id = source.id;
    meta.name = source.name;
    meta.sampleRate = source.sampleRate;
    meta.durationSeconds = source.durationSeconds;
    meta.channelCount = source.rawBuffer.getNumChannels();
    meta.rootNote = source.rootNote;
    meta.playbackMode = source.playbackMode;
    meta.startRatio = source.startRatio;
    meta.endRatio = source.endRatio;
    meta.loopStartRatio = source.loopStartRatio;
    meta.loopEndRatio = source.loopEndRatio;
    meta.attackSecs = source.attackSecs;
    meta.decaySecs = source.decaySecs;
    meta.sustainLevel = source.sustainLevel;
    meta.releaseSecs = source.releaseSecs;
    meta.volumeDb = source.volumeDb;
    meta.pan = source.pan;
    meta.semitoneOffset = source.semitoneOffset;
    meta.fineCents = source.fineCents;
    meta.isLooping = source.isLooping;
    meta.isPingPong = source.isPingPong;
    meta.isReversed = source.isReversed;
    meta.isMissing = source.isMissing;
    meta.uiX = source.uiX;
    meta.uiY = source.uiY;
    meta.visualSeed = source.visualSeed;
    meta.organismType = source.organismType;
    meta.paletteIndex = source.paletteIndex;
    meta.shapeRotation = source.shapeRotation;
    meta.shapeMemoryJson = source.shapeMemoryJson;
    meta.slicesJson = source.slicesJson;
    meta.waveformPeaks = source.waveformPeaks;
    meta.waveformTexture = source.waveformTexture;
    meta.waveformLowBand = source.waveformLowBand;
    meta.waveformMidBand = source.waveformMidBand;
    meta.waveformHighBand = source.waveformHighBand;
    return meta;
}

SamplerAudioProcessor::NodeMetadata SamplerAudioProcessor::getNodeMetadata (const juce::String& nodeId) const
{
    const juce::ScopedLock sl (audioLock);
    auto it = nodeMap.find (nodeId);
    if (it != nodeMap.end() && it->second != nullptr)
        return makeNodeMetadata (*(it->second));
    return {};
}

juce::Array<SamplerAudioProcessor::NodeMetadata> SamplerAudioProcessor::getAllNodeMetadata() const
{
    const juce::ScopedLock sl (audioLock);
    juce::Array<NodeMetadata> nodes;
    for (const auto& entry : nodeMap)
        if (entry.second != nullptr)
            nodes.add (makeNodeMetadata (*entry.second));
    return nodes;
}

juce::String SamplerAudioProcessor::getLastNodeId() const
{
    const juce::ScopedLock sl (audioLock);
    return nodeMap.empty() ? juce::String() : nodeMap.rbegin()->first;
}

void SamplerAudioProcessor::generateWaveformAnalysis (const juce::AudioBuffer<float>& buffer,
                                                      double sampleRate,
                                                      juce::Array<juce::var>& peaks,
                                                      juce::Array<juce::var>& texture,
                                                      juce::Array<juce::var>& lowBand,
                                                      juce::Array<juce::var>& midBand,
                                                      juce::Array<juce::var>& highBand)
{
    peaks.clear();
    texture.clear();
    lowBand.clear();
    midBand.clear();
    highBand.clear();

    const int totalSamples = buffer.getNumSamples();
    const int channels = buffer.getNumChannels();
    if (totalSamples <= 1 || channels <= 0)
        return;

    const double sr = sampleRate > 1000.0 ? sampleRate : 44100.0;
    const int numBuckets = juce::jmin (16384, totalSamples);

    peaks.ensureStorageAllocated (numBuckets * 2);
    texture.ensureStorageAllocated (numBuckets);
    lowBand.ensureStorageAllocated (numBuckets);
    midBand.ensureStorageAllocated (numBuckets);
    highBand.ensureStorageAllocated (numBuckets);

    // SVF filter coefficients for acoustic band splitting
    const double k = 1.41421356; // Q = 0.7071 Butterworth flat response

    // Low-pass at 220 Hz for Kick & Sub energy
    const double gLp = std::tan (juce::MathConstants<double>::pi * juce::jlimit (20.0, sr * 0.45, 220.0) / sr);
    const double a1Lp = 1.0 / (1.0 + gLp * (gLp + k));
    const double a2Lp = gLp * a1Lp;
    const double a3Lp = gLp * a2Lp;

    // High-pass at 4500 Hz for Hats, Shakers, and Top-end Sizzle
    const double gHp = std::tan (juce::MathConstants<double>::pi * juce::jlimit (20.0, sr * 0.45, 4500.0) / sr);
    const double a1Hp = 1.0 / (1.0 + gHp * (gHp + k));
    const double a2Hp = gHp * a1Hp;
    const double a3Hp = gHp * a2Hp;

    std::vector<double> s1Lp ((size_t) channels, 0.0), s2Lp ((size_t) channels, 0.0);
    std::vector<double> s1Hp ((size_t) channels, 0.0), s2Hp ((size_t) channels, 0.0);

    for (int bucket = 0; bucket < numBuckets; ++bucket)
    {
        const int startSample = (int) (((std::int64_t) bucket * totalSamples) / numBuckets);
        const int endSample = juce::jmax (startSample + 1,
            (int) (((std::int64_t) (bucket + 1) * totalSamples) / numBuckets));
        const int count = endSample - startSample;

        float minVal = 1.0f;
        float maxVal = -1.0f;
        double lowSumSq = 0.0;
        double midSumSq = 0.0;
        double highSumSq = 0.0;
        double magnitude = 0.0;
        double derivative = 0.0;
        double crossings = 0.0;
        int measured = 0;

        for (int ch = 0; ch < channels; ++ch)
        {
            const float* samples = buffer.getReadPointer (ch);
            for (int s = startSample; s < endSample && s < totalSamples; ++s)
            {
                const float current = samples[s];
                minVal = juce::jmin (minVal, current);
                maxVal = juce::jmax (maxVal, current);

                if (s > 0)
                {
                    const float prev = samples[s - 1];
                    magnitude += std::abs (current) + std::abs (prev);
                    derivative += std::abs (current - prev);
                    crossings += (current >= 0.0f) != (prev >= 0.0f) ? 1.0 : 0.0;
                    ++measured;
                }

                // 2-pole SVF Lowpass (Kick/Bass)
                const double v3Lp = (double) current - s2Lp[(size_t) ch];
                const double v1Lp = a1Lp * s1Lp[(size_t) ch] + a2Lp * v3Lp;
                const double v2Lp = s2Lp[(size_t) ch] + a2Lp * s1Lp[(size_t) ch] + a3Lp * v3Lp;
                s1Lp[(size_t) ch] = 2.0 * v1Lp - s1Lp[(size_t) ch];
                s2Lp[(size_t) ch] = 2.0 * v2Lp - s2Lp[(size_t) ch];
                const double lp = v2Lp;

                // 2-pole SVF Highpass (Hat/Sizzle)
                const double v3Hp = (double) current - s2Hp[(size_t) ch];
                const double v1Hp = a1Hp * s1Hp[(size_t) ch] + a2Hp * v3Hp;
                const double v2Hp = s2Hp[(size_t) ch] + a2Hp * s1Hp[(size_t) ch] + a3Hp * v3Hp;
                s1Hp[(size_t) ch] = 2.0 * v1Hp - s1Hp[(size_t) ch];
                s2Hp[(size_t) ch] = 2.0 * v2Hp - s2Hp[(size_t) ch];
                const double hp = (double) current - k * v1Hp - v2Hp;

                // Mid-band (Snare/Clap/Percussion body)
                const double mid = (double) current - lp - hp;

                lowSumSq += lp * lp;
                midSumSq += mid * mid;
                highSumSq += hp * hp;
            }
        }

        peaks.add (minVal);
        peaks.add (maxVal);

        const double denom = juce::jmax (1, count * channels);
        const double lowRms = std::sqrt (lowSumSq / denom);
        const double midRms = std::sqrt (midSumSq / denom);
        const double highRms = std::sqrt (highSumSq / denom);

        lowBand.add ((float) lowRms);
        midBand.add ((float) midRms);
        highBand.add ((float) highRms);

        const double roughness = derivative / juce::jmax (1.0e-9, magnitude);
        const double crossingRate = crossings / juce::jmax (1, measured);
        texture.add ((float) juce::jlimit (0.0, 1.0, roughness * 2.4 + crossingRate * 1.8));
    }
}

juce::Array<juce::var> SamplerAudioProcessor::generateWaveformPeaks (const juce::AudioBuffer<float>& buffer)
{
    juce::Array<juce::var> peaks, texture, low, mid, high;
    generateWaveformAnalysis (buffer, 44100.0, peaks, texture, low, mid, high);
    return peaks;
}

juce::Array<juce::var> SamplerAudioProcessor::generateWaveformTexture (const juce::AudioBuffer<float>& buffer)
{
    juce::Array<juce::var> peaks, texture, low, mid, high;
    generateWaveformAnalysis (buffer, 44100.0, peaks, texture, low, mid, high);
    return texture;
}

void SamplerAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    const auto savedSequencerState = getSequencerState();
    const juce::ScopedLock sl (audioLock);
    juce::ValueTree state ("ScrapBrainSamplerScene");
    state.setProperty ("version", 5, nullptr);
    state.setProperty ("activeNodeId", activeNodeId, nullptr);
    state.setProperty ("sequencerState", savedSequencerState, nullptr);
    state.addChild (apvts.copyState(), -1, nullptr);

    for (const auto& entry : nodeMap)
    {
        if (entry.second == nullptr)
            continue;

        const auto& node = *entry.second;
        juce::ValueTree item ("Node");
        item.setProperty ("id", node.id, nullptr);
        item.setProperty ("name", node.name, nullptr);
        item.setProperty ("sourceFilePath", node.sourceFilePath, nullptr);
        item.setProperty ("startRatio", node.startRatio, nullptr);
        item.setProperty ("endRatio", node.endRatio, nullptr);
        item.setProperty ("loopStartRatio", node.loopStartRatio, nullptr);
        item.setProperty ("loopEndRatio", node.loopEndRatio, nullptr);
        item.setProperty ("attackSecs", node.attackSecs, nullptr);
        item.setProperty ("decaySecs", node.decaySecs, nullptr);
        item.setProperty ("sustainLevel", node.sustainLevel, nullptr);
        item.setProperty ("releaseSecs", node.releaseSecs, nullptr);
        item.setProperty ("volumeDb", node.volumeDb, nullptr);
        item.setProperty ("pan", node.pan, nullptr);
        item.setProperty ("semitoneOffset", node.semitoneOffset, nullptr);
        item.setProperty ("fineCents", node.fineCents, nullptr);
        item.setProperty ("rootNote", node.rootNote, nullptr);
        item.setProperty ("playbackMode", node.playbackMode, nullptr);
        item.setProperty ("isLooping", node.isLooping, nullptr);
        item.setProperty ("isPingPong", node.isPingPong, nullptr);
        item.setProperty ("isReversed", node.isReversed, nullptr);
        item.setProperty ("uiX", node.uiX, nullptr);
        item.setProperty ("uiY", node.uiY, nullptr);
        item.setProperty ("visualSeed", node.visualSeed, nullptr);
        item.setProperty ("organismType", node.organismType, nullptr);
        item.setProperty ("paletteIndex", node.paletteIndex, nullptr);
        item.setProperty ("shapeRotation", node.shapeRotation, nullptr);
        item.setProperty ("shapeMemoryJson", node.shapeMemoryJson, nullptr);
        item.setProperty ("slicesJson", node.slicesJson, nullptr);
        if (node.rawBuffer.getNumSamples() > 0 && node.rawBuffer.getNumChannels() > 0)
        {
            juce::MemoryBlock embeddedAudio;
            auto* stream = new juce::MemoryOutputStream (embeddedAudio, false);
            juce::WavAudioFormat wav;
            std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (
                stream, node.sampleRate, (unsigned int) node.rawBuffer.getNumChannels(), 24, {}, 0));
            if (writer != nullptr)
            {
                writer->writeFromAudioSampleBuffer (node.rawBuffer, 0, node.rawBuffer.getNumSamples());
                writer.reset();
                item.setProperty ("embeddedAudio", juce::Base64::toBase64 (embeddedAudio.getData(), embeddedAudio.getSize()), nullptr);
            }
            else
            {
                delete stream;
            }
        }
        state.addChild (item, -1, nullptr);
    }

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void SamplerAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml == nullptr)
        return;

    auto state = juce::ValueTree::fromXml (*xml);
    if (! state.hasType ("ScrapBrainSamplerScene"))
        return;

    auto parameterState = state.getChildWithName (apvts.state.getType());
    if (parameterState.isValid())
        apvts.replaceState (parameterState);

    const auto restoredSequencerState = state.getProperty ("sequencerState").toString();
    if (restoredSequencerState.isNotEmpty())
        setSequencerState (restoredSequencerState);

    {
        const juce::ScopedLock sl (audioLock);
        synth.allNotesOff (0, false);
        synth.clearSounds();
        nodeMap.clear();
        activeNodeId.clear();
    }

    for (int i = 0; i < state.getNumChildren(); ++i)
    {
        auto item = state.getChild (i);
        if (! item.hasType ("Node"))
            continue;

        const auto nodeId = item.getProperty ("id").toString();
        if (nodeId.isEmpty())
            continue;

        const auto sourcePath = item.getProperty ("sourceFilePath").toString();
        const auto applyState = [&] (NodeAudioData& node)
        {
            node.name = item.getProperty ("name", node.name).toString();
            node.sourceFilePath = sourcePath;
            node.startRatio = (float) item.getProperty ("startRatio", node.startRatio);
            node.endRatio = (float) item.getProperty ("endRatio", node.endRatio);
            node.loopStartRatio = (float) item.getProperty ("loopStartRatio", node.loopStartRatio);
            node.loopEndRatio = (float) item.getProperty ("loopEndRatio", node.loopEndRatio);
            node.startRatio = juce::jlimit (0.0f, 0.9999f, node.startRatio);
            node.endRatio = juce::jlimit (node.startRatio + 0.0001f, 1.0f, node.endRatio);
            const float restoredLoopWidth = juce::jmin (0.0005f, node.endRatio - node.startRatio);
            node.loopStartRatio = juce::jlimit (node.startRatio, node.endRatio - restoredLoopWidth, node.loopStartRatio);
            node.loopEndRatio = juce::jlimit (node.loopStartRatio + restoredLoopWidth, node.endRatio, node.loopEndRatio);
            node.attackSecs = (float) item.getProperty ("attackSecs", node.attackSecs);
            node.decaySecs = (float) item.getProperty ("decaySecs", node.decaySecs);
            node.sustainLevel = (float) item.getProperty ("sustainLevel", node.sustainLevel);
            node.releaseSecs = (float) item.getProperty ("releaseSecs", node.releaseSecs);
            node.volumeDb = (float) item.getProperty ("volumeDb", node.volumeDb);
            node.pan = (float) item.getProperty ("pan", node.pan);
            node.semitoneOffset = (float) item.getProperty ("semitoneOffset", node.semitoneOffset);
            node.fineCents = (float) item.getProperty ("fineCents", node.fineCents);
            node.rootNote = (int) item.getProperty ("rootNote", node.rootNote);
            node.isLooping = (bool) item.getProperty ("isLooping", node.isLooping);
            node.playbackMode = item.hasProperty ("playbackMode")
                ? juce::jlimit (0, 2, (int) item.getProperty ("playbackMode"))
                : (node.isLooping ? 0 : 2);
            node.isLooping = node.playbackMode == 0;
            node.isPingPong = (bool) item.getProperty ("isPingPong", node.isPingPong);
            node.isReversed = (bool) item.getProperty ("isReversed", node.isReversed);
            node.uiX = (float) item.getProperty ("uiX", 0.0f);
            node.uiY = (float) item.getProperty ("uiY", 0.0f);
            node.visualSeed = (double) item.getProperty ("visualSeed", 0.0);
            node.organismType = (int) item.getProperty ("organismType", 0);
            node.paletteIndex = (int) item.getProperty ("paletteIndex", 0);
            node.shapeRotation = (float) item.getProperty ("shapeRotation", 0.0f);
            node.shapeMemoryJson = item.getProperty ("shapeMemoryJson", node.shapeMemoryJson).toString();
            node.slicesJson = item.getProperty ("slicesJson", node.slicesJson).toString();
        };

        const juce::File source (sourcePath);
        if (source.existsAsFile() && loadAudioFileForNode (nodeId, source))
        {
            auto restored = nodeMap.find (nodeId);
            if (restored != nodeMap.end() && restored->second != nullptr)
            {
                applyState (*restored->second);
                restored->second->isMissing = false;
                updateSamplerSoundForNode (nodeId);
            }
        }
        else if (const auto embedded = item.getProperty ("embeddedAudio").toString(); embedded.isNotEmpty())
        {
            juce::MemoryOutputStream decoded;
            if (juce::Base64::convertFromBase64 (decoded, embedded)
                && loadAudioFromMemoryForNode (nodeId, decoded.getData(), decoded.getDataSize(), item.getProperty ("name", "restored.wav").toString()))
            {
                auto restored = nodeMap.find (nodeId);
                if (restored != nodeMap.end() && restored->second != nullptr)
                {
                    applyState (*restored->second);
                    restored->second->isMissing = false;
                    updateSamplerSoundForNode (nodeId);
                }
            }
        }
        else
        {
            auto missing = std::make_shared<NodeAudioData>();
            missing->id = nodeId;
            applyState (*missing);
            missing->isMissing = true;
            const juce::ScopedLock sl (audioLock);
            nodeMap[nodeId] = missing;
        }
    }

    activeNodeId = state.getProperty ("activeNodeId").toString();
    if (nodeMap.find (activeNodeId) == nodeMap.end())
        activeNodeId = nodeMap.empty() ? juce::String() : nodeMap.begin()->first;

    if (activeNodeId.isNotEmpty())
        selectActiveNode (activeNodeId);
}

// ============================================================================
// Offline DRM & Base-36 License Validation (Dodo Payments Entitlements)
// ============================================================================
static constexpr uint64_t WHORL_BASE36_MAX = 36ULL * 36ULL * 36ULL * 36ULL; // 1,679,616
static constexpr uint64_t WHORL_LICENSE_SALT = 0x5748524cULL; // 'WHRL'

static int parseBase36Char (juce::juce_wchar c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
    if (c >= 'a' && c <= 'z') return c - 'a' + 10;
    return -1;
}

static int64_t parseBase36Block (const juce::String& block)
{
    if (block.length() != 4) return -1;
    int64_t val = 0;
    for (int i = 0; i < 4; ++i)
    {
        int d = parseBase36Char (block[i]);
        if (d < 0) return -1;
        val = val * 36 + d;
    }
    return val;
}

juce::File SamplerAudioProcessor::getLicenseFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Scrap Brain Audio")
        .getChildFile ("WHORL")
        .getChildFile ("whorl.license");
}

bool SamplerAudioProcessor::verifyLicenseKeyString (const juce::String& rawKey)
{
    juce::String clean = rawKey.trim().toUpperCase().removeCharacters (" -_");
    if (clean.startsWith ("WHORL"))
        clean = clean.substring (5);

    // 1. 3-Block Dodo Payments Format (WHORL-p1-p2-p3 -> 12 characters)
    if (clean.length() == 12)
    {
        int64_t g1 = parseBase36Block (clean.substring (0, 4));
        int64_t g2 = parseBase36Block (clean.substring (4, 8));
        int64_t g3 = parseBase36Block (clean.substring (8, 12));

        if (g1 < 0 || g2 < 0 || g3 < 0)
            return false;

        int64_t expectedG3 = (g1 * 7919 + g2 * 6271 + WHORL_LICENSE_SALT) % WHORL_BASE36_MAX;
        return g3 == expectedG3;
    }

    // 2. 4-Block Format (WHORL-p1-p2-p3-p4 -> 16 characters)
    if (clean.length() == 16)
    {
        int64_t g1 = parseBase36Block (clean.substring (0, 4));
        int64_t g2 = parseBase36Block (clean.substring (4, 8));
        int64_t g3 = parseBase36Block (clean.substring (8, 12));
        int64_t g4 = parseBase36Block (clean.substring (12, 16));

        if (g1 < 0 || g2 < 0 || g3 < 0 || g4 < 0)
            return false;

        int64_t expectedG4 = (g1 * 7919 + g2 * 6271 + g3 * 3571 + WHORL_LICENSE_SALT) % WHORL_BASE36_MAX;
        return g4 == expectedG4;
    }

    return false;
}

void SamplerAudioProcessor::initializeLicenseState()
{
    const auto file = getLicenseFile();
    if (file.existsAsFile())
    {
        const juce::String key = file.loadFileAsString().trim();
        if (verifyLicenseKeyString (key))
        {
            activeLicenseKey = key;
            isLicensed.store (true, std::memory_order_release);
            return;
        }
    }
    activeLicenseKey.clear();
    isLicensed.store (false, std::memory_order_release);
}

juce::String SamplerAudioProcessor::getRegisteredLicenseKey() const
{
    return activeLicenseKey;
}

bool SamplerAudioProcessor::setAndVerifyLicenseKey (const juce::String& key)
{
    if (verifyLicenseKeyString (key))
    {
        activeLicenseKey = key.trim().toUpperCase();
        const auto file = getLicenseFile();
        file.getParentDirectory().createDirectory();
        file.replaceWithText (activeLicenseKey);
        isLicensed.store (true, std::memory_order_release);
        return true;
    }
    return false;
}

void SamplerAudioProcessor::deactivateLicense()
{
    activeLicenseKey.clear();
    const auto file = getLicenseFile();
    if (file.existsAsFile())
        file.deleteFile();
    isLicensed.store (false, std::memory_order_release);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SamplerAudioProcessor();
}
