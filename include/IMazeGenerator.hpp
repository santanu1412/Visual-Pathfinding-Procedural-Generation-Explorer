#pragma once
#include "Grid.hpp"
#include "Snapshot.hpp"
#include <string>
#include <vector>

/// Strategy interface for maze/terrain generation algorithms.
class IMazeGenerator {
public:
    virtual ~IMazeGenerator() = default;

    /// Run the algorithm on `grid`, returning a sequence of cell-state changes
    /// that can be played back for animation.
    [[nodiscard]] virtual std::vector<CellStateChange> generate(Grid& grid) = 0;

    /// Human-readable name shown in the UI dropdown.
    [[nodiscard]] virtual std::string name() const = 0;
};
