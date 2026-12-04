#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <map>
#include <array>
#include <vector>
#include <atomic>
#include <cstdint>
#include <mutex>

class CustomSamplerSound : public juce::SynthesiserSound
{
public:
    CustomSamplerSound (const juce::String& nodeIdToUse,
                        const juce::AudioBuffer<float>& bufferToUse,
                        double sampleRateToUse,
                        int targetNoteToUse,
                        int midiRootNoteToUse,
                        float attack,
                        float decay,
                        float sustain,
                        float release,
                        float volumeGainToUse,
                        float panToUse,
                        float semitoneToUse,
                        float fineCentsToUse,
                        bool loop,
                        bool oneShot,
                        bool pingPong,
                        int loopStart,
                        int loopEnd)
        : nodeId (nodeIdToUse),
          buffer (bufferToUse),
          sampleRate (sampleRateToUse),
          targetNote (targetNoteToUse),
          rootNote (midiRootNoteToUse),
          attackSecs (attack),
          decaySecs (decay),
          sustainLevel (sustain),
          releaseSecs (release),
          volumeGain (volumeGainToUse),
          pan (panToUse),
          semitoneOffset (semitoneToUse),
          fineCents (fineCentsToUse),
          isLooping (loop),
          isOneShot (oneShot),
          isPingPong (pingPong),
          loopStartSample (loopStart),
          loopEndSample (loopEnd)
    {}

    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }

    juce::String nodeId;
    const juce::AudioBuffer<float>& buffer;
    double sampleRate;
    int targetNote = 60;
    int rootNote = 60;
    float attackSecs = 0.001f;
    float decaySecs = 0.5f;
    float sustainLevel = 1.0f;
    float releaseSecs = 0.3f;
    float volumeGain = 1.0f;
    float pan = 0.0f;
    float semitoneOffset = 0.0f;
    float fineCents = 0.0f;
    bool isLooping = false;
    bool isOneShot = false;
    bool isPingPong = false;
    int loopStartSample = 0;
    int loopEndSample = 0;
};

class CustomSamplerVoice : public juce::SynthesiserVoice
{
public:
    enum class ADSRState { Idle, Attack, Decay, Sustain, Release };

    CustomSamplerVoice() {}

    bool canPlaySound (juce::SynthesiserSound* sound) override
    {
        return dynamic_cast<CustomSamplerSound*> (sound) != nullptr;
    }

    void startNote (int midiNoteNumber, float velocity, juce::SynthesiserSound* sound, int) override
    {
        if (auto* samplerSound = dynamic_cast<CustomSamplerSound*> (sound))
        {
            playingSound = samplerSound;
            currentMidiNote = midiNoteNumber;
            currentVelocity = velocity;
            voiceVolumeGain = samplerSound->volumeGain;
            voicePan = samplerSound->pan;
            isOneShot = samplerSound->isOneShot;

            double pitchRatio = std::pow (2.0, ((midiNoteNumber - samplerSound->rootNote)
                                                + samplerSound->semitoneOffset
                                                + samplerSound->fineCents / 100.0) / 12.0);
            sourceSamplePosition = 0.0;
            pitchIncrement = pitchRatio * (samplerSound->sampleRate / getSampleRate());

            double sr = getSampleRate();
            if (sr <= 0.0) sr = 44100.0;

            float safeAttack = std::max (0.0005f, samplerSound->attackSecs);
            float safeDecay = std::max (0.005f, samplerSound->decaySecs);
            float safeRelease = std::max (0.005f, samplerSound->releaseSecs);

            attackSamples = std::max (1.0, (double) safeAttack * sr);
            decaySamples = std::max (1.0, (double) safeDecay * sr);
            releaseSamples = std::max (1.0, (double) safeRelease * sr);
            phaseSample = 0.0;
            isLooping = samplerSound->isLooping;
            isPingPong = samplerSound->isPingPong;
            playbackDirection = 1;
            startSequence = ++globalStartSequence;
            loopStartSample = juce::jlimit (0, juce::jmax (0, samplerSound->buffer.getNumSamples() - 2), samplerSound->loopStartSample);
            loopEndSample = juce::jlimit (loopStartSample + 1, samplerSound->buffer.getNumSamples(), samplerSound->loopEndSample);
            const int loopLength = loopEndSample - loopStartSample;
            loopCrossfadeSamples = isLooping
                ? juce::jlimit (0, loopLength / 3, (int) std::round (samplerSound->sampleRate * 0.008))
                : 0;

            envLevel = 0.0;
            releaseStartLevel = 0.0;
            envState = ADSRState::Attack;
        }
    }

    void detachSound()
    {
        clearCurrentNote();
        playingSound = nullptr;
        envState = ADSRState::Idle;
    }

    // Preview steps are intentionally monophonic. Let a tiny tail finish
    // before the next preview voice starts, rather than cutting at a non-zero
    // waveform point.
    void stopForPreview()
    {
        if (playingSound != nullptr)
        {
            isOneShot = false;
            beginRelease (0.006);
        }
    }

