// Headless tests for the plugin: parameter scale, unit conversions, state save/load,
// migration of older states, the twelve effects, audio processing and editor creation.
// Runs in CI on Windows; no audio device is needed.

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>
#include <cstdio>

#include "Effects.h"
#include "Mapping.h"
#include "Parameters.h"
#include "Presets.h"
#include "PluginProcessor.h"
#include "ui/MasterFader.h"

namespace
{
    namespace m = stomix::map;
    using namespace stomix::ParamIDs;

    int failures = 0;

    void check (bool ok, const char* what)
    {
        std::printf ("[%s] %s\n", ok ? "PASS" : "FAIL", what);
        if (! ok)
            ++failures;
    }

    bool nearly (float a, float b, float tolerance = 0.01f)
    {
        return std::abs (a - b) <= tolerance;
    }

    void setParam (StomixAudioProcessor& p, const juce::String& id, float value)
    {
        if (auto* param = p.apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
    }

    float getParam (StomixAudioProcessor& p, const char* id)
    {
        return p.apvts.getRawParameterValue (id)->load();
    }

    juce::MemoryBlock saveState (StomixAudioProcessor& p)
    {
        juce::MemoryBlock state;
        p.getStateInformation (state);
        return state;
    }

    /** Sets a pedal's footswitch and every one of its knobs (0..1 values). */
    void setEffect (StomixAudioProcessor& p, int effect, bool enabled, float knobValue)
    {
        const auto& desc = stomix::effectTable()[(size_t) effect];
        setParam (p, desc.enabledId, enabled ? 1.0f : 0.0f);
        for (const auto& knob : desc.params)
            setParam (p, knob.id, knobValue);
    }

    /** Returns every knob of a pedal to its default. */
    void resetEffect (StomixAudioProcessor& p, int effect)
    {
        const auto& desc = stomix::effectTable()[(size_t) effect];
        for (const auto& knob : desc.params)
            if (auto* param = p.apvts.getParameter (knob.id))
                param->setValueNotifyingHost (param->getDefaultValue());
    }

    void disableAll (StomixAudioProcessor& p)
    {
        for (const auto& desc : stomix::effectTable())
            setParam (p, desc.enabledId, 0.0f);
    }

    void restoreChainOrder (StomixAudioProcessor& p)
    {
        for (int slot = 0; slot < stomix::numPedals; ++slot)
            setParam (p, stomix::orderParamId (slot), (float) slot);
    }

    /** Feeds a sine through the processor and returns the last block it produced. */
    juce::AudioBuffer<float> renderSine (StomixAudioProcessor& p, double sampleRate,
                                         int blocks, int blockSize, float amplitude = 0.5f)
    {
        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;

        for (int b = 0; b < blocks; ++b)
        {
            for (int n = 0; n < blockSize; ++n)
            {
                const auto index = (double) (b * blockSize + n);
                const float s = amplitude * (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * index / sampleRate);
                buffer.setSample (0, n, s);
                buffer.setSample (1, n, s);
            }

            p.processBlock (buffer, midi);
        }

        return buffer;
    }

    /** Input the sine renderer produced for the last block, used to measure how much the chain changed it. */
    float rmsChangeFromDry (const juce::AudioBuffer<float>& out, double sampleRate,
                            int blocks, int blockSize, float amplitude = 0.5f)
    {
        double sum = 0.0;
        const int lastStart = (blocks - 1) * blockSize;

        for (int n = 0; n < blockSize; ++n)
        {
            const auto index = (double) (lastStart + n);
            const double dry = amplitude * std::sin (juce::MathConstants<double>::twoPi * 220.0 * index / sampleRate);
            const double diff = (double) out.getSample (0, n) - dry;
            sum += diff * diff;
        }

        return (float) std::sqrt (sum / blockSize);
    }

    bool finiteAndPeak (const juce::AudioBuffer<float>& b, float& peakOut)
    {
        bool finite = true;
        float peak = 0.0f;

        for (int ch = 0; ch < b.getNumChannels(); ++ch)
            for (int n = 0; n < b.getNumSamples(); ++n)
            {
                const float v = b.getSample (ch, n);
                if (! std::isfinite (v))
                    finite = false;
                peak = juce::jmax (peak, std::abs (finite ? v : 0.0f));
            }

        peakOut = peak;
        return finite;
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;

    StomixAudioProcessor processor;
    processor.prepareToPlay (48000.0, 512);

    // 1. Every float parameter is a 0..1 range shown as a percentage.
    {
        bool allRange = true;
        bool allPercent = true;

        for (auto* p : processor.getParameters())
        {
            if (auto* f = dynamic_cast<juce::AudioParameterFloat*> (p))
            {
                if (f->range.start != 0.0f || f->range.end != 1.0f)
                    allRange = false;

                // getText is private on AudioParameterFloat; call it through the public base.
                if (! static_cast<juce::AudioProcessorParameter*> (p)->getText (1.0f, 16).endsWith ("%"))
                    allPercent = false;
            }
        }

        check (allRange,   "every float parameter uses a 0-100% range");
        check (allPercent, "every float parameter displays a percentage");
    }

    // 2. Typed percentages are accepted ("75" and "75%").
    {
        auto* drive = processor.apvts.getParameter (overdriveDrive);
        check (nearly (drive->getValueForText ("75%"), 0.75f) && nearly (drive->getValueForText ("75"), 0.75f),
               "typed values '75' and '75%' both give 75%");
    }

    // 3. Unit conversions hit their range ends and invert correctly.
    {
        check (nearly (m::delayTimeMs (0.0f), 1.0f, 0.001f),       "delay time 0% = 1 ms");
        check (nearly (m::delayTimeMs (1.0f), 2000.0f, 0.5f),      "delay time 100% = 2000 ms");
        check (nearly (m::chorusRateHz (0.0f), 0.05f, 0.001f),     "chorus rate 0% = 0.05 Hz");
        check (nearly (m::chorusRateHz (1.0f), 5.0f, 0.01f),       "chorus rate 100% = 5 Hz");
        check (m::levelGain (0.0f) == 0.0f,                        "level 0% is silence");
        check (nearly (m::levelGain (1.0f), 2.0f, 0.001f),         "level 100% = +6 dB");
        check (nearly (m::delayFeedback (1.0f), 0.9f, 0.001f),     "feedback 100% = 90% (capped)");
        check (nearly (m::delayTimeMs (m::delayTimePercentFromMs (375.0f)), 375.0f, 0.5f),
               "delay time conversion round-trips");
        check (nearly (m::chorusRateHz (m::chorusRatePercentFromHz (0.8f)), 0.8f, 0.001f),
               "chorus rate conversion round-trips");
        check (nearly (m::levelDb (m::levelPercentFromDb (-3.0f)), -3.0f, 0.05f),
               "level conversion round-trips");
    }

    // 4. A state saved now carries the current version.
    {
        const auto state = saveState (processor);
        std::unique_ptr<juce::XmlElement> xml (juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize()));
        check (xml != nullptr && xml->getIntAttribute ("stomixStateVersion") == stomix::stateVersion,
               "saved state carries the current version");
    }

    // 5. Default state serialises and reloads.
    {
        const auto state = saveState (processor);
        check (state.getSize() > 0, "default state serialises");
        processor.setStateInformation (state.getData(), (int) state.getSize());
        check (true, "default state reloads");
    }

    // 6. Invalid input is ignored, not crashed on.
    {
        const char junk[] = "this is not xml";
        processor.setStateInformation (junk, (int) sizeof (junk));
        processor.setStateInformation (nullptr, 0);
        processor.setStateInformation (junk, 0);
        check (true, "invalid state data is ignored");
    }

    // 7. Factory preset values survive a save/reload cycle.
    {
        processor.applyFactoryPreset (2);
        const float delayTimeBefore = getParam (processor, delayTime);

        const auto state = saveState (processor);

        processor.applyFactoryPreset (0);
        processor.setStateInformation (state.getData(), (int) state.getSize());

        check (nearly (getParam (processor, delayTime), delayTimeBefore, 0.001f),
               "preset values survive state reload");
    }

    // 8. A reordered chain survives a state reload.
    {
        setParam (processor, stomix::orderParamId (0), 2);
        setParam (processor, stomix::orderParamId (2), 0);

        const auto state = saveState (processor);
        processor.setStateInformation (state.getData(), (int) state.getSize());

        const auto order = processor.getChainOrder();
        check (order[0] == 2 && order[2] == 0, "chain order survives state reload");
        restoreChainOrder (processor);
    }

    // 9. An Alpha 0.1 state (internal units, no version) loads with the same sound.
    {
        juce::XmlElement legacy ("STOMIX_STATE");
        auto addParam = [&legacy] (const char* id, double value)
        {
            auto* element = legacy.createNewChildElement ("PARAM");
            element->setAttribute ("id", id);
            element->setAttribute ("value", value);
        };

        addParam (delayTime,      375.0);   // ms
        addParam (delayFeedback,  0.35);    // 0..0.9
        addParam (overdriveLevel, -3.0);    // dB
        addParam (chorusRate,     0.8);     // Hz
        addParam (overdriveDrive, 0.55);    // 0..1 linear DSP drive
        addParam (masterLevel,    0.0);     // dB

        juce::MemoryBlock block;
        juce::AudioProcessor::copyXmlToBinary (legacy, block);
        processor.setStateInformation (block.getData(), (int) block.getSize());

        check (nearly (getParam (processor, delayTime), m::delayTimePercentFromMs (375.0f), 0.001f),
               "Alpha state: delay time converted to %");
        check (nearly (getParam (processor, delayFeedback), m::delayFeedbackPercentFromValue (0.35f), 0.001f),
               "Alpha state: feedback converted to %");
        check (nearly (m::levelDb (getParam (processor, overdriveLevel)), -3.0f, 0.05f),
               "Alpha state: overdrive level keeps -3 dB");
        check (nearly (m::chorusRateHz (getParam (processor, chorusRate)), 0.8f, 0.001f),
               "Alpha state: chorus rate keeps 0.8 Hz");
        check (nearly (m::overdriveDrive (getParam (processor, overdriveDrive)), 0.55f, 0.001f),
               "Alpha state: overdrive drive keeps its DSP value");
        check (nearly (m::levelDb (getParam (processor, masterLevel)), 0.0f, 0.05f),
               "Alpha state: master keeps 0 dB");
    }

    // 10. The four original pedals at 100%: audio stays finite and bounded.
    {
        for (auto* id : { overdriveEnabled, chorusEnabled, delayEnabled, reverbEnabled })
            setParam (processor, id, 1.0f);

        setParam (processor, overdriveDrive, 1.0f);
        setParam (processor, delayFeedback, 1.0f);
        setParam (processor, masterLevel, 1.0f);

        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;
        bool allFinite = true;
        float peak = 0.0f;

        for (int blockIndex = 0; blockIndex < 400; ++blockIndex)
        {
            for (int n = 0; n < buffer.getNumSamples(); ++n)
            {
                const float s = 0.5f * std::sin (juce::MathConstants<float>::twoPi * 220.0f
                                                 * (float) (blockIndex * 512 + n) / 48000.0f);
                buffer.setSample (0, n, s);
                buffer.setSample (1, n, s);
            }

            processor.processBlock (buffer, midi);

            float blockPeak = 0.0f;
            allFinite = finiteAndPeak (buffer, blockPeak) && allFinite;
            peak = juce::jmax (peak, blockPeak);
        }

        check (allFinite,      "original four at 100%: output is finite");
        check (peak < 4.0f,    "original four at 100%: output stays bounded");
        disableAll (processor);
    }

    // 11. Preset file save and load.
    {
        const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory)
                              .getChildFile ("stomix_roundtrip_test.stomix");
        check (processor.savePresetToFile (file), "preset file saves");
        check (processor.loadPresetFromFile (file), "preset file loads");
        file.deleteFile();
    }

