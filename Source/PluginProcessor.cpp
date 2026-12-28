#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Mapping.h"
#include "Presets.h"

#include <algorithm>

// Parameter IDs are unchanged from earlier versions, so host automation lanes keep their targets.

namespace
{
    constexpr double fadeSeconds = 0.03;
    constexpr int minScratchSamples = 512;
}

//==============================================================================
StomixAudioProcessor::StomixAudioProcessor()
    : juce::AudioProcessor (BusesProperties()
                                .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STOMIX_STATE", stomix::createParameterLayout())
{
    const auto& table = stomix::effectTable();
    jassert (table.size() == (size_t) stomix::numPedals);

    for (int e = 0; e < stomix::numPedals; ++e)
    {
        const auto& effect = table[(size_t) e];
        jassert (effect.params.size() <= (size_t) maxParamsPerEffect);

        pEnabled[(size_t) e] = apvts.getRawParameterValue (effect.enabledId);

        for (size_t i = 0; i < effect.params.size(); ++i)
            pParams[(size_t) e][i] = apvts.getRawParameterValue (effect.params[i].id);
    }

    pMasterLevel = apvts.getRawParameterValue (stomix::ParamIDs::masterLevel);
    pGlobalBypass = apvts.getRawParameterValue (stomix::ParamIDs::globalBypass);

    for (int slot = 0; slot < stomix::numPedals; ++slot)
        pOrder[(size_t) slot] = apvts.getRawParameterValue (stomix::orderParamId (slot));
}

//==============================================================================
void StomixAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    overdrive.prepare (sampleRate);
    chorus.prepare (sampleRate);
    delay.prepare (sampleRate);
    reverb.prepare (sampleRate);
    distortion.prepare (sampleRate);
    fuzz.prepare (sampleRate);
    compressor.prepare (sampleRate);
    phaser.prepare (sampleRate);
    flanger.prepare (sampleRate);
    tremolo.prepare (sampleRate);
    bitcrusher.prepare (sampleRate);
    tape.prepare (sampleRate);

    for (int e = 0; e < stomix::numPedals; ++e)
    {
        auto& fade = fades[(size_t) e];
        fade.reset (sampleRate, fadeSeconds);
        fade.setCurrentAndTargetValue (isOn (pEnabled[(size_t) e]) ? 1.0f : 0.0f);
    }

    dryScratch.setSize (2, juce::jmax (minScratchSamples, samplesPerBlock), false, false, true);
    bypassDry.setSize (2, juce::jmax (minScratchSamples, samplesPerBlock), false, false, true);

    globalWet.reset (sampleRate, fadeSeconds);
    globalWet.setCurrentAndTargetValue (isOn (pGlobalBypass) ? 0.0f : 1.0f);

    lastMasterGain = stomix::map::levelGain (pMasterLevel->load());
}

void StomixAudioProcessor::releaseResources()
{
    overdrive.reset();
    chorus.reset();
    delay.reset();
    reverb.reset();
    distortion.reset();
    fuzz.reset();
    compressor.reset();
    phaser.reset();
    flanger.reset();
    tremolo.reset();
    bitcrusher.reset();
    tape.reset();
}

bool StomixAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // STOMIX is a stereo-in / stereo-out audio effect.
    if (layouts.getMainInputChannelSet()  != juce::AudioChannelSet::stereo()) return false;
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;

    return true;
}

