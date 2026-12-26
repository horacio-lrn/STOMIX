#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <memory>

#include "PluginProcessor.h"
#include "ui/PedalPanel.h"

class StomixAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                         private juce::AudioProcessorValueTreeState::Listener,
                                         private juce::AsyncUpdater
{
public:
    explicit StomixAudioProcessorEditor (StomixAudioProcessor&);
    ~StomixAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void handleAsyncUpdate() override;

    void selectPanel (int pedalIndex);
    void movePedal (int pedalIndex, int direction);
    void setOrderParameter (int slot, int value);
    void openPresetChooser (bool saving);

    StomixAudioProcessor& processorRef;
    juce::AudioProcessorValueTreeState& apvts;

    juce::Label titleLabel;
    juce::Label subtitleLabel;

    std::array<std::unique_ptr<PedalPanel>, stomix::numPedals> panels;
    int selectedPedal = 0;

    juce::Label masterLabel;
    juce::Slider masterSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterAttachment;

    juce::ComboBox presetBox;
    juce::TextButton savePresetButton;
    juce::TextButton loadPresetButton;
    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StomixAudioProcessorEditor)
};
