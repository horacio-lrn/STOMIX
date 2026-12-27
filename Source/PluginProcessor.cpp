#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Mapping.h"
#include "Presets.h"

// Parameter IDs are unchanged from Alpha 0.1, so host automation lanes keep their targets.

//==============================================================================
StomixAudioProcessor::StomixAudioProcessor()
    : juce::AudioProcessor (BusesProperties()
                                .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STOMIX_STATE", stomix::createParameterLayout())
{
    using namespace stomix::ParamIDs;

    pOvEnabled  = apvts.getRawParameterValue (overdriveEnabled);
    pOvDrive    = apvts.getRawParameterValue (overdriveDrive);
    pOvTone     = apvts.getRawParameterValue (overdriveTone);
    pOvLevel    = apvts.getRawParameterValue (overdriveLevel);

    pChEnabled  = apvts.getRawParameterValue (chorusEnabled);
    pChRate     = apvts.getRawParameterValue (chorusRate);
    pChDepth    = apvts.getRawParameterValue (chorusDepth);
    pChMix      = apvts.getRawParameterValue (chorusMix);

    pDlEnabled  = apvts.getRawParameterValue (delayEnabled);
    pDlTime     = apvts.getRawParameterValue (delayTime);
    pDlFeedback = apvts.getRawParameterValue (delayFeedback);
    pDlMix      = apvts.getRawParameterValue (delayMix);

    pRvEnabled  = apvts.getRawParameterValue (reverbEnabled);
    pRvSize     = apvts.getRawParameterValue (reverbSize);
    pRvDecay    = apvts.getRawParameterValue (reverbDecay);
    pRvDamping  = apvts.getRawParameterValue (reverbDamping);
    pRvMix      = apvts.getRawParameterValue (reverbMix);

    pMasterLevel = apvts.getRawParameterValue (masterLevel);

    for (int slot = 0; slot < stomix::numPedals; ++slot)
        pOrder[(size_t) slot] = apvts.getRawParameterValue (stomix::orderParamId (slot));
}

//==============================================================================
void StomixAudioProcessor::prepareToPlay (double sampleRate, int)
{
    overdrive.prepare (sampleRate);
    chorus.prepare (sampleRate);
    delay.prepare (sampleRate);
    reverb.prepare (sampleRate);

    lastMasterGain = stomix::map::levelGain (pMasterLevel->load());
}

void StomixAudioProcessor::releaseResources()
{
    overdrive.reset();
    chorus.reset();
    delay.reset();
    reverb.reset();
}

bool StomixAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // STOMIX Alpha is a stereo-in / stereo-out audio effect.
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

    const auto order = getChainOrder();

    for (int slot = 0; slot < stomix::numPedals; ++slot)
    {
        switch (static_cast<stomix::PedalType> (order[(size_t) slot]))
        {
            case stomix::PedalType::Overdrive:
                if (isOn (pOvEnabled))
                    overdrive.process (buffer, { m::overdriveDrive (pOvDrive->load()),
                                                 pOvTone->load(),
                                                 m::levelDb (pOvLevel->load()) });
                break;

            case stomix::PedalType::Chorus:
                if (isOn (pChEnabled))
                    chorus.process (buffer, { m::chorusRateHz (pChRate->load()),
                                              m::chorusDepth (pChDepth->load()),
                                              pChMix->load() });
                break;

            case stomix::PedalType::Delay:
                if (isOn (pDlEnabled))
                    delay.process (buffer, { m::delayTimeMs (pDlTime->load()),
                                             m::delayFeedback (pDlFeedback->load()),
                                             pDlMix->load() });
                break;

            case stomix::PedalType::Reverb:
                if (isOn (pRvEnabled))
                    reverb.process (buffer, { pRvSize->load(), pRvDecay->load(),
                                              pRvDamping->load(), pRvMix->load() });
                break;
        }
    }

    // Master level, ramped across the block to avoid zipper noise.
    const float targetGain = m::levelGain (pMasterLevel->load());
    buffer.applyGainRamp (0, numSamples, lastMasterGain, targetGain);
    lastMasterGain = targetGain;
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

void StomixAudioProcessor::applyFactoryPreset (int index)
{
    const auto& presets = stomix::getFactoryPresets();

    if (index < 0 || index >= (int) presets.size())
        return;

    // Start from defaults so a preset only has to name what it changes.
    // Our percentage parameters have an identity range, so the normalised default is the percent value.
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