    // 12. Editor can be created and destroyed (what a host does when the plugin is opened).
    {
        auto* editor = processor.createEditor();
        check (editor != nullptr, "editor is created");
        delete editor;
        check (true, "editor is destroyed");
    }

    // ---------------------------------------------------------------------------------
    // Twelve-effect tests

    // 13. The effect table is complete: twelve effects, unique IDs, and every ID is a real parameter.
    {
        const auto& table = stomix::effectTable();
        check ((int) table.size() == stomix::numPedals, "effect table lists all twelve effects");

        juce::StringArray seen;
        bool unique = true;
        bool allExist = true;

        for (const auto& id : stomix::allParameterIds())
        {
            if (seen.contains (id))
                unique = false;
            seen.add (id);
        }

        for (const auto& desc : table)
        {
            if (processor.apvts.getParameter (desc.enabledId) == nullptr)
                allExist = false;

            for (const auto& knob : desc.params)
                if (processor.apvts.getParameter (knob.id) == nullptr)
                    allExist = false;
        }

        check (unique,    "parameter IDs are unique");
        check (allExist,  "every effect-table ID exists as a parameter");
    }

    // 14. Each new effect, alone, stays finite and bounded at 0% and at 100% on every knob.
    {
        const double sr = 48000.0;
        processor.prepareToPlay (sr, 512);
        setParam (processor, masterLevel, 0.71f);   // default master (about 0 dB), not the 100% of test 10

        bool allOk = true;
        for (int effect = 4; effect < stomix::numPedals; ++effect)
        {
            for (float knobValue : { 0.0f, 1.0f })
            {
                disableAll (processor);
                setEffect (processor, effect, true, knobValue);

                const auto last = renderSine (processor, sr, 300, 512);
                float peak = 0.0f;
                const bool ok = finiteAndPeak (last, peak);

                if (! ok || peak >= 4.0f)
                {
                    std::printf ("       effect %d at %.0f%%: finite=%d peak=%.3f\n",
                                 effect, knobValue * 100.0f, (int) ok, peak);
                    allOk = false;
                }
            }
        }

        check (allOk, "each new effect alone: finite and bounded at 0% and 100%");
    }

