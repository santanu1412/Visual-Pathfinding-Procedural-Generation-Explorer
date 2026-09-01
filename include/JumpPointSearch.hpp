#pragma once
#include "IPathfinder.hpp"
#include "Pathfinders.hpp"

/// Jump Point Search — an A* optimization for uniform-cost grids.
/// Prunes symmetric paths by "jumping" along straight lines, dramatically
/// reducing the number of nodes expanded on open grids.
class JumpPointSearchPathfinder : public IPathfinder {
public:
    Heuristic heuristic = Heuristic::Manhattan;
    [[nodiscard]] std::vector<CellStateChange> solve(const Grid& grid, bool allowDiagonal) override;
    [[nodiscard]] std::string name() const override { return "Jump Point Search"; }

private:
    /// Try to jump from (x,y) in direction (dx,dy). Returns the jump point index
    /// or Grid::INVALID if none found.
    [[nodiscard]] size_t jump(const Grid& grid, int x, int y, int dx, int dy,
                              size_t endIdx) const;
};
