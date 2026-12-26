#include "PluginEditor.h"
#include "Presets.h"

#include <algorithm>
#include <cstdio>
#include <iterator>

namespace
{
    constexpr int editorWidth  = 980;
    constexpr int editorHeight = 600;
    constexpr int chainHeight  = 380;
    constexpr int panelGap     = 12;

    const juce::Colour overdriveColour { 0xffF5A623 };
    const juce::Colour chorusColour    { 0xff4FC3F7 };
    const juce::Colour delayColour     { 0xff81C784 };
    const juce::Colour reverbColour    { 0xffE57373 };
}

//==============================================================================
StomixAudioProcessorEditor::StomixAudioProcessorEditor (StomixAudioProcessor& p)
    : juce::AudioProcessorEditor (&p),
      processorRef (p),
      apvts (p.apvts)
{
    std::fprintf (stderr, "TRACE ctor 1\n"); std::fflush (stderr);
    setSize (editorWidth, editorHeight);

    titleLabel.setText ("STOMIX ALPHA", juce::dontSendNotification);
    titleLabel.setFont (juce::Font (juce::FontOptions (28.0f).withStyle ("Bold")));
    titleLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (titleLabel);

    subtitleLabel.setText ("Multi-FX pedalboard  ·  Alpha", juce::dontSendNotification);
    subtitleLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
    addAndMakeVisible (subtitleLabel);

    using namespace stomix::ParamIDs;

    panels[(size_t) stomix::PedalType::Overdrive] = std::make_unique<PedalPanel> (
        apvts, "OVERDRIVE", overdriveColour, overdriveEnabled,
        std::vector<PedalPanel::KnobSpec> { { overdriveDrive, "DRIVE" },
                                            { overdriveTone,  "TONE" },
                                            { overdriveLevel, "LEVEL" } });

    panels[(size_t) stomix::PedalType::Chorus] = std::make_unique<PedalPanel> (
        apvts, "CHORUS", chorusColour, chorusEnabled,
        std::vector<PedalPanel::KnobSpec> { { chorusRate,  "RATE" },
                                            { chorusDepth, "DEPTH" },
                                            { chorusMix,   "MIX" } });

    panels[(size_t) stomix::PedalType::Delay] = std::make_unique<PedalPanel> (
        apvts, "DELAY", delayColour, delayEnabled,
        std::vector<PedalPanel::KnobSpec> { { delayTime,     "TIME" },
                                            { delayFeedback, "FEEDBACK" },
                                            { delayMix,      "MIX" } });

    panels[(size_t) stomix::PedalType::Reverb] = std::make_unique<PedalPanel> (
        apvts, "REVERB", reverbColour, reverbEnabled,
        std::vector<PedalPanel::KnobSpec> { { reverbSize,    "SIZE" },
                                            { reverbDecay,   "DECAY" },
                                            { reverbDamping, "DAMPING" },
                                            { reverbMix,     "MIX" } });

    for (int i = 0; i < stomix::numPedals; ++i)
    {
        auto& panel = *panels[(size_t) i];
        panel.onSelected = [this, i] { selectPanel (i); };
        panel.onMove     = [this, i] (int direction) { movePedal (i, direction); };
        addAndMakeVisible (panel);
    }

    std::fprintf (stderr, "TRACE ctor 2\n"); std::fflush (stderr);
    selectPanel (0);

    std::fprintf (stderr, "TRACE ctor 3\n"); std::fflush (stderr);
    masterLabel.setText ("MASTER", juce::dontSendNotification);
    masterLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (masterLabel);

    masterSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    masterSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 80, 20);
    masterSlider.setColour (juce::Slider::trackColourId, juce::Colour (0xffB0BEC5));
    addAndMakeVisible (masterSlider);
    masterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        apvts, masterLevel, masterSlider);

    std::fprintf (stderr, "TRACE ctor 4\n"); std::fflush (stderr);
    const auto& presets = stomix::getFactoryPresets();
    presetBox.setTextWhenNothingSelected ("Factory presets");
    for (int i = 0; i < (int) presets.size(); ++i)
        presetBox.addItem (presets[(size_t) i].name, i + 1);
    presetBox.onChange = [this]
    {
        const int index = presetBox.getSelectedItemIndex();
        if (index >= 0)
            processorRef.applyFactoryPreset (index);
    };
    addAndMakeVisible (presetBox);

    savePresetButton.setButtonText ("Save preset");
    savePresetButton.onClick = [this] { openPresetChooser (true); };
    addAndMakeVisible (savePresetButton);

    loadPresetButton.setButtonText ("Load preset");
    loadPresetButton.onClick = [this] { openPresetChooser (false); };
    addAndMakeVisible (loadPresetButton);

    std::fprintf (stderr, "TRACE ctor 5\n"); std::fflush (stderr);
    for (int slot = 0; slot < stomix::numPedals; ++slot)
        apvts.addParameterListener (stomix::orderParamId (slot), this);

    std::fprintf (stderr, "TRACE ctor 6\n"); std::fflush (stderr);
    resized();
}