    // 15. Each new effect with its default settings changes the sound (real DSP, not a pass-through).
    {
        const double sr = 48000.0;
        processor.prepareToPlay (sr, 512);

        for (int effect = 4; effect < stomix::numPedals; ++effect)
        {
            disableAll (processor);
            resetEffect (processor, effect);
            setParam (processor, stomix::effectTable()[(size_t) effect].enabledId, 1.0f);

            const int blocks = 300;
            const auto last = renderSine (processor, sr, blocks, 512);
            const float change = rmsChangeFromDry (last, sr, blocks, 512);

            std::printf ("       %-12s change from dry: %.4f\n",
                         stomix::effectTable()[(size_t) effect].name, change);
            check (change > 0.02f, (juce::String ("default sound changes: ")
                                    + stomix::effectTable()[(size_t) effect].name).toRawUTF8());
        }
    }

    // 16. All twelve enabled at 100%, at two sample rates and a 64-sample block: finite and bounded.
    {
        for (double sr : { 44100.0, 96000.0 })
        {
            processor.prepareToPlay (sr, 64);

            for (int effect = 0; effect < stomix::numPedals; ++effect)
                setEffect (processor, effect, true, 1.0f);

            setParam (processor, masterLevel, 1.0f);

            const int blocks = (int) (sr * 0.5 / 64.0);
            const auto last = renderSine (processor, sr, blocks, 64);
            float peak = 0.0f;
            const bool ok = finiteAndPeak (last, peak);

            std::printf ("       all twelve at %.0f Hz: finite=%d peak=%.3f\n", sr, (int) ok, peak);
            check (ok && peak < 4.5f, (juce::String ("all twelve enabled stable at ")
                                       + juce::String ((int) sr) + " Hz, block 64").toRawUTF8());

            disableAll (processor);
            setParam (processor, masterLevel, 0.71f);
        }

        processor.prepareToPlay (48000.0, 512);
    }