    bool isPlayingSound (const CustomSamplerSound* sound) const
    {
        return playingSound == sound && envState != ADSRState::Idle;
    }

    void stopNote (float, bool allowTailOff) override
    {
        // JUCE uses allowTailOff == false when a voice is stolen. The old
        // implementation ignored that flag, leaving the voice's custom
        // state alive while Synthesiser reassigned it.
        if (! allowTailOff)
        {
            clearCurrentNote();
            playingSound = nullptr;
            envState = ADSRState::Idle;
            return;
        }

        if (isOneShot && playingSound != nullptr)
            return;

        if (playingSound != nullptr)
        {
            beginRelease();
        }
        else
        {
            detachSound();
        }
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void updateLoopSettings (bool shouldLoop, bool shouldPingPong, int newStart, int newEnd, double sourceRate)
    {
        if (playingSound == nullptr) return;
        const int sampleCount = playingSound->buffer.getNumSamples();
        if (sampleCount < 2) return;
        const bool wasPingPong = isPingPong;
        isLooping = shouldLoop;
        isPingPong = shouldPingPong;
        if (!isLooping || !isPingPong || !wasPingPong)
            playbackDirection = 1;
        loopStartSample = juce::jlimit (0, juce::jmax (0, sampleCount - 2), newStart);
        loopEndSample = juce::jlimit (loopStartSample + 1, sampleCount, newEnd);
        const int loopLength = juce::jmax (1, loopEndSample - loopStartSample);
        loopCrossfadeSamples = isLooping
            ? juce::jlimit (0, loopLength / 3, (int) std::round (sourceRate * 0.008))
            : 0;

        if (isLooping && sourceSamplePosition >= loopEndSample)
            sourceSamplePosition = loopStartSample + std::fmod (std::max (0.0, sourceSamplePosition - loopStartSample), (double) loopLength);
        if (isPingPong)
            sourceSamplePosition = juce::jlimit ((double) loopStartSample, (double) juce::jmax (loopStartSample, loopEndSample - 1), sourceSamplePosition);
        if (std::isnan (sourceSamplePosition) || std::isinf (sourceSamplePosition))
            sourceSamplePosition = (double) loopStartSample;
    }

    void updatePerformanceSettings (float gain, float newPan, float semitone, float fineCentsToUse)
    {
        if (playingSound == nullptr) return;
        voiceVolumeGain = gain;
        voicePan = juce::jlimit (-1.0f, 1.0f, newPan);
        const double pitchRatio = std::pow (2.0, (currentMidiNote - playingSound->rootNote
                                                + semitone + fineCentsToUse / 100.0) / 12.0);
        pitchIncrement = pitchRatio * (playingSound->sampleRate / getSampleRate());
    }

    void setOneShotMode (bool shouldOneShot) { isOneShot = shouldOneShot; }

    bool isActiveForPlayhead() const { return playingSound != nullptr && envState != ADSRState::Idle; }
    juce::String getPlayingNodeId() const { return playingSound != nullptr ? playingSound->nodeId : juce::String(); }
    double getSourcePosition() const { return sourceSamplePosition; }
    int getPlayingMidiNote() const { return currentMidiNote; }
    uint64_t getStartSequence() const { return startSequence; }

    void renderNextBlock (juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples) override
    {
        if (playingSound == nullptr || envState == ADSRState::Idle) return;

        auto& srcBuf = playingSound->buffer;
        int srcNumSamples = srcBuf.getNumSamples();
        int srcChannels = srcBuf.getNumChannels();
        int outChannels = outputBuffer.getNumChannels();

        if (srcNumSamples <= 0) return;

        const double minAntiClickSamples = std::max (132.0, std::round (getSampleRate() * 0.003));
        const double effectiveAttack = std::max (minAntiClickSamples, attackSamples);
        const double effectiveRelease = std::max (minAntiClickSamples, releaseSamples);

        while (--numSamples >= 0)
        {
            if (isLooping && isPingPong && loopEndSample > loopStartSample)
            {
                const double upper = (double) juce::jmax (loopStartSample, loopEndSample - 1);
                if (playbackDirection > 0 && sourceSamplePosition >= upper)
                {
                    sourceSamplePosition = upper - loopCrossfadeSamples - (sourceSamplePosition - upper);
                    playbackDirection = -1;
                }
                else if (playbackDirection < 0 && sourceSamplePosition <= loopStartSample)
                {
                    sourceSamplePosition = loopStartSample + loopCrossfadeSamples + (loopStartSample - sourceSamplePosition);
                    playbackDirection = 1;
                }
            }
            else if (isLooping && loopEndSample > loopStartSample && sourceSamplePosition >= loopEndSample)
            {
                const double loopLength = (double) (loopEndSample - loopStartSample);
                const double cycleLength = juce::jmax (1.0, loopLength - loopCrossfadeSamples);
                sourceSamplePosition = loopStartSample + loopCrossfadeSamples
                                     + std::fmod (sourceSamplePosition - loopEndSample, cycleLength);
            }

            int pos0 = (int) sourceSamplePosition;

            bool sourceAvailable = true;

            // Let the envelope tail finish even when the source sample has ended.
            if (pos0 >= srcNumSamples)
            {
                if (isLooping && srcNumSamples > 0)
                {
                    const double loopLength = (double) juce::jmax (1, loopEndSample - loopStartSample);
                    const double cycleLength = juce::jmax (1.0, loopLength - loopCrossfadeSamples);
                    sourceSamplePosition = loopStartSample + loopCrossfadeSamples
                                         + std::fmod (sourceSamplePosition - loopEndSample, cycleLength);
                    pos0 = (int) sourceSamplePosition;
                }
                else
                {
                    sourceAvailable = false;
                    if (envState != ADSRState::Release)
                        beginRelease();
                }
            }

            // Curved envelope with anti-click protection
            switch (envState)
            {
                case ADSRState::Attack:
                {
                    phaseSample += 1.0;
                    auto t = juce::jmin (1.0, phaseSample / effectiveAttack);
                    envLevel = 1.0 - std::pow (1.0 - t, 0.35);
                    if (t >= 1.0)
                    {
                        envLevel = 1.0;
                        phaseSample = 0.0;
                        envState = ADSRState::Decay;
                    }
                    break;
                }

                case ADSRState::Decay:
                {
                    phaseSample += 1.0;
                    auto t = juce::jmin (1.0, phaseSample / decaySamples);
                    auto sustain = juce::jlimit (0.0, 1.0, (double) playingSound->sustainLevel);
                    envLevel = sustain + (1.0 - sustain) * std::exp (-5.0 * t);
                    if (t >= 1.0)
                    {
                        envLevel = sustain;
                        phaseSample = 0.0;

                        if (envLevel <= 0.000001)
                        {
                            clearCurrentNote();
                            playingSound = nullptr;
                            envState = ADSRState::Idle;
                            return;
                        }

                        envState = ADSRState::Sustain;
                    }
                    break;
                }

                case ADSRState::Sustain:
                    envLevel = playingSound->sustainLevel;
                    break;

                case ADSRState::Release:
                {
                    phaseSample += 1.0;
                    auto t = juce::jmin (1.0, phaseSample / effectiveRelease);
                    envLevel = releaseStartLevel * 0.5 * (1.0 + std::cos (juce::MathConstants<double>::pi * t));
                    if (t >= 1.0)
                    {
                        envLevel = 0.0;
                        clearCurrentNote();
                        playingSound = nullptr;
                        envState = ADSRState::Idle;
                        return;
                    }
                    break;
                }

                case ADSRState::Idle:
                    clearCurrentNote();
                    playingSound = nullptr;
                    return;
            }

            if (sourceAvailable)
            {
                int pos1 = pos0 + 1;
                if (isLooping && pos1 >= loopEndSample)
                    pos1 = loopCrossfadeSamples > 0 ? juce::jmax (loopStartSample, loopEndSample - 1) : loopStartSample;
                else if (pos1 >= srcNumSamples)
                    pos1 = pos0;
                float alpha = (float) (sourceSamplePosition - pos0);

                for (int ch = 0; ch < outChannels; ++ch)
                {
                    int srcCh = std::min (ch, srcChannels - 1);
                    float sample0 = srcBuf.getSample (srcCh, pos0);
                    float sample1 = srcBuf.getSample (srcCh, pos1);
                    float interpolated = sample0 + alpha * (sample1 - sample0);

                    if (isLooping && loopCrossfadeSamples > 0 && isPingPong)
                    {
                        const double lower = (double) loopStartSample;
                        const double upper = (double) juce::jmax (loopStartSample, loopEndSample - 1);
                        double alternatePosition = sourceSamplePosition;
                        float fade = 0.0f;

                        if (playbackDirection > 0 && sourceSamplePosition >= upper - loopCrossfadeSamples)
                        {
                            fade = juce::jlimit (0.0f, 1.0f, (float) ((sourceSamplePosition - (upper - loopCrossfadeSamples)) / loopCrossfadeSamples));
                            alternatePosition = upper - (sourceSamplePosition - (upper - loopCrossfadeSamples));
                        }
                        else if (playbackDirection < 0 && sourceSamplePosition <= lower + loopCrossfadeSamples)
                        {
                            fade = juce::jlimit (0.0f, 1.0f, (float) (((lower + loopCrossfadeSamples) - sourceSamplePosition) / loopCrossfadeSamples));
                            alternatePosition = lower + fade * loopCrossfadeSamples;
                        }

                        if (fade > 0.0f)
                        {
                            const int alt0 = juce::jlimit (loopStartSample, loopEndSample - 1, (int) alternatePosition);
                            const int alt1 = juce::jmin (loopEndSample - 1, alt0 + 1);
                            const float altAlpha = (float) (alternatePosition - alt0);
                            const float alternateSample = srcBuf.getSample (srcCh, alt0)
                                + altAlpha * (srcBuf.getSample (srcCh, alt1) - srcBuf.getSample (srcCh, alt0));
                            interpolated = interpolated * (1.0f - fade) + alternateSample * fade;
                        }
                    }
                    else if (isLooping && loopCrossfadeSamples > 0)
                    {
                        const double fadeStart = (double) loopEndSample - loopCrossfadeSamples;
                        if (sourceSamplePosition >= fadeStart)
                        {
                            const double headPosition = loopStartSample + (sourceSamplePosition - fadeStart);
                            const int head0 = juce::jlimit (loopStartSample, loopEndSample - 1, (int) headPosition);
                            const int head1 = juce::jmin (loopEndSample - 1, head0 + 1);
                            const float headAlpha = (float) (headPosition - head0);
                            const float headSample = srcBuf.getSample (srcCh, head0)
                                                   + headAlpha * (srcBuf.getSample (srcCh, head1) - srcBuf.getSample (srcCh, head0));
                            const float fade = juce::jlimit (0.0f, 1.0f,
                                (float) ((sourceSamplePosition - fadeStart) / loopCrossfadeSamples));
                            const float tailGain = std::cos (fade * juce::MathConstants<float>::halfPi);
                            const float headGain = std::sin (fade * juce::MathConstants<float>::halfPi);
                            interpolated = interpolated * tailGain + headSample * headGain;
                        }
                    }

                    float panGain = 1.0f;
                    if (outChannels > 1)
                        panGain = ch == 0 ? (voicePan <= 0.0f ? 1.0f : 1.0f - voicePan)
                                          : (voicePan >= 0.0f ? 1.0f : 1.0f + voicePan);
                    outputBuffer.addSample (ch, startSample,
                        interpolated * (float) envLevel * currentVelocity * voiceVolumeGain * panGain);
                }

                sourceSamplePosition += pitchIncrement * playbackDirection;
            }

            startSample++;
        }
    }

private:
    void beginRelease (double releaseSeconds = -1.0)
    {
        if (playingSound == nullptr)
            return;

        releaseStartLevel = juce::jmax (0.0, envLevel);
        phaseSample = 0.0;
        const double seconds = releaseSeconds > 0.0 ? releaseSeconds : playingSound->releaseSecs;
        releaseSamples = std::max (1.0, seconds * std::max (1.0, getSampleRate()));
        envState = releaseStartLevel > 0.0 ? ADSRState::Release : ADSRState::Idle;

        if (envState == ADSRState::Idle)
        {
            clearCurrentNote();
            playingSound = nullptr;
        }
    }

    CustomSamplerSound* playingSound = nullptr;
    double sourceSamplePosition = 0.0;
    double pitchIncrement = 1.0;
    double envLevel = 0.0;
    double attackSamples = 1.0;
    double decaySamples = 1.0;
    double releaseSamples = 1.0;
    double phaseSample = 0.0;
    double releaseStartLevel = 0.0;
    ADSRState envState = ADSRState::Idle;
    bool isLooping = false;
    int loopStartSample = 0;
    int loopEndSample = 1;
    int loopCrossfadeSamples = 0;
    int playbackDirection = 1;
    bool isPingPong = false;
    bool isOneShot = false;
    float voiceVolumeGain = 1.0f;
    float voicePan = 0.0f;
    float currentVelocity = 0.8f;
    int currentMidiNote = 60;
    uint64_t startSequence = 0;
    inline static std::atomic<uint64_t> globalStartSequence { 0 };
};

// The node-aware trigger path needs to select a specific sound/voice pair,
// while still using JUCE's bookkeeping in Synthesiser::startVoice().
class CustomSynthesiser : public juce::Synthesiser
{
public:
    using juce::Synthesiser::startVoice;
};

class SamplerAudioProcessor  : public juce::AudioProcessor
{
public:
    SamplerAudioProcessor();
    ~SamplerAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Custom Multi-Sample Engine API
    bool loadAudioFileForNode (const juce::String& nodeId, const juce::File& file);
    bool loadAudioFromMemoryForNode (const juce::String& nodeId, const void* data, size_t size, const juce::String& fileName);
    bool duplicateNode (const juce::String& parentNodeId, const juce::String& newNodeId, float mutationRate = 0.4f, int mutationType = 0);
    bool createChopNode (const juce::String& parentNodeId, const juce::String& newNodeId, float chopStartRatio, float chopEndRatio);
    bool removeNode (const juce::String& nodeId);
    static void applyAudioMutation (juce::AudioBuffer<float>& buffer, double sampleRate, float mutationRate, int mutationType, float seed = 12.34f);
    static void applySingleAudioMutation (juce::AudioBuffer<float>& buffer, double sampleRate, float mutationRate, int activeType, float seed = 12.34f);

