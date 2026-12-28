#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>

#include "Effects.h"
#include "Metering.h"
#include "Parameters.h"
#include "dsp/Bitcrusher.h"
#include "dsp/Chorus.h"
#include "dsp/Compressor.h"
#include "dsp/Delay.h"
#include "dsp/Distortion.h"
#include "dsp/Flanger.h"
#include "dsp/Fuzz.h"
#include "dsp/Overdrive.h"
#include "dsp/Phaser.h"
#include "dsp/Reverb.h"
#include "dsp/TapeSaturation.h"
#include "dsp/Tremolo.h"

class StomixAudioProcessor final : public juce::AudioProcessor
{
public:
    StomixAudioProcessor();
    ~StomixAudioProcessor() override = default;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "STOMIX Alpha"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    /** Returns a validated chain order (a permutation of 0..numPedals-1). Falls back to identity otherwise. */
    stomix::ChainOrder getChainOrder() const;

    /** The chain position (0..numPedals-1) of an effect. */
    int chainSlotOf (int effect) const;

    /**
        Moves an effect to a chain position. The effects between the two positions shift
        by one to make room. Returns true if the order changed.
    */
    bool moveEffectToSlot (int effect, int toSlot);

    /** Applies one of the built-in factory presets (index into stomix::getFactoryPresets()). */
    void applyFactoryPreset (int index);

    /** Saves / loads the complete state as an XML preset file (.stomix). */
    bool savePresetToFile (const juce::File& file);
    bool loadPresetFromFile (const juce::File& file);

    juce::AudioProcessorValueTreeState apvts;

    /** Input and output peaks for the header meters. */
    stomix::Meters meters;

private:
    static constexpr int maxParamsPerEffect = 6;

    std::unique_ptr<juce::XmlElement> stateToXml();
    bool restoreFromXml (juce::XmlElement& xml);

    /** Converts a state saved by Alpha 0.1 (internal units) to the 0-100% scale. */
    static void migrateLegacyState (juce::XmlElement& xml);

    /** Adds default values for any parameter the state does not contain (states from older versions). */
    void fillMissingParameters (juce::XmlElement& xml);

    static bool isOn (const std::atomic<float>* p) noexcept { return p->load() >= 0.5f; }

    /** Processes one effect in place, with a 30 ms crossfade when it is switched on or off. */
    void processEffect (int effect, juce::AudioBuffer<float>& buffer);

    /** Runs the DSP of one effect with its current parameter values. */
    void runEffect (int effect, juce::AudioBuffer<float>& buffer);

    // Parameter pointers, filled from effectTable() so the table is the only list to maintain.
    std::array<std::atomic<float>*, stomix::numPedals> pEnabled {};
    std::array<std::array<std::atomic<float>*, maxParamsPerEffect>, stomix::numPedals> pParams {};

    std::atomic<float>* pMasterLevel = nullptr;
    std::atomic<float>* pGlobalBypass = nullptr;
    std::array<std::atomic<float>*, stomix::numPedals> pOrder {};

    stomix::dsp::Overdrive     overdrive;
    stomix::dsp::Chorus        chorus;
    stomix::dsp::Delay         delay;
    stomix::dsp::Reverb        reverb;
    stomix::dsp::Distortion    distortion;
    stomix::dsp::Fuzz          fuzz;
    stomix::dsp::Compressor    compressor;
    stomix::dsp::Phaser        phaser;
    stomix::dsp::Flanger       flanger;
    stomix::dsp::Tremolo       tremolo;
    stomix::dsp::Bitcrusher    bitcrusher;
    stomix::dsp::TapeSaturation tape;

    std::array<juce::SmoothedValue<float>, stomix::numPedals> fades;
    juce::AudioBuffer<float> dryScratch;

    // Global Bypass: copy of the input, and the wet/dry crossfade (1 = processed).
    juce::AudioBuffer<float> bypassDry;
    juce::SmoothedValue<float> globalWet { 1.0f };

    float lastMasterGain = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StomixAudioProcessor)
};