    // 17. With every pedal bypassed the output is the input times the master gain, exactly.
    {
        const double sr = 48000.0;
        processor.prepareToPlay (sr, 512);
        restoreChainOrder (processor);
        disableAll (processor);

        // Let the fades settle to bypass (30 ms), then measure a block.
        const auto last = renderSine (processor, sr, 20, 512);
        const float gain = m::levelGain (getParam (processor, masterLevel));

        bool exact = true;
        for (int n = 0; n < 512; ++n)
        {
            const auto index = (double) (19 * 512 + n);
            const float dry = 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * index / sr);
            if (std::abs (last.getSample (0, n) - dry * gain) > 1.0e-4f)
                exact = false;
        }

        check (exact, "all bypassed: output equals input times master gain");
    }

    // 18. Changing the chain order changes the processing (distortion before compressor vs after).
    {
        const double sr = 48000.0;
        processor.prepareToPlay (sr, 512);
        disableAll (processor);
        setEffect (processor, 4, true, 0.8f);   // distortion, strong drive
        setEffect (processor, 6, true, 0.6f);   // compressor

        // Distortion sits in slot 4 and compressor in slot 6 by default.
        restoreChainOrder (processor);
        const auto before = renderSine (processor, sr, 300, 512);

        // Swap the two slots: compressor now runs first.
        setParam (processor, stomix::orderParamId (4), 6);
        setParam (processor, stomix::orderParamId (6), 4);
        const auto after = renderSine (processor, sr, 300, 512);

        double diff = 0.0;
        for (int n = 0; n < 512; ++n)
        {
            const double d = (double) before.getSample (0, n) - after.getSample (0, n);
            diff += d * d;
        }
        const float rms = (float) std::sqrt (diff / 512.0);

        std::printf ("       order change difference: %.4f\n", rms);
        check (rms > 0.01f, "reordering distortion and compressor changes the sound");

        restoreChainOrder (processor);
        disableAll (processor);
    }

    // 19. New effect parameters survive a save and reload.
    {
        setParam (processor, "ds_drive", 0.23f);
        setParam (processor, "cp_threshold", 0.37f);
        setParam (processor, "ts_wow", 0.81f);
        setParam (processor, "ph_feedback", 0.30f);

        const auto state = saveState (processor);

        setParam (processor, "ds_drive", 0.90f);
        setParam (processor, "cp_threshold", 0.90f);
        setParam (processor, "ts_wow", 0.10f);
        setParam (processor, "ph_feedback", 0.90f);

        processor.setStateInformation (state.getData(), (int) state.getSize());

        check (nearly (getParam (processor, "ds_drive"), 0.23f, 0.001f)
               && nearly (getParam (processor, "cp_threshold"), 0.37f, 0.001f)
               && nearly (getParam (processor, "ts_wow"), 0.81f, 0.001f)
               && nearly (getParam (processor, "ph_feedback"), 0.30f, 0.001f),
               "new effect parameters survive state reload");
    }

    // 20. A state from before the new effects loads, and the new parameters take their defaults.
    {
        setParam (processor, "ds_drive", 0.10f);

        juce::XmlElement older ("STOMIX_STATE");
        auto* element = older.createNewChildElement ("PARAM");
        element->setAttribute ("id", "ov_drive");
        element->setAttribute ("value", 0.5);

        juce::MemoryBlock block;
        juce::AudioProcessor::copyXmlToBinary (older, block);
        processor.setStateInformation (block.getData(), (int) block.getSize());

        const float defaultDistortionDrive = 0.55f;   // DISTORTION DRIVE default in effectTable()
        check (nearly (getParam (processor, "ds_drive"), defaultDistortionDrive, 0.001f),
               "state without new parameters: missing values take their defaults");
    }

    // 21. Every factory preset loads and leaves finite parameter values.
    {
        bool ok = true;
        const auto& presets = stomix::getFactoryPresets();

        for (int i = 0; i < (int) presets.size(); ++i)
        {
            processor.applyFactoryPreset (i);
            for (auto* param : processor.getParameters())
                if (! std::isfinite (param->getValue()))
                    ok = false;
        }

        check (ok && ! presets.empty(), "every factory preset loads");
        processor.applyFactoryPreset (0);
    }

    // 22. The PEDALBOARD grid is a 3 x 4 layout that uses every effect exactly once,
    //     with the brief's order for the first row and the last tile.
    {
        bool isPermutation = true;
        juce::Array<int> seen;
        for (int cell = 0; cell < stomix::numPedals; ++cell)
        {
            const int e = stomix::boardOrder[cell];
            if (e < 0 || e >= stomix::numPedals || seen.contains (e))
                isPermutation = false;
            seen.add (e);
        }

        check (isPermutation, "grid layout uses each effect exactly once");
        check (stomix::boardOrder[0] == (int) stomix::EffectType::Overdrive
               && stomix::boardOrder[1] == (int) stomix::EffectType::Distortion
               && stomix::boardOrder[3] == (int) stomix::EffectType::Compressor
               && stomix::boardOrder[11] == (int) stomix::EffectType::TapeSaturation,
               "grid order matches the brief (first row and last tile)");
    }

    // 23. Moving an effect in the chain: it lands on the new slot and the others keep their order.
    {
        restoreChainOrder (processor);

        check (processor.moveEffectToSlot (4, 0), "moving distortion to the front reports a change");
        auto o = processor.getChainOrder();
        check (o[0] == 4 && o[1] == 0 && o[2] == 1 && o[3] == 2 && o[4] == 3 && o[5] == 5,
               "moved effect lands on its slot and the others shift by one");

        check (processor.moveEffectToSlot (4, 11), "moving it to the end reports a change");
        o = processor.getChainOrder();
        check (o[11] == 4 && o[0] == 0 && o[10] == 11 && processor.chainSlotOf (4) == 11,
               "moving back to the end restores the other effects' order");

        check (! processor.moveEffectToSlot (4, 11), "moving to the same slot does nothing");
        check (! processor.moveEffectToSlot (4, 12), "moving outside the chain does nothing");

        restoreChainOrder (processor);
    }

    // 24. The master fader: default is 0 dB, and the readout is in dB.
    {
        using stomix::ui::MasterFader;
        const double defaultMaster = processor.apvts.getParameter (masterLevel)->getDefaultValue();

        check (nearly (m::levelDb ((float) defaultMaster), 0.0f, 0.05f), "master default is 0 dB");
        check (MasterFader::readout (defaultMaster) == "+0.0 dB", "master readout starts at +0.0 dB");
        check (MasterFader::readout (1.0) == "+6.0 dB", "master readout at the top is +6.0 dB");
        check (MasterFader::readout (0.0) == "-INF dB", "master readout at the bottom is -INF dB");
        check (MasterFader::readout (MasterFader::valueFromDb (-6.0f)) == "-6.0 dB", "dB values round-trip through the fader");
    }

    // 25. Global Bypass: off by default; when on, the output is the input times the master gain;
    //     when released, the processing comes back.
    {
        const double sr = 48000.0;
        check (processor.apvts.getParameter (globalBypass)->getDefaultValue() < 0.5,
               "global bypass is off by default");

        restoreChainOrder (processor);
        disableAll (processor);
        setEffect (processor, 0, true, 0.9f);           // overdrive on, so there is something to bypass
        setParam (processor, globalBypass, 1.0f);
        processor.prepareToPlay (sr, 512);              // starts fully bypassed, no crossfade needed

        const auto bypassed = renderSine (processor, sr, 20, 512);
        const float gain = m::levelGain (getParam (processor, masterLevel));

        bool exact = true;
        for (int n = 0; n < 512; ++n)
        {
            const auto index = (double) (19 * 512 + n);
            const float dry = 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * index / sr);
            if (std::abs (bypassed.getSample (0, n) - dry * gain) > 1.0e-4f)
                exact = false;
        }
        check (exact, "global bypass: output equals input times master gain");

        setParam (processor, globalBypass, 0.0f);
        const auto active = renderSine (processor, sr, 20, 512);

        float maxDiff = 0.0f;
        for (int n = 0; n < 512; ++n)
        {
            const auto index = (double) (19 * 512 + n);
            const float dry = 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * index / sr);
            maxDiff = juce::jmax (maxDiff, std::abs (active.getSample (0, n) - dry * gain));
        }
        check (maxDiff > 0.01f, "global bypass released: processing returns");
    }

    // 26. Meters: the input peak follows the signal, and the output peak includes the master gain.
    {
        const double sr = 48000.0;
        restoreChainOrder (processor);
        disableAll (processor);
        setParam (processor, globalBypass, 0.0f);
        setParam (processor, masterLevel, 0.71f);      // about 0 dB
        processor.prepareToPlay (sr, 512);

        for (int slot = 0; slot < stomix::Meters::numSlots; ++slot)
            processor.meters.take (slot);               // clear anything left from earlier tests

        renderSine (processor, sr, 20, 512);            // sine with a peak of 0.5

        const float inPeak = processor.meters.take (0);
        const float outPeak = processor.meters.take (2);
        const float gain = m::levelGain (getParam (processor, masterLevel));

        check (nearly (inPeak, 0.5f, 0.01f), "meters: input peak follows the signal");
        check (nearly (outPeak, 0.5f * gain, 0.01f), "meters: output peak includes the master gain");
    }

    std::printf ("\n%s (%d failure(s))\n", failures == 0 ? "ALL PASSED" : "FAILED", failures);
    return failures == 0 ? 0 : 1;
}