    enum FxModuleId : uint8_t
    {
        FxDistort = 0,
        FxDelay = 1,
        FxAutoPan = 2,
        FxReverse = 3,
        FxTapeStop = 4,
        FxFilter = 5,
        FxReverb = 6,
        FxModuleCount = 7
    };

    static constexpr uint32_t defaultPackedFxOrder =
        (uint32_t) FxDistort
        | ((uint32_t) FxDelay << 4)
        | ((uint32_t) FxAutoPan << 8)
        | ((uint32_t) FxReverse << 12)
        | ((uint32_t) FxTapeStop << 16)
        | ((uint32_t) FxFilter << 20)
        | ((uint32_t) FxReverb << 24);

    static std::array<uint8_t, 7> unpackFxOrder (uint32_t packed) noexcept
    {
        std::array<uint8_t, 7> order {};
        bool seen[7] {};
        bool valid = true;
        for (int i = 0; i < 7; ++i)
        {
            const uint8_t id = (uint8_t) ((packed >> (i * 4)) & 0x0Fu);
            if (id >= 7 || seen[id]) { valid = false; break; }
            seen[id] = true;
            order[(size_t) i] = id;
        }
        if (! valid)
            return { FxDistort, FxDelay, FxAutoPan, FxReverse, FxTapeStop, FxFilter, FxReverb };
        return order;
    }

