#include "Grid.hpp"
#include <algorithm>

Grid::Grid(int width, int height)
    : m_width(width), m_height(height),
      m_cells(static_cast<size_t>(width) * height) {}

void Grid::resize(int newWidth, int newHeight) {
    std::vector<Cell> newCells(static_cast<size_t>(newWidth) * newHeight);
    int minW = std::min(m_width, newWidth);
    int minH = std::min(m_height, newHeight);

    size_t newStart = INVALID, newEnd = INVALID;
    for (int y = 0; y < minH; ++y) {
        for (int x = 0; x < minW; ++x) {
            size_t oldIdx = coordsToIdx(x, y);
            size_t nIdx   = static_cast<size_t>(y) * newWidth + x;
            newCells[nIdx] = m_cells[oldIdx];
            if (newCells[nIdx].state == CellState::Start) newStart = nIdx;
            if (newCells[nIdx].state == CellState::End)   newEnd   = nIdx;
        }
    }
    m_width    = newWidth;
    m_height   = newHeight;
    m_cells    = std::move(newCells);
    m_startIdx = newStart;
    m_endIdx   = newEnd;
}

void Grid::clearAll() {
    for (auto& c : m_cells) c = Cell{};
    m_startIdx = INVALID;
    m_endIdx   = INVALID;
}

void Grid::clearPath() {
    for (auto& c : m_cells) {
        if (c.state == CellState::Frontier ||
            c.state == CellState::Visited  ||
            c.state == CellState::Path) {
            c.state = CellState::Empty;
        }
    }
}

Cell& Grid::cellAt(int x, int y) {
    return m_cells[coordsToIdx(x, y)];
}
const Cell& Grid::cellAt(int x, int y) const {
    return m_cells[coordsToIdx(x, y)];
}
Cell& Grid::cellAt(size_t idx) {
    return m_cells[idx];
}
const Cell& Grid::cellAt(size_t idx) const {
    return m_cells[idx];
}

void Grid::setStart(int x, int y) {
    if (m_startIdx != INVALID) m_cells[m_startIdx].state = CellState::Empty;
    size_t idx = coordsToIdx(x, y);
    m_cells[idx].state = CellState::Start;
    m_startIdx = idx;
}

void Grid::setEnd(int x, int y) {
    if (m_endIdx != INVALID) m_cells[m_endIdx].state = CellState::Empty;
    size_t idx = coordsToIdx(x, y);
    m_cells[idx].state = CellState::End;
    m_endIdx = idx;
}
