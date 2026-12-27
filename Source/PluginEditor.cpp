#include "PluginEditor.h"
#include "Mapping.h"
#include "Presets.h"

#include <algorithm>
#include <iterator>

namespace
{
    constexpr int baseWidth  = 1000;
    constexpr int baseHeight = 680;
    constexpr int minWidth   = 760;
    constexpr int minHeight  = 560;
    constexpr int maxWidth   = 1600;
    constexpr int maxHeight  = 1100;

    namespace ui = stomix::ui;
    namespace m  = stomix::map;

    // Each pedal's knob layout. Positions are fractions of the pedal's width and height.
    // They differ on purpose: the four units should not look like copies of one another.
    const ui::PedalPanel::KnobSpec overdriveKnobs[] {
        { stomix::ParamIDs::overdriveDrive, "DRIVE", { 0.30f, 0.355f } },
        { stomix::ParamIDs::overdriveTone,  "TONE",  { 0.70f, 0.355f } },
        { stomix::ParamIDs::overdriveLevel, "LEVEL", { 0.50f, 0.590f } } };

    const ui::PedalPanel::KnobSpec delayKnobs[] {
        { stomix::ParamIDs::delayTime,     "TIME",     { 0.50f, 0.355f } },
        { stomix::ParamIDs::delayFeedback, "FEEDBACK", { 0.30f, 0.590f } },
        { stomix::ParamIDs::delayMix,      "MIX",      { 0.70f, 0.590f } } };

    const ui::PedalPanel::KnobSpec chorusKnobs[] {
        { stomix::ParamIDs::chorusRate,  "RATE",  { 0.30f, 0.355f } },
        { stomix::ParamIDs::chorusDepth, "DEPTH", { 0.70f, 0.355f } },
        { stomix::ParamIDs::chorusMix,   "MIX",   { 0.30f, 0.590f } } };

    const ui::PedalPanel::KnobSpec reverbKnobs[] {
        { stomix::ParamIDs::reverbSize,    "SIZE",    { 0.30f, 0.355f } },
        { stomix::ParamIDs::reverbDecay,   "DECAY",   { 0.70f, 0.355f } },
        { stomix::ParamIDs::reverbDamping, "DAMPING", { 0.30f, 0.590f } },
        { stomix::ParamIDs::reverbMix,     "MIX",     { 0.70f, 0.590f } } };

    /** Detail line for the LCD: the real unit behind the percentage. */
    juce::String overdriveDetail (int index, double value)
    {
        if (index != 2)
            return {};

        if (value <= 0.001)
            return "MUTE";

        return juce::String (m::levelDb ((float) value), 1) + " dB";
    }

    juce::String delayDetail (int index, double value)
    {
        if (index != 0)
            return {};

        const float ms = m::delayTimeMs ((float) value);
        return ms < 1000.0f ? juce::String (juce::roundToInt (ms)) + " ms"
                            : juce::String (ms / 1000.0f, 2) + " s";
    }

    juce::String chorusDetail (int index, double value)
    {
        if (index != 0)
            return {};

        return juce::String (m::chorusRateHz ((float) value), 2) + " Hz";
    }
}