    static uint32_t packFxOrder (const std::array<uint8_t, 7>& order) noexcept
    {
        bool seen[7] {};
        uint32_t packed = 0;
        for (int i = 0; i < 7; ++i)
        {
            const uint8_t id = order[(size_t) i];
            if (id >= 7 || seen[id]) return defaultPackedFxOrder;
            seen[id] = true;
            packed |= ((uint32_t) id << (i * 4));
        }
        return packed;
    }

    struct PreviewEffects
    {
        float distortAmount = 0.0f;
        int distortType = 0;
        float distortTone = 0.5f;
        int distortTypeV2 = 0;
        float delayAmount = 0.0f;
        float delayFeedback = 0.28f;
        float delayFilter = 0.5f;
        bool delayPingPong = false;
        float delayTimeMs = 250.0f;
        float panOffset = 0.0f;
        float autoPanAmount = 0.0f;
        int autoPanShape = 0;
        int autoPanRate = 2;
        bool reverseOn = false;
        int reverseLength = 0;
        bool tapeStopOn = false;
        float tapeStopSpeed = 0.45f;
        float filterAmount = 0.0f;
        float filterResonance = 0.15f;
        int filterType = 0;
        int filterSlope = 0;
        bool reverbOn = false;
        float reverbMix = 0.35f;
        float reverbDecay = 0.50f;
        float reverbTone = 0.55f;
        int reverbSize = 1;
        std::array<uint8_t, 7> fxOrder { FxDistort, FxDelay, FxAutoPan, FxReverse, FxTapeStop, FxFilter, FxReverb };
    };