//==============================================================================
void StomixAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    namespace m = stomix::map;
    const int numSamples = buffer.getNumSamples();

    for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    for (int ch = 0; ch < 2; ++ch)
        meters.offer (ch, buffer.getMagnitude (ch, 0, numSamples));

    // Global Bypass: 30 ms crossfade between the input and the processed signal.
    // When fully bypassed the chain is skipped; the master gain below still applies.
    globalWet.setTargetValue (isOn (pGlobalBypass) ? 0.0f : 1.0f);

    const bool fullyBypassed = ! globalWet.isSmoothing() && globalWet.getCurrentValue() <= 0.0f;

    if (! fullyBypassed)
    {
        const bool crossfading = globalWet.isSmoothing();

        if (crossfading)
            for (int ch = 0; ch < 2; ++ch)
                bypassDry.copyFrom (ch, 0, buffer, ch, 0, numSamples);

        const auto order = getChainOrder();

        for (int slot = 0; slot < stomix::numPedals; ++slot)
            processEffect (order[(size_t) slot], buffer);

        if (crossfading)
        {
            for (int n = 0; n < numSamples; ++n)
            {
                const float wet = globalWet.getNextValue();

                for (int ch = 0; ch < 2; ++ch)
                    buffer.setSample (ch, n, bypassDry.getSample (ch, n) * (1.0f - wet)
                                             + buffer.getSample (ch, n) * wet);
            }
        }
    }

    // Master level, ramped across the block to avoid zipper noise.
    const float targetGain = m::levelGain (pMasterLevel->load());
    buffer.applyGainRamp (0, numSamples, lastMasterGain, targetGain);
    lastMasterGain = targetGain;

    for (int ch = 0; ch < 2; ++ch)
        meters.offer (2 + ch, buffer.getMagnitude (ch, 0, numSamples));
}

void StomixAudioProcessor::processEffect (int effect, juce::AudioBuffer<float>& buffer)
{
    auto& fade = fades[(size_t) effect];
    const bool on = isOn (pEnabled[(size_t) effect]);
    const int n = buffer.getNumSamples();

    fade.setTargetValue (on ? 1.0f : 0.0f);

    if (! fade.isSmoothing())
    {
        if (fade.getCurrentValue() <= 0.0f)
            return;                       // fully bypassed: the signal passes untouched

        if (fade.getCurrentValue() >= 1.0f)
        {
            runEffect (effect, buffer);   // fully active
            return;
        }
    }

    // Transition: keep the dry signal and blend it with the processed one per sample.
    if (n > dryScratch.getNumSamples())
    {
        // A host block larger than we prepared for: switch without a fade rather than allocate.
        fade.setCurrentAndTargetValue (on ? 1.0f : 0.0f);
        if (on)
            runEffect (effect, buffer);
        return;
    }

    const int chs = juce::jmin (2, buffer.getNumChannels());
    for (int ch = 0; ch < chs; ++ch)
        dryScratch.copyFrom (ch, 0, buffer, ch, 0, n);

    runEffect (effect, buffer);

    for (int i = 0; i < n; ++i)
    {
        const float g = fade.getNextValue();

        for (int ch = 0; ch < chs; ++ch)
        {
            const float dry = dryScratch.getSample (ch, i);
            buffer.setSample (ch, i, dry * (1.0f - g) + buffer.getSample (ch, i) * g);
        }
    }
}

