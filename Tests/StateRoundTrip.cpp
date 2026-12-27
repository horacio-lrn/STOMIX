// Headless tests for the plugin: parameter scale, unit conversions, state save/load,
// migration of Alpha 0.1 states, audio processing and editor creation.
// Runs in CI on Windows; no audio device is needed.

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>
#include <cstdio>

#include "Mapping.h"
#include "Parameters.h"
#include "PluginProcessor.h"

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

    // 10. Every pedal enabled: audio stays finite and bounded, including at 100% settings.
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

            for (int ch = 0; ch < 2; ++ch)
                for (int n = 0; n < buffer.getNumSamples(); ++n)
                {
                    const float v = buffer.getSample (ch, n);
                    if (! std::isfinite (v))
                        allFinite = false;
                    peak = juce::jmax (peak, std::abs (v));
                }
        }

        check (allFinite,      "all pedals at 100%: output is finite");
        check (peak < 4.0f,    "all pedals at 100%: output stays bounded");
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

    std::printf ("\n%s (%d failure(s))\n", failures == 0 ? "ALL PASSED" : "FAILED", failures);
    return failures == 0 ? 0 : 1;
}
