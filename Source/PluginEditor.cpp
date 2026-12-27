#include "PluginEditor.h"
#include "Presets.h"
#include "Mapping.h"

#include <algorithm>
#include <iterator>

namespace
{
    constexpr int baseWidth  = 960;
    constexpr int baseHeight = 600;
    constexpr int minWidth   = 720;
    constexpr int minHeight  = 480;
    constexpr int maxWidth   = 1600;
    constexpr int maxHeight  = 1100;

    // Enclosure colours: brand-neutral, in the spirit of painted stompbox shells.
    const juce::Colour overdriveShell { 0xff5b7a3a };  // olive green
    const juce::Colour chorusShell    { 0xff3f6a8f };  // steel blue
    const juce::Colour delayShell     { 0xffb8862e };  // gold
    const juce::Colour reverbShell    { 0xff56606b };  // slate grey
}

//==============================================================================
StomixAudioProcessorEditor::StomixAudioProcessorEditor (StomixAudioProcessor& p)
    : juce::AudioProcessorEditor (&p),
      processorRef (p),
      apvts (p.apvts)
{
    setLookAndFeel (&lookAndFeel);

    using namespace stomix::ParamIDs;

    panels[(size_t) stomix::PedalType::Overdrive] = std::make_unique<PedalPanel> (
        apvts, "OVERDRIVE", overdriveShell, overdriveEnabled,
        std::vector<PedalPanel::KnobSpec> { { overdriveDrive, "DRIVE" },
                                            { overdriveTone,  "TONE" },
                                            { overdriveLevel, "LEVEL" } });

    panels[(size_t) stomix::PedalType::Chorus] = std::make_unique<PedalPanel> (
        apvts, "CHORUS", chorusShell, chorusEnabled,
        std::vector<PedalPanel::KnobSpec> { { chorusRate,  "RATE" },
                                            { chorusDepth, "DEPTH" },
                                            { chorusMix,   "MIX" } });

    panels[(size_t) stomix::PedalType::Delay] = std::make_unique<PedalPanel> (
        apvts, "DELAY", delayShell, delayEnabled,
        std::vector<PedalPanel::KnobSpec> { { delayTime,     "TIME" },
                                            { delayFeedback, "FEEDBACK" },
                                            { delayMix,      "MIX" } });

    panels[(size_t) stomix::PedalType::Reverb] = std::make_unique<PedalPanel> (
        apvts, "REVERB", reverbShell, reverbEnabled,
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

    selectPanel (0);

    masterLabel.setText ("MASTER", juce::dontSendNotification);
    masterLabel.setJustificationType (juce::Justification::centredLeft);
    masterLabel.setColour (juce::Label::textColourId, stomix::ui::colours::silkscreen);
    addAndMakeVisible (masterLabel);

    masterSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    masterSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 20);
    masterSlider.setColour (juce::Slider::trackColourId, stomix::ui::colours::chrome.darker (0.2f));
    masterSlider.setColour (juce::Slider::thumbColourId, stomix::ui::colours::silkscreen);
    masterSlider.setColour (juce::Slider::backgroundColourId, stomix::ui::colours::ink.withAlpha (0.6f));
    masterSlider.textFromValueFunction = [] (double value) { return stomix::ui::percentText (value); };
    masterSlider.valueFromTextFunction = [] (const juce::String& text)
    {
        return juce::jlimit (0.0, 1.0, text.retainCharacters ("0123456789.-").getDoubleValue() / 100.0);
    };
    addAndMakeVisible (masterSlider);
    masterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        apvts, masterLevel, masterSlider);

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

    for (int slot = 0; slot < stomix::numPedals; ++slot)
        apvts.addParameterListener (stomix::orderParamId (slot), this);

    // Redraw the LCDs and footswitch LEDs regularly, so automation and presets show up.
    startTimerHz (30);

    // Size last: the limits and size changes call resized(), which needs every child to exist.
    setResizable (true, true);
    setResizeLimits (minWidth, minHeight, maxWidth, maxHeight);
    setSize (baseWidth, baseHeight);
    resized();
}

StomixAudioProcessorEditor::~StomixAudioProcessorEditor()
{
    stopTimer();
    cancelPendingUpdate();

    for (int slot = 0; slot < stomix::numPedals; ++slot)
        apvts.removeParameterListener (stomix::orderParamId (slot), this);

    setLookAndFeel (nullptr);
}