void StomixAudioProcessor::runEffect (int effect, juce::AudioBuffer<float>& buffer)
{
    namespace m = stomix::map;
    const auto& P = pParams[(size_t) effect];
    const auto v = [&P] (int i) { return P[(size_t) i]->load(); };

    switch (static_cast<stomix::EffectType> (effect))
    {
        case stomix::EffectType::Overdrive:
            overdrive.process (buffer, { m::overdriveDrive (v (0)), v (1), m::levelDb (v (2)) });
            break;

        case stomix::EffectType::Chorus:
            chorus.process (buffer, { m::chorusRateHz (v (0)), m::chorusDepth (v (1)), v (2) });
            break;

        case stomix::EffectType::Delay:
            delay.process (buffer, { m::delayTimeMs (v (0)), m::delayFeedback (v (1)), v (2) });
            break;

        case stomix::EffectType::Reverb:
            reverb.process (buffer, { v (0), v (1), v (2), v (3) });
            break;

        case stomix::EffectType::Distortion:
            distortion.process (buffer, { m::distortionDriveDb (v (0)), m::distortionToneHz (v (1)), m::levelDb (v (2)) });
            break;

        case stomix::EffectType::Fuzz:
            // Table order: FUZZ, TONE, VOLUME, BIAS.
            fuzz.process (buffer, { m::fuzzDriveDb (v (0)), m::fuzzBias (v (3)), m::fuzzToneHz (v (1)), m::levelGain (v (2)) });
            break;

        case stomix::EffectType::Compressor:
            compressor.process (buffer, { m::compThresholdDb (v (0)), m::compRatio (v (1)),
                                          m::compAttackMs (v (2)), m::compReleaseMs (v (3)),
                                          m::compMakeupDb (v (4)) });
            break;

        case stomix::EffectType::Phaser:
            phaser.process (buffer, { m::lfoRateHz (v (0), 0.05f, 10.0f), m::phaserDepthOctaves (v (1)),
                                      m::bipolar (v (2), 0.85f), v (3) });
            break;

        case stomix::EffectType::Flanger:
            flanger.process (buffer, { m::lfoRateHz (v (0), 0.05f, 5.0f), v (1),
                                       m::bipolar (v (2), 0.9f), v (3) });
            break;

        case stomix::EffectType::Tremolo:
            tremolo.process (buffer, { m::lfoRateHz (v (0), 0.5f, 20.0f), v (1), v (2), v (3) });
            break;

        case stomix::EffectType::Bitcrusher:
            bitcrusher.process (buffer, { m::crushBits (v (0)), m::crushFactor (v (1)), v (2), m::levelGain (v (3)) });
            break;

        case stomix::EffectType::TapeSaturation:
            tape.process (buffer, { m::tapeDriveDb (v (0)), m::tapeBias (v (1)), v (2),
                                    m::tapeWowMs (v (3)), m::tapeFlutterMs (v (4)), v (5) });
            break;
    }
}

//==============================================================================
juce::AudioProcessorEditor* StomixAudioProcessor::createEditor()
{
    return new StomixAudioProcessorEditor (*this);
}

//==============================================================================
stomix::ChainOrder StomixAudioProcessor::getChainOrder() const
{
    stomix::ChainOrder order {};
    bool used[stomix::numPedals] {};
    bool valid = true;

    for (int slot = 0; slot < stomix::numPedals && valid; ++slot)
    {
        const int value = juce::roundToInt (pOrder[(size_t) slot]->load());

        if (value < 0 || value >= stomix::numPedals || used[value])
            valid = false;
        else
        {
            used[value] = true;
            order[(size_t) slot] = value;
        }
    }

    if (! valid)
        for (int slot = 0; slot < stomix::numPedals; ++slot)
            order[(size_t) slot] = slot;

    return order;
}

int StomixAudioProcessor::chainSlotOf (int effect) const
{
    const auto order = getChainOrder();

    for (int slot = 0; slot < stomix::numPedals; ++slot)
        if (order[(size_t) slot] == effect)
            return slot;

    return -1;
}

bool StomixAudioProcessor::moveEffectToSlot (int effect, int toSlot)
{
    auto order = getChainOrder();
    const int fromSlot = chainSlotOf (effect);

    if (fromSlot < 0 || toSlot < 0 || toSlot >= stomix::numPedals || fromSlot == toSlot)
        return false;

    // Rotating the block between the two positions puts the moved effect on toSlot
    // and shifts the others by one place.
    if (fromSlot < toSlot)
        std::rotate (order.begin() + fromSlot, order.begin() + fromSlot + 1, order.begin() + toSlot + 1);
    else
        std::rotate (order.begin() + toSlot, order.begin() + fromSlot, order.begin() + fromSlot + 1);

    for (int slot = 0; slot < stomix::numPedals; ++slot)
    {
        if (auto* param = apvts.getParameter (stomix::orderParamId (slot)))
            param->setValueNotifyingHost (param->convertTo0to1 ((float) order[(size_t) slot]));
    }

    return true;
}

void StomixAudioProcessor::applyFactoryPreset (int index)
{
    const auto& presets = stomix::getFactoryPresets();

    if (index < 0 || index >= (int) presets.size())
        return;

    // Start from defaults so a preset only has to name what it changes.
    for (auto* param : getParameters())
        param->setValueNotifyingHost (param->getDefaultValue());

    for (const auto& [id, value] : presets[(size_t) index].values)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
    }
}

