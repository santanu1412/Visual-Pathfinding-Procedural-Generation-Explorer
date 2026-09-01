#pragma once
#include "Cell.hpp"
#include <cstddef>

/// Lightweight record of a single cell-state change for snapshot playback.
struct CellStateChange {
    size_t    idx;
    CellState newState;

    [[nodiscard]] constexpr bool operator==(const CellStateChange&) const = default;
};