//==============================================================================
StomixAudioProcessorEditor::StomixAudioProcessorEditor (StomixAudioProcessor& p)
    : juce::AudioProcessorEditor (&p),
      processorRef (p),
      apvts (p.apvts),
      boardTexture (ui::textures::grain (256, 7)),
      plateTexture (ui::textures::brushed (256, 99))
{
    setLookAndFeel (&lookAndFeel);

    using namespace stomix::ParamIDs;

    panels[(size_t) stomix::PedalType::Overdrive] = std::make_unique<PedalPanel> (
        apvts, ui::themes::overdrive(), overdriveEnabled,
        std::vector<PedalPanel::KnobSpec> (std::begin (overdriveKnobs), std::end (overdriveKnobs)),
        overdriveDetail);

    panels[(size_t) stomix::PedalType::Chorus] = std::make_unique<PedalPanel> (
        apvts, ui::themes::chorus(), chorusEnabled,
        std::vector<PedalPanel::KnobSpec> (std::begin (chorusKnobs), std::end (chorusKnobs)),
        chorusDetail);

    panels[(size_t) stomix::PedalType::Delay] = std::make_unique<PedalPanel> (
        apvts, ui::themes::delay(), delayEnabled,
        std::vector<PedalPanel::KnobSpec> (std::begin (delayKnobs), std::end (delayKnobs)),
        delayDetail);

    panels[(size_t) stomix::PedalType::Reverb] = std::make_unique<PedalPanel> (
        apvts, ui::themes::reverb(), reverbEnabled,
        std::vector<PedalPanel::KnobSpec> (std::begin (reverbKnobs), std::end (reverbKnobs)));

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
    masterLabel.setColour (juce::Label::textColourId, ui::colours::silkscreen);
    addAndMakeVisible (masterLabel);

    masterSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    masterSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 22);
    masterSlider.setColour (juce::Slider::trackColourId, ui::colours::chrome);
    masterSlider.textFromValueFunction = [] (double value) { return ui::percentText (value); };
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

    // Keeps the LCDs, LEDs and bypass dimming in step with automation and presets.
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
    const auto bounds = getLocalBounds().toFloat();
    const float scale = juce::jmin (bounds.getWidth() / (float) baseWidth,
                                    bounds.getHeight() / (float) baseHeight);

    // Board: red-orange gradient, a soft vignette and a fine grain.
    juce::ColourGradient background (ui::colours::boardTop, bounds.getX(), bounds.getY(),
                                     ui::colours::boardBottom, bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (background);
    g.fillAll();

    g.setTiledImageFill (boardTexture, 0, 0, 0.35f);
    g.fillAll();

    juce::ColourGradient vignette (juce::Colours::transparentBlack, bounds.getCentreX(), bounds.getCentreY(),
                                   juce::Colours::black.withAlpha (0.42f), bounds.getX(), bounds.getY(), true);
    g.setGradientFill (vignette);
    g.fillAll();

    // Header plate: brushed metal with corner screws and the STOMIX wordmark.
    const auto plate = headerArea.toFloat();
    const float plateCorner = plate.getHeight() * 0.18f;

    juce::DropShadow (juce::Colours::black.withAlpha (0.55f), juce::roundToInt (8.0f * scale),
                      juce::Point<int> (0, juce::roundToInt (4.0f * scale)))
        .drawForRectangle (g, headerArea);

    juce::ColourGradient plateFill (ui::colours::chrome.brighter (0.2f), plate.getX(), plate.getY(),
                                    ui::colours::chrome.darker (0.45f), plate.getX(), plate.getBottom(), false);
    g.setGradientFill (plateFill);
    g.fillRoundedRectangle (plate, plateCorner);
    g.setTiledImageFill (plateTexture, 0, 0, 0.35f);
    g.fillRoundedRectangle (plate, plateCorner);

    g.setColour (ui::colours::ink.withAlpha (0.8f));
    g.drawRoundedRectangle (plate, plateCorner, 1.5f * scale);

    const float screw = plate.getHeight() * 0.13f;
    for (auto p : { juce::Point<float> (plate.getX() + plateCorner, plate.getY() + plateCorner * 0.8f),
                    juce::Point<float> (plate.getRight() - plateCorner, plate.getY() + plateCorner * 0.8f),
                    juce::Point<float> (plate.getX() + plateCorner, plate.getBottom() - plateCorner * 0.8f),
                    juce::Point<float> (plate.getRight() - plateCorner, plate.getBottom() - plateCorner * 0.8f) })
    {
        g.setColour (ui::colours::ink.withAlpha (0.45f));
        g.fillEllipse (juce::Rectangle<float> (screw, screw).withCentre (p).translated (0.8f, 1.0f));
        g.setColour (ui::colours::chrome.brighter (0.4f));
        g.fillEllipse (juce::Rectangle<float> (screw, screw).withCentre (p));
        g.setColour (ui::colours::ink.withAlpha (0.8f));
        g.drawLine (p.x - screw * 0.3f, p.y, p.x + screw * 0.3f, p.y, screw * 0.12f);
    }

    g.setColour (ui::colours::ink);
    g.setFont (juce::Font (juce::FontOptions (plate.getHeight() * 0.55f).withStyle ("Bold")));
    g.drawText ("STOMIX", headerArea.reduced (headerArea.getWidth() / 14, 0),
                juce::Justification::centredLeft, true);

    g.setColour (ui::colours::ink.withAlpha (0.75f));
    g.setFont (juce::Font (juce::FontOptions (plate.getHeight() * 0.22f).withStyle ("Bold")));
    g.drawText ("ALPHA  -  MULTI-FX PEDALBOARD", headerArea.reduced (headerArea.getWidth() / 14, 0),
                juce::Justification::centredRight, true);

    // Pedalboard rail the units sit on.
    g.setColour (ui::colours::ink.withAlpha (0.38f));
    g.fillRoundedRectangle (boardArea.toFloat(), 18.0f * scale);
    g.setColour (ui::colours::ink.withAlpha (0.6f));
    g.drawRoundedRectangle (boardArea.toFloat(), 18.0f * scale, 1.5f * scale);

    // Footer strip behind the master and preset controls.
    g.setColour (ui::colours::ink.withAlpha (0.3f));
    g.fillRoundedRectangle (footerArea.toFloat(), 12.0f * scale);
}