//==============================================================================
// State handling

std::unique_ptr<juce::XmlElement> StomixAudioProcessor::stateToXml()
{
    auto state = apvts.copyState();
    state.setProperty ("stomixStateVersion", stomix::stateVersion, nullptr);
    return std::unique_ptr<juce::XmlElement> (state.createXml());
}

bool StomixAudioProcessor::restoreFromXml (juce::XmlElement& xml)
{
    if (! xml.hasTagName (apvts.state.getType().toString()))
        return false;

    migrateLegacyState (xml);
    fillMissingParameters (xml);

    const auto restored = juce::ValueTree::fromXml (xml);

    if (! restored.isValid())
        return false;

    apvts.replaceState (restored);
    return true;
}

void StomixAudioProcessor::migrateLegacyState (juce::XmlElement& xml)
{
    // States without a version, or with an older one, store internal units.
    if (xml.getIntAttribute ("stomixStateVersion", 1) >= stomix::stateVersion)
        return;

    namespace m = stomix::map;
    using namespace stomix::ParamIDs;

    for (auto* param = xml.getFirstChildElement(); param != nullptr; param = param->getNextElement())
    {
        if (! param->hasTagName ("PARAM"))
            continue;

        const auto id = param->getStringAttribute ("id");
        const auto old = param->getDoubleAttribute ("value");
        float converted = (float) old;

        if      (id == overdriveDrive) converted = m::overdriveDriveInverse ((float) old);
        else if (id == overdriveLevel) converted = m::levelPercentFromDb ((float) old);
        else if (id == chorusRate)     converted = m::chorusRatePercentFromHz ((float) old);
        else if (id == delayTime)      converted = m::delayTimePercentFromMs ((float) old);
        else if (id == delayFeedback)  converted = m::delayFeedbackPercentFromValue ((float) old);
        else if (id == masterLevel)    converted = m::levelPercentFromDb ((float) old);
        else continue;                 // Booleans, chorus depth/mix, reverb and order: already 0..1 or unchanged.

        param->setAttribute ("value", (double) juce::jlimit (0.0f, 1.0f, converted));
    }

    xml.setAttribute ("stomixStateVersion", stomix::stateVersion);
}

void StomixAudioProcessor::fillMissingParameters (juce::XmlElement& xml)
{
    juce::StringArray present;

    for (auto* param = xml.getFirstChildElement(); param != nullptr; param = param->getNextElement())
        if (param->hasTagName ("PARAM"))
            present.add (param->getStringAttribute ("id"));

    // Parameters added after the state was saved take their defaults, so a restored
    // preset never inherits whatever values the previous patch happened to have.
    for (const auto& id : stomix::allParameterIds())
    {
        if (present.contains (id))
            continue;

        auto* param = apvts.getParameter (id);
        if (param == nullptr)
            continue;

        auto* element = xml.createNewChildElement ("PARAM");
        element->setAttribute ("id", id);
        element->setAttribute ("value", (double) param->convertFrom0to1 (param->getDefaultValue()));
    }
}

bool StomixAudioProcessor::savePresetToFile (const juce::File& file)
{
    const auto xml = stateToXml();

    if (xml == nullptr)
        return false;

    return xml->writeTo (file);
}

bool StomixAudioProcessor::loadPresetFromFile (const juce::File& file)
{
    juce::XmlDocument document (file);
    std::unique_ptr<juce::XmlElement> xml (document.getDocumentElement());

    if (xml == nullptr)
        return false;

    return restoreFromXml (*xml);
}

void StomixAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    const auto xml = stateToXml();

    if (xml == nullptr)
        return;

    copyXmlToBinary (*xml, destData);
}

void StomixAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 0)
        return;

    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));

    if (xml != nullptr)
        restoreFromXml (*xml);
}

//==============================================================================
// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new StomixAudioProcessor();
}