//==============================================================================
void StomixAudioProcessorEditor::paint (juce::Graphics& g)
{
    namespace ui = stomix::ui;
    const auto bounds = getLocalBounds().toFloat();
    const float scale = juce::jmin (bounds.getWidth() / (float) baseWidth, bounds.getHeight() / (float) baseHeight);

    // Board background: red-orange gradient with a soft vignette and a fine dot texture.
    juce::ColourGradient background (ui::colours::boardTop, bounds.getX(), bounds.getY(),
                                     ui::colours::boardBottom, bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (background);
    g.fillAll();

    juce::ColourGradient vignette (juce::Colours::transparentBlack, bounds.getCentreX(), bounds.getCentreY(),
                                   juce::Colours::black.withAlpha (0.4f), bounds.getX(), bounds.getY(), true);
    g.setGradientFill (vignette);
    g.fillAll();

    g.setColour (juce::Colours::black.withAlpha (0.07f));
    const int dot = juce::jmax (6, juce::roundToInt (8.0f * scale));
    for (int y = 0; y < getHeight(); y += dot)
        for (int x = (y / dot) % 2 == 0 ? 0 : dot / 2; x < getWidth(); x += dot)
            g.fillRect (x, y, 1, 1);

    // Title and subtitle. Work on copies: paint() must not change the layout rectangles.
    const auto header = headerArea;
    const auto titleArea = header.withWidth (juce::roundToInt (header.getWidth() * 0.5f));

    g.setColour (ui::colours::silkscreen);
    g.setFont (juce::Font (juce::FontOptions (header.getHeight() * 0.55f).withStyle ("Bold")));
    g.drawText ("STOMIX", titleArea, juce::Justification::centredLeft, true);

    g.setColour (ui::colours::silkscreen.withAlpha (0.8f));
    g.setFont (juce::Font (juce::FontOptions (header.getHeight() * 0.22f).withStyle ("Bold")));
    g.drawText ("ALPHA  ·  MULTI-FX PEDALBOARD", header, juce::Justification::centredRight, true);

    // Pedalboard rail the pedals sit on.
    g.setColour (ui::colours::ink.withAlpha (0.35f));
    g.fillRoundedRectangle (boardArea.toFloat(), 16.0f * scale);
    g.setColour (ui::colours::ink.withAlpha (0.6f));
    g.drawRoundedRectangle (boardArea.toFloat(), 16.0f * scale, 1.5f);
}

void StomixAudioProcessorEditor::resized()
{
    if (panels[0] == nullptr)
        return; // called before the constructor has built the panels

    const auto bounds = getLocalBounds();
    const int w = bounds.getWidth();
    const int h = bounds.getHeight();

    auto area = bounds.reduced (juce::roundToInt (w * 0.03f), juce::roundToInt (h * 0.02f));

    headerArea = area.removeFromTop (juce::roundToInt (h * 0.11f));

    auto footer = area.removeFromBottom (juce::roundToInt (h * 0.12f));
    area.removeFromBottom (juce::roundToInt (h * 0.015f));

    boardArea = area;

    // Pedals sit on the board in chain order, left to right.
    auto chain = area.reduced (juce::roundToInt (w * 0.02f), juce::roundToInt (h * 0.03f));
    const int gap = juce::roundToInt (w * 0.015f);
    const int panelWidth = (chain.getWidth() - gap * (stomix::numPedals - 1)) / stomix::numPedals;

    const auto order = processorRef.getChainOrder();
    for (int slot = 0; slot < stomix::numPedals; ++slot)
    {
        auto& panel = *panels[(size_t) order[(size_t) slot]];
        panel.setBounds (chain.getX() + slot * (panelWidth + gap), chain.getY(), panelWidth, chain.getHeight());
    }

    // Footer: master, presets and save/load in one row.
    const int fw = footer.getWidth();
    const int fgap = juce::roundToInt (fw * 0.012f);

    masterLabel.setBounds (footer.removeFromLeft (juce::roundToInt (fw * 0.09f)));
    masterSlider.setBounds (footer.removeFromLeft (juce::roundToInt (fw * 0.34f)));
    footer.removeFromLeft (fgap * 2);
    presetBox.setBounds (footer.removeFromLeft (juce::roundToInt (fw * 0.22f)).reduced (0, juce::roundToInt (h * 0.02f)));
    footer.removeFromLeft (fgap);
    savePresetButton.setBounds (footer.removeFromLeft (juce::roundToInt (fw * 0.13f)).reduced (0, juce::roundToInt (h * 0.02f)));
    footer.removeFromLeft (fgap);
    loadPresetButton.setBounds (footer.removeFromLeft (juce::roundToInt (fw * 0.13f)).reduced (0, juce::roundToInt (h * 0.02f)));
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
    repaint();
}

void StomixAudioProcessorEditor::timerCallback()
{
    for (auto& panel : panels)
        if (panel != nullptr)
            panel->repaint();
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