    void triggerNoteOn (const juce::String& nodeId, int midiNoteNumber, float velocity);
    void triggerNoteOff (const juce::String& nodeId, int midiNoteNumber);
    void previewSlice (const juce::String& nodeId, float startRatio, float endRatio, const PreviewEffects& effects);
    void setSequencerState (const juce::String& json);
    void setSequencerPlaying (bool shouldPlay, double bpm);
    juce::String getSequencerState() const;
    juce::var getAutomatableFxState();
    void setAutomatableFxParameter (const juce::String& parameterId, float normalisedValue);
    void setRackFxOrder (const juce::String& rackName, const juce::Array<juce::var>& moduleNames);
    float getOutputPeak() const noexcept { return outputPeak.load (std::memory_order_acquire); }
    bool isOutputClipping() const noexcept { return outputClip.load (std::memory_order_acquire); }
    void clearOutputClip() noexcept { outputClip.store (false, std::memory_order_release); }
    void editorClosing();
    int getNativeSequencerStep() const noexcept { return nativeVisibleStep.load (std::memory_order_acquire); }
    int getNativeSequencerHalf() const noexcept { return nativeVisibleHalf.load (std::memory_order_acquire); }
    uint64_t getNativeSequencerRevision() const noexcept { return nativeVisibleRevision.load (std::memory_order_acquire); }
    void stopDrySlicePreview();

