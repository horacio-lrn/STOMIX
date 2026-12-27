#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <memory>

#include "PluginProcessor.h"
#include "ui/PedalPanel.h"
#include "ui/PedalboardView.h"
#include "ui/StompLookAndFeel.h"
#include "ui/Textures.h"

using stomix::ui::PedalPanel;

class StomixAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                         private juce::AudioProcessorValueTreeState::Listener,
                                         private juce::AsyncUpdater,
                                         private juce::Timer
{
public:
    explicit StomixAudioProcessorEditor (StomixAudioProcessor&);
    ~StomixAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void handleAsyncUpdate() override;
    void timerCallback() override;

    void selectPanel (int effectIndex);
    void movePedal (int effectIndex, int direction);
    void setOrderParameter (int slot, int value);
    void openPresetChooser (bool saving);

    StomixAudioProcessor& processorRef;
    juce::AudioProcessorValueTreeState& apvts;

    // Destruction runs bottom to top. The look and feel goes last; the board goes after the
    // panels, so every panel is removed from its parent while that parent still exists.
    stomix::ui::StompLookAndFeel lookAndFeel;

    juce::Image boardTexture;
    juce::Image plateTexture;

    stomix::ui::PedalboardView pedalboard;
    std::array<std::unique_ptr<PedalPanel>, stomix::numPedals> panels;
    int selectedEffect = 0;

    juce::Rectangle<int> headerArea;
    juce::Rectangle<int> boardArea;
    juce::Rectangle<int> footerArea;

    juce::Label masterLabel;
    juce::Slider masterSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterAttachment;

    juce::ComboBox presetBox;
    juce::TextButton savePresetButton;
    juce::TextButton loadPresetButton;
    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StomixAudioProcessorEditor)
};
