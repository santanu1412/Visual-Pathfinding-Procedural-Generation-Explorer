#pragma once
#include "Grid.hpp"
#include "Snapshot.hpp"
#include <vector>
#include <string>

/// Strategy interface for pathfinding algorithms.
class IPathfinder {
public:
    virtual ~IPathfinder() = default;

    /// Solve the grid from startIdx to endIdx, recording every state change.
    /// The grid should not be modified — snapshots are the animation record.
    virtual std::vector<CellStateChange> solve(const Grid& grid,
                                               bool allowDiagonal) = 0;

    /// Human-readable name shown in the UI dropdown.
    virtual std::string name() const = 0;
};