    // Offline DRM & License Validation API
    bool isLicenseValid() const noexcept { return isLicensed.load (std::memory_order_acquire); }
    juce::String getRegisteredLicenseKey() const;
    bool setAndVerifyLicenseKey (const juce::String& key);
    void deactivateLicense();
    static bool verifyLicenseKeyString (const juce::String& key);
    void stopSlicePreview();
    void setNodeParameter (const juce::String& nodeId, const juce::String& paramID, float newValue);
    void setNodeVisualState (const juce::String& nodeId, float x, float y, double seed, int organismType, int paletteIndex,
                             float shapeRotation, const juce::String& shapeMemoryJson, const juce::String& slicesJson = {});
    void selectActiveNode (const juce::String& nodeId);
    juce::Array<juce::var> getActiveVoicePlayheads();
    bool isMidiPatternGateOpen() const noexcept { return midiPatternGate.load (std::memory_order_acquire); }
    uint64_t getMidiPatternGateRevision() const noexcept { return midiPatternGateRevision.load (std::memory_order_acquire); }
    int getMidiRecallSlot() const noexcept { return midiRecallSlot.load (std::memory_order_acquire); }
    uint64_t getMidiRecallRevision() const noexcept { return midiRecallRevision.load (std::memory_order_acquire); }

    double getCachedHostBpm() const noexcept { return cachedHostBpm.load (std::memory_order_acquire); }
    double getCachedHostPpq() const noexcept { return cachedHostPpq.load (std::memory_order_acquire); }
    double getCachedHostBarStart() const noexcept { return cachedHostBarStart.load (std::memory_order_acquire); }
    bool isCachedHostPlaying() const noexcept { return cachedHostPlaying.load (std::memory_order_acquire); }
    struct NodeAudioData
    {
        juce::String id;
        juce::String name;
        juce::String sourceFilePath;
        juce::AudioBuffer<float> rawBuffer;
        juce::AudioBuffer<float> processedBuffer;
        double sampleRate = 44100.0;
        double durationSeconds = 0.0;
        float startRatio = 0.0f;
        float endRatio = 1.0f;
        float loopStartRatio = 0.25f;
        float loopEndRatio = 0.75f;
        float attackSecs = 0.001f;
        float decaySecs = 0.5f;
        float sustainLevel = 1.0f;
        float releaseSecs = 0.3f;
        float volumeDb = 0.0f;
        float pan = 0.0f;
        float semitoneOffset = 0.0f;
        float fineCents = 0.0f;
        int rootNote = 60;
        int playbackMode = 2;
        bool isLooping = false;
        bool isPingPong = false;
        bool isReversed = false;
        bool isMissing = false;
        float uiX = 0.0f;
        float uiY = 0.0f;
        double visualSeed = 0.0;
        int organismType = 0;
        int paletteIndex = 0;
        float shapeRotation = 0.0f;
        juce::String shapeMemoryJson;
        juce::String slicesJson;
        juce::Array<juce::var> waveformPeaks;
        juce::Array<juce::var> waveformTexture;
        juce::Array<juce::var> waveformLowBand;
        juce::Array<juce::var> waveformMidBand;
        juce::Array<juce::var> waveformHighBand;
    };

    // Lightweight editor-facing data. Audio buffers must never be copied just
    // to open the WebView or draw a waveform.
    struct NodeMetadata
    {
        juce::String id, name;
        double sampleRate = 44100.0, durationSeconds = 0.0;
        int channelCount = 0, rootNote = 60, playbackMode = 2;
        float startRatio = 0.0f, endRatio = 1.0f;
        float loopStartRatio = 0.25f, loopEndRatio = 0.75f;
        float attackSecs = 0.001f, decaySecs = 0.5f, sustainLevel = 1.0f, releaseSecs = 0.3f;
        float volumeDb = 0.0f, pan = 0.0f, semitoneOffset = 0.0f, fineCents = 0.0f;
        bool isLooping = false, isPingPong = false, isReversed = false, isMissing = false;
        float uiX = 0.0f, uiY = 0.0f, shapeRotation = 0.0f;
        double visualSeed = 0.0;
        int organismType = 0, paletteIndex = 0;
        juce::String shapeMemoryJson, slicesJson;
        juce::Array<juce::var> waveformPeaks;
        juce::Array<juce::var> waveformTexture;
        juce::Array<juce::var> waveformLowBand;
        juce::Array<juce::var> waveformMidBand;
        juce::Array<juce::var> waveformHighBand;
    };

    NodeMetadata getNodeMetadata (const juce::String& nodeId) const;
    juce::Array<NodeMetadata> getAllNodeMetadata() const;
    juce::String getLastNodeId() const;
    
    juce::AudioProcessorValueTreeState apvts;

private:
    struct NativeStepEvent
    {
        bool active = false;
        float startRatio = 0.0f;
        float endRatio = 0.0f;
        int rack = 0;
        int displayStep = 0;
        int displayHalf = 0;
        char slot = 0;
        bool hold = false;
        float stepGain = 0.7f;
        float stepPitch = 0.0f;
        float stepPan = 0.0f;
    };

    struct NativeSequence
    {
        juce::String nodeId;
        std::array<NativeStepEvent, 32> events {};
        double bpm = 120.0;
        uint64_t generation = 0;
    };

