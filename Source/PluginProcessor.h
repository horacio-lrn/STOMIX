#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>

#include "Parameters.h"
#include "dsp/Chorus.h"
#include "dsp/Delay.h"
#include "dsp/Overdrive.h"
#include "dsp/Reverb.h"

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
    /** Returns a validated chain order. Falls back to 0,1,2,3 if the stored order is not a permutation. */
    stomix::ChainOrder getChainOrder() const;

    /** Applies one of the built-in factory presets (index into stomix::getFactoryPresets()). */
    void applyFactoryPreset (int index);

    /** Saves / loads the complete state as an XML preset file (.stomix). */
    bool savePresetToFile (const juce::File& file);
    bool loadPresetFromFile (const juce::File& file);

    juce::AudioProcessorValueTreeState apvts;

private:
    std::unique_ptr<juce::XmlElement> stateToXml();
    bool restoreFromXml (juce::XmlElement& xml);

    /** Converts a state saved by Alpha 0.1 (internal units) to the 0-100% scale. */
    static void migrateLegacyState (juce::XmlElement& xml);

    static bool isOn (const std::atomic<float>* p) noexcept { return p->load() >= 0.5f; }

    std::atomic<float>* pOvEnabled  = nullptr;
    std::atomic<float>* pOvDrive    = nullptr;
    std::atomic<float>* pOvTone     = nullptr;
    std::atomic<float>* pOvLevel    = nullptr;

    std::atomic<float>* pChEnabled  = nullptr;
    std::atomic<float>* pChRate     = nullptr;
    std::atomic<float>* pChDepth    = nullptr;
    std::atomic<float>* pChMix      = nullptr;

    std::atomic<float>* pDlEnabled  = nullptr;
    std::atomic<float>* pDlTime     = nullptr;
    std::atomic<float>* pDlFeedback = nullptr;
    std::atomic<float>* pDlMix      = nullptr;

    std::atomic<float>* pRvEnabled  = nullptr;
    std::atomic<float>* pRvSize     = nullptr;
    std::atomic<float>* pRvDecay    = nullptr;
    std::atomic<float>* pRvDamping  = nullptr;
    std::atomic<float>* pRvMix      = nullptr;

    std::atomic<float>* pMasterLevel = nullptr;
    std::array<std::atomic<float>*, stomix::numPedals> pOrder {};

    stomix::dsp::Overdrive overdrive;
    stomix::dsp::Chorus    chorus;
    stomix::dsp::Delay     delay;
    stomix::dsp::Reverb    reverb;

    float lastMasterGain = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StomixAudioProcessor)
};
