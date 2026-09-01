#pragma once
#include <cstdint>

/// Every cell in the grid is in exactly one of these states.
enum class CellState : uint8_t {
    Empty,
    Wall,
    Start,
    End,
    Frontier,
    Visited,
    Path
};

/// A single cell in the grid.
struct Cell {
    CellState state = CellState::Empty;
    float     cost  = 1.0f;            // For weighted-terrain stretch goal

    constexpr Cell() = default;
    constexpr Cell(CellState s, float c = 1.0f) : state(s), cost(c) {}

    [[nodiscard]] constexpr bool operator==(const Cell&) const = default;
};
