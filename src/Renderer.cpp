#include "Renderer.hpp"

Renderer::Renderer() {
    // Try loading a system font for the legend (non-critical)
    if (m_font.openFromFile("C:/Windows/Fonts/segoeui.ttf"))
        m_fontLoaded = true;
}

sf::Color Renderer::colorFor(CellState state) {
    switch (state) {
        case CellState::Empty:    return sf::Color(30, 30, 30);
        case CellState::Wall:     return sf::Color(100, 100, 110);
        case CellState::Start:    return sf::Color(50, 200, 80);
        case CellState::End:      return sf::Color(220, 60, 60);
        case CellState::Frontier: return sf::Color(60, 160, 220);
        case CellState::Visited:  return sf::Color(40, 90, 140);
        case CellState::Path:     return sf::Color(255, 200, 50);
    }
    return sf::Color::White;
}

void Renderer::draw(sf::RenderTarget& target, const Grid& grid,
                    float ox, float oy, float cellSize) const {
    const float margin = 1.0f;
    sf::RectangleShape rect(sf::Vector2f(cellSize - margin * 2, cellSize - margin * 2));

    for (int y = 0; y < grid.height(); ++y) {
        for (int x = 0; x < grid.width(); ++x) {
            const Cell& cell = grid.cellAt(x, y);
            rect.setPosition(sf::Vector2f(ox + x * cellSize + margin,
                                          oy + y * cellSize + margin));
            rect.setFillColor(colorFor(cell.state));
            target.draw(rect);
        }
    }
}

void Renderer::drawHover(sf::RenderTarget& target, int gx, int gy,
                         float ox, float oy, float cellSize) const {
    sf::RectangleShape rect(sf::Vector2f(cellSize - 2, cellSize - 2));
    rect.setPosition(sf::Vector2f(ox + gx * cellSize + 1, oy + gy * cellSize + 1));
    rect.setFillColor(sf::Color::Transparent);
    rect.setOutlineColor(sf::Color(255, 255, 255, 120));
    rect.setOutlineThickness(2.0f);
    target.draw(rect);
}

void Renderer::drawLegend(sf::RenderTarget& target, float x, float y) const {
    if (!m_fontLoaded) return;

    struct Entry { CellState state; const char* label; };
    constexpr Entry entries[] = {
        {CellState::Empty,    "Empty"},
        {CellState::Wall,     "Wall"},
        {CellState::Start,    "Start"},
        {CellState::End,      "End"},
        {CellState::Frontier, "Frontier"},
        {CellState::Visited,  "Visited"},
        {CellState::Path,     "Path"},
    };

    float cy = y;
    for (const auto& e : entries) {
        sf::RectangleShape swatch(sf::Vector2f(14, 14));
        swatch.setPosition(sf::Vector2f(x, cy));
        swatch.setFillColor(colorFor(e.state));
        target.draw(swatch);

        sf::Text label(m_font, e.label, 13);
        label.setPosition(sf::Vector2f(x + 20, cy - 2));
        label.setFillColor(sf::Color(200, 200, 200));
        target.draw(label);

        cy += 20;
    }
}
