#include "JumpPointSearch.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <queue>
#include <unordered_map>
#include <vector>

// ═══════════════════════════════════════════════════════════════════════════
// Jump Point Search
//
// JPS works by identifying "jump points" — nodes where the optimal path may
// change direction. Between jump points, the path is a straight line, so
// intermediate nodes don't need to be added to the open set.
//
// When diagonal movement is disabled, JPS still applies: it jumps along
// cardinal directions and prunes symmetric expansions.
// ═══════════════════════════════════════════════════════════════════════════

/// Check if a cell is walkable (not a wall and in bounds)
static bool isWalkable(const Grid& grid, int x, int y) {
    return grid.inBounds(x, y) &&
           grid.cellAt(grid.coordsToIdx(x, y)).state != CellState::Wall;
}

size_t JumpPointSearchPathfinder::jump(const Grid& grid, int x, int y,
                                        int dx, int dy, size_t endIdx) const {
    int nx = x + dx;
    int ny = y + dy;

    // Out of bounds or wall → no jump point
    if (!isWalkable(grid, nx, ny))
        return Grid::INVALID;

    size_t nIdx = grid.coordsToIdx(nx, ny);

    // Reached the goal → it's always a jump point
    if (nIdx == endIdx)
        return nIdx;

    // Diagonal movement
    if (dx != 0 && dy != 0) {
        // Check for forced neighbors (diagonal case)
        if ((!isWalkable(grid, nx - dx, ny) && isWalkable(grid, nx - dx, ny + dy)) ||
            (!isWalkable(grid, nx, ny - dy) && isWalkable(grid, nx + dx, ny - dy))) {
            return nIdx;
        }
        // When moving diagonally, must check cardinal sub-jumps
        if (jump(grid, nx, ny, dx, 0, endIdx) != Grid::INVALID ||
            jump(grid, nx, ny, 0, dy, endIdx) != Grid::INVALID) {
            return nIdx;
        }
    } else {
        // Horizontal movement
        if (dx != 0) {
            if ((!isWalkable(grid, nx, ny + 1) && isWalkable(grid, nx + dx, ny + 1)) ||
                (!isWalkable(grid, nx, ny - 1) && isWalkable(grid, nx + dx, ny - 1))) {
                return nIdx;
            }
        }
        // Vertical movement
        else {
            if ((!isWalkable(grid, nx + 1, ny) && isWalkable(grid, nx + 1, ny + dy)) ||
                (!isWalkable(grid, nx - 1, ny) && isWalkable(grid, nx - 1, ny + dy))) {
                return nIdx;
            }
        }
    }

    // Recurse in the same direction
    return jump(grid, nx, ny, dx, dy, endIdx);
}

std::vector<CellStateChange> JumpPointSearchPathfinder::solve(
        const Grid& grid, bool allowDiagonal) {
    std::vector<CellStateChange> snaps;
    if (!grid.hasStart() || !grid.hasEnd()) return snaps;

    // JPS requires diagonal movement to be most effective.
    // If diagonal is disabled, fall back to standard A* behavior but still
    // use the jump pruning for cardinal directions.

    size_t startIdx = grid.startIdx();
    size_t endIdx   = grid.endIdx();
    size_t N        = static_cast<size_t>(grid.width()) * static_cast<size_t>(grid.height());

    auto [ex, ey] = grid.idxToCoords(endIdx);

    std::vector<float> gScore(N, std::numeric_limits<float>::infinity());
    std::vector<bool> closed(N, false);
    std::unordered_map<size_t, size_t> parent;

    using PQEntry = std::pair<float, size_t>;
    std::priority_queue<PQEntry, std::vector<PQEntry>, std::greater<>> openSet;

    gScore[startIdx] = 0.0f;
    auto [sx, sy] = grid.idxToCoords(startIdx);
    openSet.push({heuristicCost(sx, sy, ex, ey, heuristic), startIdx});

    // Direction sets
    constexpr int cardinalDirs[][2] = {{0,-1},{0,1},{-1,0},{1,0}};
    constexpr int allDirs[][2] = {{0,-1},{0,1},{-1,0},{1,0},{-1,-1},{-1,1},{1,-1},{1,1}};
    constexpr float SQRT2 = std::numbers::sqrt2_v<float>;

    while (!openSet.empty()) {
        auto [f, cur] = openSet.top();
        openSet.pop();

        if (closed[cur]) continue;
        closed[cur] = true;

        if (cur != startIdx && cur != endIdx)
            snaps.push_back({cur, CellState::Visited});

        if (cur == endIdx) {
            // Reconstruct path
            std::vector<CellStateChange> pathSnaps;
            size_t c = endIdx;
            while (c != startIdx) {
                if (c != endIdx)
                    pathSnaps.push_back({c, CellState::Path});
                auto it = parent.find(c);
                if (it == parent.end()) break;
                c = it->second;
            }
            std::reverse(pathSnaps.begin(), pathSnaps.end());
            snaps.insert(snaps.end(), pathSnaps.begin(), pathSnaps.end());
            return snaps;
        }

        auto [cx, cy] = grid.idxToCoords(cur);

        // Determine which directions to explore
        const auto& dirs = allowDiagonal ? allDirs : cardinalDirs;
        int numDirs = allowDiagonal ? 8 : 4;

        for (int i = 0; i < numDirs; ++i) {
            int dx = dirs[i][0], dy = dirs[i][1];
            size_t jp = jump(grid, cx, cy, dx, dy, endIdx);

            if (jp == Grid::INVALID) continue;
            if (closed[jp]) continue;

            auto [jx, jy] = grid.idxToCoords(jp);

            // Distance from cur to jump point
            int adx = std::abs(jx - cx), ady = std::abs(jy - cy);
            float dist;
            if (adx == 0 || ady == 0)
                dist = static_cast<float>(std::max(adx, ady));
            else
                dist = static_cast<float>(std::min(adx, ady)) * SQRT2 +
                       static_cast<float>(std::abs(adx - ady));

            float ng = gScore[cur] + dist;
            if (ng < gScore[jp]) {
                gScore[jp] = ng;
                parent[jp] = cur;
                float h = heuristicCost(jx, jy, ex, ey, heuristic);
                if (jp != startIdx && jp != endIdx)
                    snaps.push_back({jp, CellState::Frontier});
                openSet.push({ng + h, jp});
            }
        }
    }
    return snaps;
}
