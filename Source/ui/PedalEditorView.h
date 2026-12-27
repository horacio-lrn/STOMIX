#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <memory>
#include <vector>

#include "../Effects.h"
#include "PedalDetail.h"
#include "PedalPanel.h"
#include "PedalTheme.h"

namespace stomix::ui
{
    /**
        The EDITOR tab: one large pedal at a time, with its full control layout.
        Every effect has its own PedalPanel, built from the same table, and only the
        selected one is shown. PREV and NEXT step through the pedals in board order.

        Navigation changes what is shown, not the signal: the chain order is untouched.
    */
    class PedalEditorView final : public juce::Component
    {
    public:
        /** Called with the effect and -1 (left) or +1 (right) when a pedal is moved in the chain. */
        using MoveFn = std::function<void (int effect, int direction)>;

        PedalEditorView (juce::AudioProcessorValueTreeState& state, MoveFn onMove)
        {
            const auto& table = stomix::effectTable();

            for (int e = 0; e < stomix::numPedals; ++e)
            {
                const auto& effect = table[(size_t) e];

                std::vector<PedalPanel::KnobSpec> knobs;
                for (const auto& knob : effect.params)
                    knobs.push_back ({ knob.id, knob.label, juce::Point<float> (knob.x, knob.y) });

                auto panel = std::make_unique<PedalPanel> (
                    state,
                    themes::forEffect ((stomix::EffectType) e),
                    effect.enabledId,
                    knobs,
                    [e] (int knob, double value) { return pedalDetailText (e, knob, value); });

                panel->onMove = [onMove, e] (int direction) { if (onMove) onMove (e, direction); };

                addChildComponent (*panel);
                panels[(size_t) e] = std::move (panel);
            }

            prevButton.setButtonText ("< PREV");
            nextButton.setButtonText ("NEXT >");
            prevButton.onClick = [this] { step (-1); };
            nextButton.onClick = [this] { step (1); };
            addAndMakeVisible (prevButton);
            addAndMakeVisible (nextButton);

            counterLabel.setJustificationType (juce::Justification::centred);
            counterLabel.setColour (juce::Label::textColourId, colours::silkscreen);
            addAndMakeVisible (counterLabel);

            showEffect (0);
        }

        /** Makes one effect the editing target. UI only: no parameter, bypass or order changes. */
        void showEffect (int effect)
        {
            current = effect;

            for (int e = 0; e < stomix::numPedals; ++e)
            {
                panels[(size_t) e]->setVisible (e == effect);
                panels[(size_t) e]->setSelected (e == effect);
            }

            counterLabel.setText (juce::String (positionOf (effect) + 1) + " / " + juce::String (stomix::numPedals)
                                      + "   " + stomix::effectTable()[(size_t) effect].name,
                                  juce::dontSendNotification);
            resized();
        }

        int currentEffect() const noexcept { return current; }

        void refresh()
        {
            panels[(size_t) current]->refresh();
        }

        void resized() override
        {
            const auto area = getLocalBounds().reduced (8);

            counterLabel.setBounds (area.removeFromTop (juce::jmax (24, area.getHeight() / 16)));

            const int navWidth = juce::jlimit (120, 200, area.getWidth() / 6);
            const auto navRow = area.reduced (0, area.getHeight() / 2 - juce::jmin (60, area.getHeight() / 8));

            prevButton.setBounds (navRow.removeFromLeft (navWidth).reduced (4, 0));
            nextButton.setBounds (navRow.removeFromRight (navWidth).reduced (4, 0));

            // The pedal keeps its proportions: about 1 : 1.8 (width : height), limited by the space.
            const int maxW = juce::jmax (200, area.getWidth() - 2 * navWidth - 24);
            const int h = area.getHeight();
            const int w = juce::jmin (maxW, juce::roundToInt (h * 0.56f));

            panels[(size_t) current]->setBounds (juce::Rectangle<int> (w, h).withCentre (area.getCentre()));
        }

    private:
        static int positionOf (int effect)
        {
            for (int i = 0; i < stomix::numPedals; ++i)
                if (stomix::boardOrder[i] == effect)
                    return i;
            return 0;
        }

        void step (int direction)
        {
            const int position = (positionOf (current) + direction + stomix::numPedals) % stomix::numPedals;
            showEffect (stomix::boardOrder[position]);
        }

        std::array<std::unique_ptr<PedalPanel>, stomix::numPedals> panels;
        juce::TextButton prevButton;
        juce::TextButton nextButton;
        juce::Label counterLabel;
        int current = 0;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PedalEditorView)
    };
}
