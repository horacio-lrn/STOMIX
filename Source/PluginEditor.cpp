#include "PluginEditor.h"
#include "Effects.h"
#include "Mapping.h"
#include "Presets.h"

#include <algorithm>
#include <iterator>

namespace
{
    // Window size: 1040 x 780 shows the twelve pedals without scrolling and keeps the knobs legible.
    constexpr int baseWidth  = 1040;
    constexpr int baseHeight = 780;
    constexpr int minWidth   = 900;
    constexpr int minHeight  = 680;
    constexpr int maxWidth   = 1600;
    constexpr int maxHeight  = 1100;

    namespace ui = stomix::ui;
}

//==============================================================================
StomixAudioProcessorEditor::StomixAudioProcessorEditor (StomixAudioProcessor& p)
    : juce::AudioProcessorEditor (&p),
      processorRef (p),
      apvts (p.apvts),
      boardTexture (ui::textures::grain (256, 7)),
      plateTexture (ui::textures::brushed (256, 99)),
      pedalboard (apvts,
                  [this] (int effect) { openEditor (effect); },
                  [this] (int effect, int slot) { processorRef.moveEffectToSlot (effect, slot); }),
      editorView (apvts, [this] (int effect, int direction) { processorRef.moveEffectToSlot (effect, processorRef.chainSlotOf (effect) + direction); })
{
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (pedalboard);
    addAndMakeVisible (editorView);

    for (auto* tab : { &pedalboardTab, &editorTab })
    {
        tab->setClickingTogglesState (true);
        tab->setRadioGroupId (1);
        tab->setColour (juce::TextButton::buttonColourId,   juce::Colour (0xff2a2c30));
        tab->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffe9e2d0));
        tab->setColour (juce::TextButton::textColourOffId,  ui::colours::silkscreen.withAlpha (0.6f));
        tab->setColour (juce::TextButton::textColourOnId,   ui::colours::ink);
        addAndMakeVisible (*tab);
    }

    pedalboardTab.setButtonText ("PEDALBOARD");
    editorTab.setButtonText ("EDITOR");
    pedalboardTab.onClick = [this] { showTab (0); };
    editorTab.onClick     = [this] { showTab (1); };

    masterLabel.setText ("MASTER", juce::dontSendNotification);
    masterLabel.setJustificationType (juce::Justification::centredLeft);
    masterLabel.setColour (juce::Label::textColourId, ui::colours::silkscreen);
    addAndMakeVisible (masterLabel);

    addAndMakeVisible (masterSlider);
    masterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        apvts, stomix::ParamIDs::masterLevel, masterSlider);

    globalBypassButton.setButtonText ("GLOBAL BYPASS");
    globalBypassButton.setClickingTogglesState (true);
    globalBypassButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffb83a2e));
    globalBypassButton.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    addAndMakeVisible (globalBypassButton);
    globalBypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        apvts, stomix::ParamIDs::globalBypass, globalBypassButton);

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

    // Keeps the LEDs, bypass dimming and LCD readouts in step with automation and presets.
    addAndMakeVisible (levelMeters);

    startTimerHz (30);

    showTab (0);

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

    // Dark anthracite background with a fine grain and a soft vignette.
    juce::ColourGradient background (juce::Colour (0xff2b2d31), bounds.getX(), bounds.getY(),
                                     juce::Colour (0xff0d0e10), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (background);
    g.fillAll();

    g.setTiledImageFill (boardTexture, 0, 0, 0.12f);
    g.fillAll();

    juce::ColourGradient vignette (juce::Colours::transparentBlack, bounds.getCentreX(), bounds.getCentreY(),
                                   juce::Colours::black.withAlpha (0.5f), bounds.getX(), bounds.getY(), true);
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
    g.drawText ("ALPHA  -  MULTI-FX PEDALBOARD", headerArea.reduced (headerArea.getWidth() / 14, 0).withRight (meterArea.getX() - 8),
                juce::Justification::centredRight, true);

    // Content area: a slightly deeper panel the pedals sit on.
    g.setColour (juce::Colour (0xff121315).withAlpha (0.92f));
    g.fillRoundedRectangle (contentArea.toFloat(), 18.0f * scale);
    g.setColour (juce::Colour (0xff3a3d42));
    g.drawRoundedRectangle (contentArea.toFloat(), 18.0f * scale, 1.5f * scale);

    // Footer strip behind the master and preset controls. It is the same in both tabs.
    g.setColour (juce::Colour (0xff1a1b1e));
    g.fillRoundedRectangle (footerArea.toFloat(), 12.0f * scale);
}

