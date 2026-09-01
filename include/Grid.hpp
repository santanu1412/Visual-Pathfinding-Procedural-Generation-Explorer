#pragma once
#include "Cell.hpp"
#include <cassert>
#include <cstddef>
#include <span>
#include <utility>
#include <vector>

/// Flat 1-D grid for cache-friendly access.  Index = row * width + col.
class Grid {
public:
    Grid(int width, int height);

    void resize(int newWidth, int newHeight);
    void clearAll();                       // Reset every cell to Empty
    void clearPath();                      // Reset Frontier/Visited/Path → Empty, keep Walls & Start/End

    // ── Accessors ────────────────────────────────────────────────────────
    [[nodiscard]] int  width()  const { return m_width;  }
    [[nodiscard]] int  height() const { return m_height; }

    [[nodiscard]] Cell&       cellAt(int x, int y);
    [[nodiscard]] const Cell& cellAt(int x, int y) const;
    [[nodiscard]] Cell&       cellAt(size_t idx);
    [[nodiscard]] const Cell& cellAt(size_t idx) const;

    [[nodiscard]] size_t coordsToIdx(int x, int y) const {
        assert(inBounds(x, y) && "coordsToIdx: coordinates out of bounds");
        return static_cast<size_t>(y) * static_cast<size_t>(m_width) + static_cast<size_t>(x);
    }
    [[nodiscard]] std::pair<int,int> idxToCoords(size_t idx) const {
        assert(idx < m_cells.size() && "idxToCoords: index out of bounds");
        return { static_cast<int>(idx % static_cast<size_t>(m_width)),
                 static_cast<int>(idx / static_cast<size_t>(m_width)) };
    }
    [[nodiscard]] bool inBounds(int x, int y) const {
        return x >= 0 && x < m_width && y >= 0 && y < m_height;
    }

    // ── Start / End management ───────────────────────────────────────────
    void   setStart(int x, int y);
    void   setEnd(int x, int y);
    [[nodiscard]] size_t startIdx() const { return m_startIdx; }
    [[nodiscard]] size_t endIdx()   const { return m_endIdx;   }
    [[nodiscard]] bool   hasStart() const { return m_startIdx != INVALID; }
    [[nodiscard]] bool   hasEnd()   const { return m_endIdx   != INVALID; }

    static constexpr size_t INVALID = static_cast<size_t>(-1);

    [[nodiscard]] const std::vector<Cell>& cells() const { return m_cells; }
    [[nodiscard]] std::span<const Cell>    cellSpan() const { return m_cells; }

private:
    int m_width;
    int m_height;
    std::vector<Cell> m_cells;
    size_t m_startIdx = INVALID;
    size_t m_endIdx   = INVALID;
};