void StomixAudioProcessorEditor::resized()
{
    if (panels[0] == nullptr)
        return; // called before the constructor has built the panels

    const auto bounds = getLocalBounds();
    const int w = bounds.getWidth();
    const int h = bounds.getHeight();

    auto area = bounds.reduced (juce::roundToInt (w * 0.03f), juce::roundToInt (h * 0.025f));

    headerArea = area.removeFromTop (juce::roundToInt (h * 0.10f));
    area.removeFromTop (juce::roundToInt (h * 0.02f));

    footerArea = area.removeFromBottom (juce::roundToInt (h * 0.11f));
    area.removeFromBottom (juce::roundToInt (h * 0.02f));

    boardArea = area;

    // Pedals sit on the board in chain order, left to right.
    auto chain = area.reduced (juce::roundToInt (w * 0.025f), juce::roundToInt (h * 0.035f));
    const int gap = juce::roundToInt (w * 0.02f);
    const int panelWidth = (chain.getWidth() - gap * (stomix::numPedals - 1)) / stomix::numPedals;

    const auto order = processorRef.getChainOrder();
    for (int slot = 0; slot < stomix::numPedals; ++slot)
    {
        auto& panel = *panels[(size_t) order[(size_t) slot]];
        panel.setBounds (chain.getX() + slot * (panelWidth + gap), chain.getY(), panelWidth, chain.getHeight());
    }

    // Footer: master on the left, presets and save/load on the right.
    auto footer = footerArea.reduced (juce::roundToInt (w * 0.015f), juce::roundToInt (h * 0.02f));
    const int fw = footer.getWidth();
    const int fh = footer.getHeight();
    const int fgap = juce::roundToInt (fw * 0.012f);

    masterLabel.setBounds (footer.removeFromLeft (juce::roundToInt (fw * 0.09f)));
    masterSlider.setBounds (footer.removeFromLeft (juce::roundToInt (fw * 0.34f)));
    footer.removeFromLeft (fgap * 3);

    presetBox.setBounds (footer.removeFromLeft (juce::roundToInt (fw * 0.22f)).reduced (0, juce::roundToInt (fh * 0.2f)));
    footer.removeFromLeft (fgap);
    savePresetButton.setBounds (footer.removeFromLeft (juce::roundToInt (fw * 0.13f)).reduced (0, juce::roundToInt (fh * 0.2f)));
    footer.removeFromLeft (fgap);
    loadPresetButton.setBounds (footer.removeFromLeft (juce::roundToInt (fw * 0.13f)).reduced (0, juce::roundToInt (fh * 0.2f)));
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
            panel->refresh();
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
