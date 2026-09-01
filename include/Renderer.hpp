#pragma once
#include "Grid.hpp"
#include <SFML/Graphics.hpp>

/// Dumb renderer: reads cell state, draws colored rectangles.  No logic.
class Renderer {
public:
    Renderer();

    /// Draw the full grid into `target` starting at pixel offset (ox, oy).
    void draw(sf::RenderTarget& target, const Grid& grid,
              float ox, float oy, float cellSize) const;

    /// Draw the legend (colored key) at the given position.
    void drawLegend(sf::RenderTarget& target, float x, float y) const;

    /// Returns the color for a given cell state.
    [[nodiscard]] static sf::Color colorFor(CellState state);

    /// Hover highlight
    void drawHover(sf::RenderTarget& target, int gx, int gy,
                   float ox, float oy, float cellSize) const;

private:
    sf::Font m_font;
    bool     m_fontLoaded = false;
};
