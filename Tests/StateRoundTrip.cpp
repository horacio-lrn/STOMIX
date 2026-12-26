// Headless round-trip test for the plugin state path (the code FL Studio calls
// when it loads a project). Runs in CI on Windows; no audio device or GUI needed.

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>
#include <cstdio>

#include "PluginProcessor.h"

namespace
{
    int failures = 0;

    void check (bool ok, const char* what)
    {
        std::printf ("[%s] %s\n", ok ? "PASS" : "FAIL", what);
        if (! ok)
            ++failures;
    }

    void setParam (StomixAudioProcessor& p, const char* id, float value)
    {
        if (auto* param = p.apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
    }

    float getParam (StomixAudioProcessor& p, const char* id)
    {
        return p.apvts.getRawParameterValue (id)->load();
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;

    StomixAudioProcessor processor;
    processor.prepareToPlay (48000.0, 512);

    // 1. Default state serialises and reloads.
    {
        juce::MemoryBlock state;
        processor.getStateInformation (state);
        check (state.getSize() > 0, "default state serialises");
        processor.setStateInformation (state.getData(), (int) state.getSize());
        check (true, "default state reloads");
    }

    // 2. Invalid input must be ignored, not crash.
    {
        const char junk[] = "this is not xml";
        processor.setStateInformation (junk, (int) sizeof (junk));
        processor.setStateInformation (nullptr, 0);
        processor.setStateInformation (junk, 0);
        check (true, "invalid state data is ignored");
    }

    // 3. Values set by a factory preset survive a save/reload cycle.
    {
        processor.applyFactoryPreset (2);
        const float delayTimeBefore = getParam (processor, stomix::ParamIDs::delayTime);

        juce::MemoryBlock state;
        processor.getStateInformation (state);

        processor.applyFactoryPreset (0);
        processor.setStateInformation (state.getData(), (int) state.getSize());

        check (std::abs (getParam (processor, stomix::ParamIDs::delayTime) - delayTimeBefore) < 0.01f,
               "preset values survive state reload");
    }

    // 4. A reordered chain survives a state reload.
    {
        setParam (processor, stomix::orderParamId (0).toRawUTF8(), 2);
        setParam (processor, stomix::orderParamId (2).toRawUTF8(), 0);

        juce::MemoryBlock state;
        processor.getStateInformation (state);
        processor.setStateInformation (state.getData(), (int) state.getSize());

        const auto order = processor.getChainOrder();
        check (order[0] == 2 && order[2] == 0, "chain order survives state reload");
    }

    // 5. Every pedal enabled, audio runs and stays finite and bounded.
    {
        setParam (processor, stomix::ParamIDs::overdriveEnabled, 1.0f);
        setParam (processor, stomix::ParamIDs::chorusEnabled, 1.0f);
        setParam (processor, stomix::ParamIDs::delayEnabled, 1.0f);
        setParam (processor, stomix::ParamIDs::reverbEnabled, 1.0f);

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

        check (allFinite, "all pedals enabled: output is finite");
        check (peak < 4.0f, "all pedals enabled: output stays bounded");
    }

    // 6. Preset file save and load.
    {
        const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory)
                              .getChildFile ("stomix_roundtrip_test.stomix");
        check (processor.savePresetToFile (file), "preset file saves");
        check (processor.loadPresetFromFile (file), "preset file loads");
        file.deleteFile();
    }

    // 7. Editor can be created and destroyed (what a host does when the plugin is opened).
    {
        std::printf ("editor: creating\n"); std::fflush (stdout);
        auto* editor = processor.createEditor();
        check (editor != nullptr, "editor is created");
        delete editor;
        check (true, "editor is destroyed");
    }

    std::printf ("\n%s (%d failure(s))\n", failures == 0 ? "ALL PASSED" : "FAILED", failures);
    return failures == 0 ? 0 : 1;
}
