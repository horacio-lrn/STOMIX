#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

#include "PluginProcessor.h"
#include "ui/PedalEditorView.h"
#include "ui/MasterFader.h"
#include "ui/LevelMeters.h"
#include "ui/PedalboardView.h"
#include "ui/StompLookAndFeel.h"
#include "ui/Textures.h"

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

    /** Shows the EDITOR tab on one effect. Called when a pedal body is clicked. */
    void openEditor (int effect);

    /** 0 = PEDALBOARD, 1 = EDITOR. Changes only visibility, never any parameter. */
    void showTab (int tab);

    void openPresetChooser (bool saving);

    StomixAudioProcessor& processorRef;
    juce::AudioProcessorValueTreeState& apvts;

    // Destruction runs bottom to top: the views (and the pedals they own) go before the look
    // and feel, which must outlive every component that uses it.
    stomix::ui::StompLookAndFeel lookAndFeel;

    juce::Image boardTexture;
    juce::Image plateTexture;

    stomix::ui::PedalboardView pedalboard;
    stomix::ui::PedalEditorView editorView;

    juce::TextButton pedalboardTab;
    juce::TextButton editorTab;
    int currentTab = 0;

    juce::Rectangle<int> headerArea;
    juce::Rectangle<int> meterArea;
    stomix::ui::LevelMeters levelMeters;
    juce::Rectangle<int> tabArea;
    juce::Rectangle<int> contentArea;
    juce::Rectangle<int> footerArea;

    juce::Label masterLabel;
    stomix::ui::MasterFader masterSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterAttachment;
    juce::TextButton globalBypassButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> globalBypassAttachment;

    juce::ComboBox presetBox;
    juce::TextButton savePresetButton;
    juce::TextButton loadPresetButton;
    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StomixAudioProcessorEditor)
};
