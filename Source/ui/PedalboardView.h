#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <limits>
#include <memory>

#include "../Effects.h"
#include "../Parameters.h"
#include "PedalTheme.h"
#include "PedalTileComponent.h"

namespace stomix::ui
{
    /**
        The PEDALBOARD tab: all twelve pedals in a fixed 3 x 4 grid, in signal-chain order
        (left to right, top to bottom). Dragging a pedal moves it in the chain: it lands in
        the cell nearest to where the pedal is released. Nothing scrolls.
    */
    class PedalboardView final : public juce::Component
    {
    public:
        using SelectFn  = std::function<void (int effect)>;
        using ReorderFn = std::function<void (int effect, int toSlot)>;

        PedalboardView (juce::AudioProcessorValueTreeState& state, SelectFn onSelect, ReorderFn onReorder)
            : reorderFn (std::move (onReorder))
        {
            const auto& table = stomix::effectTable();

            for (int e = 0; e < stomix::numPedals; ++e)
            {
                const auto& desc = table[(size_t) e];

                auto tile = std::make_unique<PedalTileComponent> (
                    state, themes::forEffect ((stomix::EffectType) e), desc.enabledId, desc.name);

                tile->onSelected = [onSelect, e] { if (onSelect) onSelect (e); };
                tile->onDragging = [this, e] (juce::Point<int> centre) { updateDropTarget (e, centre); };
                tile->onDropped  = [this, e] (juce::Point<int> centre) { handleDrop (e, centre); };

                addAndMakeVisible (*tile);
                tiles[(size_t) e] = std::move (tile);
            }

            for (int slot = 0; slot < stomix::numPedals; ++slot)
                chainSlot[(size_t) slot] = slot;
        }

        void setSelected (int effect)
        {
            for (int e = 0; e < stomix::numPedals; ++e)
                tiles[(size_t) e]->setSelected (e == effect);
        }

        /** Shows each pedal's chain position and places the tiles in chain order. */
        void setChainPositions (const stomix::ChainOrder& order)
        {
            for (int slot = 0; slot < stomix::numPedals; ++slot)
            {
                const int effect = order[(size_t) slot];
                chainSlot[(size_t) effect] = slot;
                tiles[(size_t) effect]->setChainPosition (slot + 1);
            }

            layoutTiles();
        }

        void refresh()
        {
            for (auto& tile : tiles)
                tile->refresh();
        }

        void resized() override
        {
            layoutTiles();
        }

        void paint (juce::Graphics& g) override
        {
            // While dragging, outline the cell the pedal will land in.
            if (dropSlot >= 0)
            {
                const auto cell = cellBounds[(size_t) dropSlot].toFloat().reduced (2.0f);
                g.setColour (juce::Colour (0xffe9b44c).withAlpha (0.14f));
                g.fillRoundedRectangle (cell, 14.0f);
                g.setColour (juce::Colour (0xffe9b44c));
                g.drawRoundedRectangle (cell, 14.0f, 2.0f);
            }
        }

    private:
        static constexpr int cols = 4;
        static constexpr int rows = 3;
        static constexpr int gap = 14;
        static constexpr int padding = 12;

        /** Puts every tile in the cell of its chain slot. */
        void layoutTiles()
        {
            const auto area = getLocalBounds().reduced (padding);
            const int cellW = (area.getWidth() - (cols - 1) * gap) / cols;
            const int cellH = (area.getHeight() - (rows - 1) * gap) / rows;

            for (int slot = 0; slot < stomix::numPedals; ++slot)
            {
                const int row = slot / cols;
                const int col = slot % cols;
                cellBounds[(size_t) slot] = juce::Rectangle<int> (area.getX() + col * (cellW + gap),
                                                                  area.getY() + row * (cellH + gap),
                                                                  cellW, cellH);
            }

            for (int e = 0; e < stomix::numPedals; ++e)
                tiles[(size_t) e]->setBounds (cellBounds[(size_t) chainSlot[(size_t) e]]);
        }

        /** The chain slot whose cell centre is nearest to the point. */
        int nearestSlot (juce::Point<int> point) const
        {
            int best = 0;
            int bestDistance = std::numeric_limits<int>::max();

            for (int slot = 0; slot < stomix::numPedals; ++slot)
            {
                const auto c = cellBounds[(size_t) slot].getCentre();
                const int dx = c.x - point.x;
                const int dy = c.y - point.y;
                const int d = dx * dx + dy * dy;

                if (d < bestDistance)
                {
                    bestDistance = d;
                    best = slot;
                }
            }

            return best;
        }

        void updateDropTarget (int effect, juce::Point<int> centre)
        {
            (void) effect;
            const int slot = nearestSlot (centre);

            if (slot != dropSlot)
            {
                dropSlot = slot;
                repaint();
            }
        }

        void handleDrop (int effect, juce::Point<int> centre)
        {
            const int slot = nearestSlot (centre);
            dropSlot = -1;
            repaint();

            if (slot != chainSlot[(size_t) effect] && reorderFn)
            {
                // The chain changes: the grid is re-laid out when the editor receives the update.
                reorderFn (effect, slot);
            }
            else
            {
                layoutTiles(); // no change: snap the tile back into its cell
            }
        }

        std::array<std::unique_ptr<PedalTileComponent>, stomix::numPedals> tiles;
        std::array<int, stomix::numPedals> chainSlot {};
        std::array<juce::Rectangle<int>, stomix::numPedals> cellBounds {};
        ReorderFn reorderFn;
        int dropSlot = -1;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PedalboardView)
    };
}
