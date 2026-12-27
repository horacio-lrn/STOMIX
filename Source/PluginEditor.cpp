#include "PluginEditor.h"
#include "Effects.h"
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
    using stomix::EffectType;

    juce::String levelText (float level)
    {
        return level <= 0.001f ? juce::String ("MUTE") : juce::String (m::levelDb (level), 1) + " dB";
    }

    juce::String msText (float ms)
    {
        return ms < 1000.0f ? juce::String (juce::roundToInt (ms)) + " ms"
                            : juce::String (ms / 1000.0f, 2) + " s";
    }

    juce::String hzText (float hz)
    {
        return juce::String (hz, hz < 10.0f ? 2 : 1) + " Hz";
    }

    juce::String kHzText (float hz)
    {
        return juce::String (hz / 1000.0f, 1) + " kHz";
    }

    /**
        Detail line for the LCD: the real unit behind the percentage. Returns an empty
        string for knobs whose percentage already says everything.
    */
    juce::String detailText (int effect, int knob, double value)
    {
        const float v = (float) value;

        switch (static_cast<EffectType> (effect))
        {
            case EffectType::Overdrive:
                if (knob == 2) return levelText (v);
                break;

            case EffectType::Chorus:
                if (knob == 0) return hzText (m::chorusRateHz (v));
                break;

            case EffectType::Delay:
                if (knob == 0) return msText (m::delayTimeMs (v));
                break;

            case EffectType::Reverb:
                break;

            case EffectType::Distortion:
                if (knob == 0) return juce::String (m::distortionDriveDb (v), 1) + " dB";
                if (knob == 1) return kHzText (m::distortionToneHz (v));
                if (knob == 2) return levelText (v);
                break;

            case EffectType::Fuzz:
                if (knob == 0) return juce::String (m::fuzzDriveDb (v), 1) + " dB";
                if (knob == 1) return kHzText (m::fuzzToneHz (v));
                if (knob == 2) return levelText (v);
                if (knob == 3) return juce::String (m::fuzzBias (v), 2);
                break;

            case EffectType::Compressor:
                if (knob == 0) return juce::String (m::compThresholdDb (v), 1) + " dB";
                if (knob == 1) return juce::String (m::compRatio (v), 1) + ":1";
                if (knob == 2) return msText (m::compAttackMs (v));
                if (knob == 3) return msText (m::compReleaseMs (v));
                if (knob == 4) return juce::String (m::compMakeupDb (v), 1) + " dB";
                break;

            case EffectType::Phaser:
                if (knob == 0) return hzText (m::lfoRateHz (v, 0.05f, 10.0f));
                if (knob == 1) return juce::String (m::phaserDepthOctaves (v), 2) + " oct";
                break;

            case EffectType::Flanger:
                if (knob == 0) return hzText (m::lfoRateHz (v, 0.05f, 5.0f));
                break;

            case EffectType::Tremolo:
                if (knob == 0) return hzText (m::lfoRateHz (v, 0.5f, 20.0f));
                break;

            case EffectType::Bitcrusher:
                if (knob == 0) return juce::String (m::crushBits (v)) + " bit";
                if (knob == 1) return juce::String (m::crushFactor (v), 1) + " x";
                break;

            case EffectType::TapeSaturation:
                if (knob == 0) return juce::String (m::tapeDriveDb (v), 1) + " dB";
                if (knob == 3) return juce::String (m::tapeWowMs (v), 2) + " ms";
                if (knob == 4) return juce::String (m::tapeFlutterMs (v), 2) + " ms";
                break;
        }

        return {};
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

    const auto& table = stomix::effectTable();

    // One panel per effect, built from the same table the DSP and the parameters use.
    for (int e = 0; e < stomix::numPedals; ++e)
    {
        const auto& effect = table[(size_t) e];

        std::vector<PedalPanel::KnobSpec> knobs;
        for (const auto& knob : effect.params)
            knobs.push_back ({ knob.id, knob.label, juce::Point<float> (knob.x, knob.y) });

        panels[(size_t) e] = std::make_unique<PedalPanel> (
            apvts,
            ui::themes::forEffect ((EffectType) e),
            effect.enabledId,
            knobs,
            [e] (int knob, double value) { return detailText (e, knob, value); });

        auto& panel = *panels[(size_t) e];
        panel.onSelected = [this, e] { selectPanel (e); };
        panel.onMove     = [this, e] (int direction) { movePedal (e, direction); };
        pedalboard.addPedal (panel);
    }

    addAndMakeVisible (pedalboard);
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
        apvts, stomix::ParamIDs::masterLevel, masterSlider);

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

    // The pedalboard scrolls horizontally, so it takes the whole rail. Pedals follow chain order.
    const auto chain = area.reduced (juce::roundToInt (w * 0.025f), juce::roundToInt (h * 0.035f));
    pedalboard.setBounds (chain);

    const auto order = processorRef.getChainOrder();
    std::vector<PedalPanel*> ordered;
    ordered.reserve (stomix::numPedals);

    for (int slot = 0; slot < stomix::numPedals; ++slot)
        ordered.push_back (panels[(size_t) order[(size_t) slot]].get());

    pedalboard.layoutPedals (ordered);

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

void StomixAudioProcessorEditor::selectPanel (int effectIndex)
{
    selectedEffect = effectIndex;

    for (int i = 0; i < stomix::numPedals; ++i)
        panels[(size_t) i]->setSelected (i == effectIndex);

    pedalboard.revealPedal (*panels[(size_t) effectIndex]);
}

void StomixAudioProcessorEditor::movePedal (int effectIndex, int direction)
{
    auto order = processorRef.getChainOrder();

    const auto found = std::find (order.begin(), order.end(), effectIndex);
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