    struct RealtimeSliceVoice
    {
        std::shared_ptr<NodeAudioData> source;
        juce::String nodeId;
        PreviewEffects effects;
        PreviewEffects targetEffects;
        double position = 0.0;
        double startPosition = 0.0;
        double endPosition = 0.0;
        double reversePivot = 0.0;
        double baseIncrement = 1.0;
        double pitchRatio = 1.0;
        double targetPitchRatio = 1.0;
        double grainPhase = 0.5;
        double grainPos[2] { 0.0, 0.0 };
        float stepGain = 1.0f;
        float targetStepGain = 1.0f;
        float stepPan = 0.0f;
        float targetStepPan = 0.0f;
        int fadeInPosition = 0;
        int fadeOutRemaining = 0;
        int fadeOutTotal = 1;
        int renderedSamples = 0;
        double filterState[2][2][2] { { { 0.0, 0.0 }, { 0.0, 0.0 } }, { { 0.0, 0.0 }, { 0.0, 0.0 } } };
        double curFilterG = 0.0;
        double curFilterK1 = 1.41421356;
        double curFilterK2 = 1.41421356;
        float curFilterWet = 0.0f;
        int activeFilterType = 0;
        bool activeFilter24 = false;
        bool filterCoeffsInit = false;
        float distortPrevIn[2] { 0.0f, 0.0f };
        float distortDcPrevIn[2] { 0.0f, 0.0f };
        float distortDcPrevOut[2] { 0.0f, 0.0f };
        float distortToneState[2] { 0.0f, 0.0f };
        bool partialReverseForward = false;
        char slot = 0;
        int rackIndex = 0;
        bool active = false;
    };

    CustomSynthesiser synth;
    juce::AudioFormatManager formatManager;

    std::map<juce::String, std::shared_ptr<NodeAudioData>> nodeMap;
    std::shared_ptr<NodeAudioData> previewData;
    std::map<CustomSamplerSound*, std::shared_ptr<NodeAudioData>> previewBuffers;
    juce::String activeNodeId;

    mutable juce::CriticalSection audioLock;

    int rootNote = 60;
    int pitchTuneSemitones = 0;
    std::atomic<float> outputPeak { 0.0f };
    std::atomic<bool> outputClip { false };

    // Mutated only by the audio thread. The atomics expose a lightweight gate
    // transition to the editor without taking the audio-state lock.
    std::array<bool, 128> heldMidiNotes {};
    std::array<bool, 4> heldMidiRecallNotes {};
    int heldMidiNoteCount = 0;
    std::atomic<bool> midiPatternGate { false };
    std::atomic<uint64_t> midiPatternGateRevision { 0 };
    std::atomic<int> midiRecallSlot { -1 };
    std::atomic<uint64_t> midiRecallRevision { 0 };
    std::atomic<uint64_t> previewRequestSequence { 0 };
    juce::ThreadPool previewThreadPool { 1, juce::Thread::osDefaultStackSize,
                                         juce::Thread::Priority::low };

    mutable std::mutex sequencerStateMutex;
    NativeSequence pendingNativeSequence;
    NativeSequence activeNativeSequence;
    juce::String sequencerProjectJson;
    std::atomic<uint64_t> pendingNativeGeneration { 0 };
    uint64_t appliedNativeGeneration = 0;
    std::atomic<bool> standaloneSequencerPlaying { false };
    std::atomic<double> standaloneSequencerBpm { 120.0 };
    std::atomic<int> nativeVisibleStep { -1 };
    std::atomic<int> nativeVisibleHalf { 0 };
    std::atomic<uint64_t> nativeVisibleRevision { 0 };
    std::atomic<double> cachedHostBpm { 120.0 };
    std::atomic<double> cachedHostPpq { 0.0 };
    std::atomic<double> cachedHostBarStart { 0.0 };
    std::atomic<bool> cachedHostPlaying { false };
    RealtimeSliceVoice realtimeVoice;
    static constexpr int maxFadingVoices = 4;
    RealtimeSliceVoice fadingVoices[maxFadingVoices];
    NativeSequence memorySequences[4];
    std::atomic<int> queuedMemorySlot { -1 };
    juce::AudioBuffer<float> delayRing;
    juce::AudioBuffer<float> nativeScratch;
    juce::AudioBuffer<float> delaySendScratch;
    juce::AudioBuffer<float> reverbSendScratch;
    int delayWritePosition = 0;
    float delayFilterState[2] { 0.0f, 0.0f };
    float delayTiltState[2] { 0.0f, 0.0f };
    float smoothedDelaySamples = 0.0f;
    float smoothedDelaySend = 0.0f;
    float smoothedDelayFeedback = 0.0f;
    PreviewEffects delayTailEffects;

    // Auto Pan LFO bus state
    double autoPanPhase = 0.0;
    float autoPanSqrSmooth = 0.0f;

