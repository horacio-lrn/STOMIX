#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <memory>

#include "../Effects.h"
#include "../Parameters.h"
#include "PedalTheme.h"
#include "PedalTileComponent.h"

namespace stomix::ui
{
    /**
        The PEDALBOARD tab: all twelve pedals in a fixed 3 x 4 grid. Nothing scrolls, so
        every pedal is always visible. Positions come from stomix::boardOrder.
    */
    class PedalboardView final : public juce::Component
    {
    public:
        using SelectFn = std::function<void (int effect)>;
        /** Called when a tile is dropped on another: the effect moves to that tile's chain position. */
        using ReorderFn = std::function<void (int effect, int toSlot)>;

        PedalboardView (juce::AudioProcessorValueTreeState& state, SelectFn onSelect, ReorderFn onReorder)
        {
            reorderFn = std::move (onReorder);

            const auto& table = stomix::effectTable();

            for (int e = 0; e < stomix::numPedals; ++e)
            {
                const auto& desc = table[(size_t) e];

                auto tile = std::make_unique<PedalTileComponent> (
                    state, themes::forEffect ((stomix::EffectType) e), desc.enabledId, desc.name);

                tile->onSelected = [onSelect, e] { if (onSelect) onSelect (e); };
                tile->onDropped = [this, e] (juce::Point<int> pointer) { handleDrop (e, pointer); };
                addAndMakeVisible (*tile);
                tiles[(size_t) e] = std::move (tile);
            }
        }

        void setSelected (int effect)
        {
            for (int e = 0; e < stomix::numPedals; ++e)
                tiles[(size_t) e]->setSelected (e == effect);
        }

        /** Shows each pedal's position in the signal chain. */
        void setChainPositions (const stomix::ChainOrder& order)
        {
            for (int slot = 0; slot < stomix::numPedals; ++slot)
                tiles[(size_t) order[(size_t) slot]]->setChainPosition (slot + 1);

            for (int slot = 0; slot < stomix::numPedals; ++slot)
                chainSlot[(size_t) order[(size_t) slot]] = slot;
        }

        void refresh()
        {
            for (auto& tile : tiles)
                tile->refresh();
        }

        void resized() override
        {
            constexpr int cols = 4;
            constexpr int rows = 3;
            constexpr int gap = 14;

            const auto area = getLocalBounds().reduced (12);
            const int cellW = (area.getWidth() - (cols - 1) * gap) / cols;
            const int cellH = (area.getHeight() - (rows - 1) * gap) / rows;

            for (int cell = 0; cell < stomix::numPedals; ++cell)
            {
                const int row = cell / cols;
                const int col = cell % cols;
                tiles[(size_t) stomix::boardOrder[cell]]->setBounds (
                    area.getX() + col * (cellW + gap), area.getY() + row * (cellH + gap), cellW, cellH);
            }
        }

    private:
        std::array<std::unique_ptr<PedalTileComponent>, stomix::numPedals> tiles;
        std::array<int, stomix::numPedals> chainSlot {};
        ReorderFn reorderFn;

        /** A tile was dropped at pointer: find the tile underneath and take its chain position. */
        void handleDrop (int effect, juce::Point<int> pointer)
        {
            for (int other = 0; other < stomix::numPedals; ++other)
            {
                if (other == effect)
                    continue;

                if (tiles[(size_t) other]->getBounds().contains (pointer))
                {
                    if (reorderFn)
                        reorderFn (effect, chainSlot[(size_t) other]);
                    break;
                }
            }

            resized(); // snap the dragged tile back into the grid
        }

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PedalboardView)
    };
}
