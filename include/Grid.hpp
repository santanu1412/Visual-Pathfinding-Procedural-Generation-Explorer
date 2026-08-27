#pragma once
#include "Cell.hpp"
#include <vector>
#include <utility>
#include <cstddef>

/// Flat 1-D grid for cache-friendly access.  Index = row * width + col.
class Grid {
public:
    Grid(int width, int height);

    void resize(int newWidth, int newHeight);
    void clearAll();                       // Reset every cell to Empty
    void clearPath();                      // Reset Frontier/Visited/Path → Empty, keep Walls & Start/End

    // ── Accessors ────────────────────────────────────────────────────────
    int  width()  const { return m_width;  }
    int  height() const { return m_height; }

    Cell&       cellAt(int x, int y);
    const Cell& cellAt(int x, int y) const;
    Cell&       cellAt(size_t idx);
    const Cell& cellAt(size_t idx) const;

    size_t coordsToIdx(int x, int y) const { return static_cast<size_t>(y) * m_width + x; }
    std::pair<int,int> idxToCoords(size_t idx) const {
        return { static_cast<int>(idx % m_width), static_cast<int>(idx / m_width) };
    }
    bool inBounds(int x, int y) const { return x >= 0 && x < m_width && y >= 0 && y < m_height; }

    // ── Start / End management ───────────────────────────────────────────
    void   setStart(int x, int y);
    void   setEnd(int x, int y);
    size_t startIdx() const { return m_startIdx; }
    size_t endIdx()   const { return m_endIdx;   }
    bool   hasStart() const { return m_startIdx != INVALID; }
    bool   hasEnd()   const { return m_endIdx   != INVALID; }

    static constexpr size_t INVALID = static_cast<size_t>(-1);

    const std::vector<Cell>& cells() const { return m_cells; }

private:
    int m_width;
    int m_height;
    std::vector<Cell> m_cells;
    size_t m_startIdx = INVALID;
    size_t m_endIdx   = INVALID;
};
