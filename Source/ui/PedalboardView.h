#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <vector>

#include "PedalPanel.h"

namespace stomix::ui
{
    /**
        The pedalboard rail. Pedals sit left to right in chain order inside a
        horizontal Viewport. Four pedals are shown at once when the window allows;
        below that width the pedals keep a minimum size and the board scrolls.

        The view does not own the pedals. The editor owns them, and must destroy
        them before this view (see the editor destructor).
    */
    class PedalboardView final : public juce::Component
    {
    public:
        PedalboardView()
        {
            // The strip is declared before the viewport, so the viewport is destroyed first.
            viewport.setViewedComponent (&strip, false);
            viewport.setScrollBarsShown (false, true, false, true); // horizontal bar only when needed
            addAndMakeVisible (viewport);
        }

        /** Adds a pedal to the strip. The pedal must outlive this view. */
        void addPedal (PedalPanel& panel)
        {
            strip.addAndMakeVisible (panel);
        }

        /** Sets the chain order (left to right) and lays the pedals out. */
        void layoutPedals (const std::vector<PedalPanel*>& ordered)
        {
            order = ordered;
            relayout();
        }

        /** Scrolls horizontally so that the pedal is fully visible. */
        void revealPedal (const PedalPanel& panel)
        {
            const auto r = panel.getBounds();          // in strip coordinates
            const int visibleWidth = viewport.getMaximumVisibleWidth();
            const int currentX = viewport.getViewPositionX();

            int newX = currentX;
            if (r.getX() < currentX)
                newX = r.getX() - padding;
            else if (r.getRight() > currentX + visibleWidth)
                newX = r.getRight() + padding - visibleWidth;

            viewport.setViewPosition (juce::jmax (0, newX), viewport.getViewPositionY());
        }

        void resized() override
        {
            viewport.setBounds (getLocalBounds());
            relayout();
        }

    private:
        static constexpr int minPedalWidth = 200;
        static constexpr int padding = 12;
        static constexpr int gap = 16;
        static constexpr int scrollBarReserve = 16;
        static constexpr int visibleTarget = 4;

        void relayout()
        {
            const int vw = viewport.getWidth();
            const int vh = viewport.getHeight();
            const int n = (int) order.size();

            if (vw <= 0 || vh <= 0 || n == 0)
                return;

            const int fitWidth = juce::jmax (minPedalWidth,
                                             (vw - 2 * padding - (visibleTarget - 1) * gap) / visibleTarget);
            const int stripWidth = 2 * padding + n * fitWidth + (n - 1) * gap;
            const int panelHeight = vh - scrollBarReserve - 2 * padding;

            strip.setSize (juce::jmax (vw, stripWidth), vh);

            for (int i = 0; i < n; ++i)
                order[(size_t) i]->setBounds (padding + i * (fitWidth + gap), padding, fitWidth, panelHeight);
        }

        juce::Component strip;
        juce::Viewport viewport;
        std::vector<PedalPanel*> order;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PedalboardView)
    };
}