    // Pre-cached atomic parameter pointers for zero-allocation real-time audio access
    struct RackParamPtrs
    {
        std::atomic<float>* distortOn = nullptr;
        std::atomic<float>* distortAmount = nullptr;
        std::atomic<float>* distortTone = nullptr;
        std::atomic<float>* distortTypeV2 = nullptr;
        std::atomic<float>* delayOn = nullptr;
        std::atomic<float>* delayAmount = nullptr;
        std::atomic<float>* delayFeedback = nullptr;
        std::atomic<float>* delayFilter = nullptr;
        std::atomic<float>* delayPingPong = nullptr;
        std::atomic<float>* delayTimeV2 = nullptr;
        std::atomic<float>* autoPanOn = nullptr;
        std::atomic<float>* autoPanSpread = nullptr;
        std::atomic<float>* autoPanShape = nullptr;
        std::atomic<float>* autoPanRate = nullptr;
        std::atomic<float>* reverseOn = nullptr;
        std::atomic<float>* reverseLength = nullptr;
        std::atomic<float>* tapeStopOn = nullptr;
        std::atomic<float>* tapeStopSpeed = nullptr;
        std::atomic<float>* filterOn = nullptr;
        std::atomic<float>* filterAmount = nullptr;
        std::atomic<float>* filterResonance = nullptr;
        std::atomic<float>* filterType = nullptr;
        std::atomic<float>* filterSlope = nullptr;
        std::atomic<float>* reverbOn = nullptr;
        std::atomic<float>* reverbMix = nullptr;
        std::atomic<float>* reverbDecay = nullptr;
        std::atomic<float>* reverbTone = nullptr;
        std::atomic<float>* reverbSize = nullptr;
    };
    std::array<RackParamPtrs, 3> rackParamPtrs {};
    std::array<std::atomic<uint32_t>, 3> rackFxOrderPacked;
    std::atomic<float>* outputGainParamPtr = nullptr;

    // Reverb (8-line Hadamard FDN) & Post-Tail Insert State
    static constexpr int fdnNumLines = 8;
    static constexpr int fdnMaxDelay = 16384;
    std::array<std::vector<float>, fdnNumLines> fdnLines;
    std::array<int, fdnNumLines> fdnWritePos {};
    std::array<float, fdnNumLines> fdnLpState {};
    float smoothedReverbMix = 0.0f;
    PreviewEffects reverbTailEffects;
    int delayTailRackIndex = 0;
    int reverbTailRackIndex = 0;
    bool delayBusAwake = false;
    bool reverbBusAwake = false;
    int delaySilentSamples = 0;
    int reverbSilentSamples = 0;
    float tailDistortPrevIn[2] { 0.0f, 0.0f };
    float tailDistortDcPrevIn[2] { 0.0f, 0.0f };
    float tailDistortDcPrevOut[2] { 0.0f, 0.0f };
    float tailDistortToneState[2] { 0.0f, 0.0f };
    double tailFilterState[2][2][2] { { { 0.0, 0.0 }, { 0.0, 0.0 } }, { { 0.0, 0.0 }, { 0.0, 0.0 } } };
    double tailCurFilterG = 0.0;
    float tailCurFilterWet = 0.0f;
    bool tailFilterInit = false;
    double standaloneSamplesToBoundary = 0.0;
    int standaloneHalfStep = 0;
    bool nativeWasRunning = false;
    int lastHostHalfStep = -1;
    void updateSamplerSoundForNode (const juce::String& nodeId);
    void updateLoopSettingsForNode (const juce::String& nodeId);
    void updatePerformanceSettingsForNode (const juce::String& nodeId);
    void preparePreviewSlice (const juce::String& nodeId, float startRatio, float endRatio,
                              const PreviewEffects& effects, uint64_t requestSequence);
    void applyPendingNativeSequence();
    void triggerNativeEvent (int halfStep);
    void fadeoutVoice (const RealtimeSliceVoice& voiceToFade, int fadeSamples);
    void renderNativeVoices (juce::AudioBuffer<float>& buffer, int startSample, int numSamples);
    void renderRealtimeVoice (RealtimeSliceVoice& voice, juce::AudioBuffer<float>& dryOutput,
                              juce::AudioBuffer<float>& delaySendOutput, juce::AudioBuffer<float>& reverbSendOutput,
                              int startSample, int numSamples, bool fadingVoice, double bpm);
    PreviewEffects effectsForNativeEvent (const NativeStepEvent& event, double bpm) const;
    void stopNativeVoices();
    juce::Array<juce::var> generateWaveformPeaks (const juce::AudioBuffer<float>& buffer);
    juce::Array<juce::var> generateWaveformTexture (const juce::AudioBuffer<float>& buffer);
    void generateWaveformAnalysis (const juce::AudioBuffer<float>& buffer,
                                   double sampleRate,
                                   juce::Array<juce::var>& peaks,
                                   juce::Array<juce::var>& texture,
                                   juce::Array<juce::var>& lowBand,
                                   juce::Array<juce::var>& midBand,
                                   juce::Array<juce::var>& highBand);

    std::atomic<bool> isLicensed { false };
    juce::String activeLicenseKey;
    void initializeLicenseState();
    static juce::File getLicenseFile();

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SamplerAudioProcessor)
};