StomixAudioProcessorEditor::~StomixAudioProcessorEditor()
{
    cancelPendingUpdate();

    for (int slot = 0; slot < stomix::numPedals; ++slot)
        apvts.removeParameterListener (stomix::orderParamId (slot), this);
}

//==============================================================================
void StomixAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0e0e12));

    g.setColour (juce::Colour (0xff16161d));
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (12.0f), 16.0f);
}

void StomixAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (24, 16);

    auto header = area.removeFromTop (48);
    titleLabel.setBounds (header.removeFromLeft (360));
    subtitleLabel.setBounds (header);

    area.removeFromTop (8);

    // Pedals sit on the board in chain order, left to right.
    auto chain = area.removeFromTop (chainHeight);
    const int panelWidth = (chain.getWidth() - panelGap * (stomix::numPedals - 1)) / stomix::numPedals;

    const auto order = processorRef.getChainOrder();
    for (int slot = 0; slot < stomix::numPedals; ++slot)
    {
        auto& panel = *panels[(size_t) order[(size_t) slot]];
        panel.setBounds (chain.getX() + slot * (panelWidth + panelGap),
                         chain.getY(),
                         panelWidth,
                         chain.getHeight());
    }

    area.removeFromTop (16);

    auto masterRow = area.removeFromTop (34);
    masterLabel.setBounds (masterRow.removeFromLeft (90));
    masterSlider.setBounds (masterRow.removeFromLeft (460));

    area.removeFromTop (10);

    auto presetRow = area.removeFromTop (34);
    presetBox.setBounds (presetRow.removeFromLeft (260));
    presetRow.removeFromLeft (12);
    savePresetButton.setBounds (presetRow.removeFromLeft (130));
    presetRow.removeFromLeft (8);
    loadPresetButton.setBounds (presetRow.removeFromLeft (130));
}

//==============================================================================
void StomixAudioProcessorEditor::parameterChanged (const juce::String&, float)
{
    // Chain order changed (from the UI, host automation or a preset). Re-layout on the message thread.
    triggerAsyncUpdate();
}

void StomixAudioProcessorEditor::handleAsyncUpdate()
{
    resized();
}

void StomixAudioProcessorEditor::selectPanel (int pedalIndex)
{
    selectedPedal = pedalIndex;

    for (int i = 0; i < stomix::numPedals; ++i)
        panels[(size_t) i]->setSelected (i == pedalIndex);
}

void StomixAudioProcessorEditor::movePedal (int pedalIndex, int direction)
{
    auto order = processorRef.getChainOrder();

    const auto found = std::find (order.begin(), order.end(), pedalIndex);
    if (found == order.end())
        return;

    const int from = (int) std::distance (order.begin(), found);
    const int to   = from + direction;

    if (to < 0 || to >= stomix::numPedals)
        return;

    std::swap (order[(size_t) from], order[(size_t) to]);

    for (int slot = 0; slot < stomix::numPedals; ++slot)
        setOrderParameter (slot, order[(size_t) slot]);
}

void StomixAudioProcessorEditor::setOrderParameter (int slot, int value)
{
    if (auto* param = apvts.getParameter (stomix::orderParamId (slot)))
        param->setValueNotifyingHost (param->convertTo0to1 ((float) value));
}

void StomixAudioProcessorEditor::openPresetChooser (bool saving)
{
    const auto startDir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);

    fileChooser = std::make_unique<juce::FileChooser> (
        saving ? "Save STOMIX preset" : "Load STOMIX preset",
        startDir,
        "*.stomix");

    const auto chooserFlags = saving
        ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
        : juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;

    juce::Component::SafePointer<StomixAudioProcessorEditor> safeThis (this);

    fileChooser->launchAsync (chooserFlags, [safeThis, saving] (const juce::FileChooser& chooser)
    {
        const auto file = chooser.getResult();

        if (safeThis.getComponent() == nullptr || file == juce::File {})
            return;

        if (saving)
            safeThis->processorRef.savePresetToFile (file.withFileExtension (".stomix"));
        else
            safeThis->processorRef.loadPresetFromFile (file);
    });
}