void StomixAudioProcessorEditor::resized()
{
    const auto bounds = getLocalBounds();
    const int w = bounds.getWidth();
    const int h = bounds.getHeight();

    auto area = bounds.reduced (juce::roundToInt (w * 0.03f), juce::roundToInt (h * 0.025f));

    headerArea = area.removeFromTop (juce::roundToInt (h * 0.10f));

    // Meters sit at the right end of the header; the plate itself is unchanged.
    const int meterW = juce::roundToInt (headerArea.getWidth() * 0.26f);
    meterArea = headerArea.withLeft (headerArea.getRight() - meterW)
                          .reduced (headerArea.getHeight() / 8, headerArea.getHeight() / 5);
    levelMeters.setBounds (meterArea);
    area.removeFromTop (juce::roundToInt (h * 0.015f));

    tabArea = area.removeFromTop (juce::roundToInt (h * 0.055f));
    area.removeFromTop (juce::roundToInt (h * 0.015f));

    footerArea = area.removeFromBottom (juce::roundToInt (h * 0.11f));
    area.removeFromBottom (juce::roundToInt (h * 0.015f));

    contentArea = area;

    // Tabs sit under the header, on the left.
    auto tabs = tabArea;
    pedalboardTab.setBounds (tabs.removeFromLeft (juce::jmin (200, juce::roundToInt (w * 0.2f))).reduced (0, 4));
    tabs.removeFromLeft (8);
    editorTab.setBounds (tabs.removeFromLeft (juce::jmin (130, juce::roundToInt (w * 0.14f))).reduced (0, 4));

    // Both views share the content area; only the visible one is shown.
    pedalboard.setBounds (contentArea);
    editorView.setBounds (contentArea);
    pedalboard.setChainPositions (processorRef.getChainOrder());

    // Footer: master on the left, presets and save/load on the right.
    auto footer = footerArea.reduced (juce::roundToInt (w * 0.015f), juce::roundToInt (h * 0.02f));
    const int fw = footer.getWidth();
    const int fh = footer.getHeight();
    const int fgap = juce::roundToInt (fw * 0.012f);

    masterLabel.setBounds (footer.removeFromLeft (juce::roundToInt (fw * 0.09f)));
    masterSlider.setBounds (footer.removeFromLeft (juce::roundToInt (fw * 0.26f)));
    globalBypassButton.setBounds (footer.removeFromLeft (juce::roundToInt (fw * 0.14f))
                                      .reduced (0, juce::roundToInt (fh * 0.2f)));
    footer.removeFromLeft (fgap * 3);

    presetBox.setBounds (footer.removeFromLeft (juce::roundToInt (fw * 0.18f)).reduced (0, juce::roundToInt (fh * 0.2f)));
    footer.removeFromLeft (fgap);
    savePresetButton.setBounds (footer.removeFromLeft (juce::roundToInt (fw * 0.13f)).reduced (0, juce::roundToInt (fh * 0.2f)));
    footer.removeFromLeft (fgap);
    loadPresetButton.setBounds (footer.removeFromLeft (juce::roundToInt (fw * 0.13f)).reduced (0, juce::roundToInt (fh * 0.2f)));
}

//==============================================================================
void StomixAudioProcessorEditor::parameterChanged (const juce::String&, float)
{
    // Chain order changed (from the UI, host automation or a preset). Update on the message thread.
    triggerAsyncUpdate();
}

void StomixAudioProcessorEditor::handleAsyncUpdate()
{
    resized();
    repaint();
}

void StomixAudioProcessorEditor::timerCallback()
{
    pedalboard.refresh();
    editorView.refresh();
    levelMeters.update (processorRef.meters);
}

void StomixAudioProcessorEditor::openEditor (int effect)
{
    editorView.showEffect (effect);
    showTab (1);
}

void StomixAudioProcessorEditor::showTab (int tab)
{
    currentTab = tab;

    pedalboard.setVisible (tab == 0);
    editorView.setVisible (tab == 1);

    pedalboardTab.setToggleState (tab == 0, juce::dontSendNotification);
    editorTab.setToggleState (tab == 1, juce::dontSendNotification);

    // The grid highlights whichever pedal the editor is showing.
    pedalboard.setSelected (editorView.currentEffect());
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
