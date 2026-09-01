#include "Pathfinders.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <queue>
#include <unordered_map>
#include <vector>

// ── Shared neighbor-enumeration ─────────────────────────────────────────────
struct Neighbor { size_t idx; float cost; };

static std::vector<Neighbor> getNeighbors(const Grid& grid, size_t idx, bool diagonal) {
    auto [x, y] = grid.idxToCoords(idx);
    std::vector<Neighbor> result;

    // Cardinal directions
    constexpr int card[][2] = {{0,-1},{0,1},{-1,0},{1,0}};
    for (auto [dx, dy] : card) {
        int nx = x + dx, ny = y + dy;
        if (!grid.inBounds(nx, ny)) continue;
        size_t nIdx = grid.coordsToIdx(nx, ny);
        if (grid.cellAt(nIdx).state == CellState::Wall) continue;
        result.push_back({nIdx, grid.cellAt(nIdx).cost});
    }

    if (diagonal) {
        constexpr int diag[][2] = {{-1,-1},{-1,1},{1,-1},{1,1}};
        constexpr float SQRT2 = std::numbers::sqrt2_v<float>;
        for (auto [dx, dy] : diag) {
            int nx = x + dx, ny = y + dy;
            if (!grid.inBounds(nx, ny)) continue;
            size_t nIdx = grid.coordsToIdx(nx, ny);
            if (grid.cellAt(nIdx).state == CellState::Wall) continue;
            // Block diagonal if both adjacent cardinals are walls (corner-cutting)
            if (grid.cellAt(grid.coordsToIdx(x + dx, y)).state == CellState::Wall &&
                grid.cellAt(grid.coordsToIdx(x, y + dy)).state == CellState::Wall)
                continue;
            result.push_back({nIdx, grid.cellAt(nIdx).cost * SQRT2});
        }
    }
    return result;
}

// ── Reconstruct path from parent map ────────────────────────────────────────
static std::vector<CellStateChange> reconstructPath(
        const std::unordered_map<size_t, size_t>& parent,
        size_t endIdx, size_t startIdx) {
    std::vector<CellStateChange> pathSnaps;
    size_t cur = endIdx;
    while (cur != startIdx) {
        if (cur != endIdx)
            pathSnaps.push_back({cur, CellState::Path});
        auto it = parent.find(cur);
        if (it == parent.end()) break;
        cur = it->second;
    }
    std::reverse(pathSnaps.begin(), pathSnaps.end());
    return pathSnaps;
}

// ═══════════════════════════════════════════════════════════════════════════
// BFS
// ═══════════════════════════════════════════════════════════════════════════
std::vector<CellStateChange> BFSPathfinder::solve(const Grid& grid, bool allowDiagonal) {
    std::vector<CellStateChange> snaps;
    if (!grid.hasStart() || !grid.hasEnd()) return snaps;

    size_t startIdx = grid.startIdx();
    size_t endIdx   = grid.endIdx();
    size_t N        = static_cast<size_t>(grid.width()) * static_cast<size_t>(grid.height());

    std::vector<bool> visited(N, false);
    std::unordered_map<size_t, size_t> parent;
    std::queue<size_t> q;

    q.push(startIdx);
    visited[startIdx] = true;

    while (!q.empty()) {
        size_t cur = q.front(); q.pop();

        if (cur != startIdx && cur != endIdx)
            snaps.push_back({cur, CellState::Visited});

        if (cur == endIdx) {
            auto pathSnaps = reconstructPath(parent, endIdx, startIdx);
            snaps.insert(snaps.end(), pathSnaps.begin(), pathSnaps.end());
            return snaps;
        }

        for (auto [nIdx, cost] : getNeighbors(grid, cur, allowDiagonal)) {
            if (!visited[nIdx]) {
                visited[nIdx] = true;
                parent[nIdx]  = cur;
                if (nIdx != endIdx)
                    snaps.push_back({nIdx, CellState::Frontier});
                q.push(nIdx);
            }
        }
    }
    return snaps; // No path found
}

// ═══════════════════════════════════════════════════════════════════════════
// Dijkstra
// ═══════════════════════════════════════════════════════════════════════════
std::vector<CellStateChange> DijkstraPathfinder::solve(const Grid& grid, bool allowDiagonal) {
    std::vector<CellStateChange> snaps;
    if (!grid.hasStart() || !grid.hasEnd()) return snaps;

    size_t startIdx = grid.startIdx();
    size_t endIdx   = grid.endIdx();
    size_t N        = static_cast<size_t>(grid.width()) * static_cast<size_t>(grid.height());

    std::vector<float> dist(N, std::numeric_limits<float>::infinity());
    std::vector<bool> visited(N, false);
    std::unordered_map<size_t, size_t> parent;

    using PQEntry = std::pair<float, size_t>; // (cost, index)
    std::priority_queue<PQEntry, std::vector<PQEntry>, std::greater<>> pq;

    dist[startIdx] = 0.0f;
    pq.push({0.0f, startIdx});

    while (!pq.empty()) {
        auto [d, cur] = pq.top(); pq.pop();

        if (visited[cur]) continue;
        visited[cur] = true;

        if (cur != startIdx && cur != endIdx)
            snaps.push_back({cur, CellState::Visited});

        if (cur == endIdx) {
            auto pathSnaps = reconstructPath(parent, endIdx, startIdx);
            snaps.insert(snaps.end(), pathSnaps.begin(), pathSnaps.end());
            return snaps;
        }

        for (auto [nIdx, cost] : getNeighbors(grid, cur, allowDiagonal)) {
            float nd = d + cost;
            if (nd < dist[nIdx]) {
                dist[nIdx]   = nd;
                parent[nIdx] = cur;
                if (!visited[nIdx] && nIdx != startIdx)
                    snaps.push_back({nIdx, CellState::Frontier});
                pq.push({nd, nIdx});
            }
        }
    }
    return snaps;
}

// ═══════════════════════════════════════════════════════════════════════════
// A*
// ═══════════════════════════════════════════════════════════════════════════
std::vector<CellStateChange> AStarPathfinder::solve(const Grid& grid, bool allowDiagonal) {
    std::vector<CellStateChange> snaps;
    if (!grid.hasStart() || !grid.hasEnd()) return snaps;

    size_t startIdx = grid.startIdx();
    size_t endIdx   = grid.endIdx();
    size_t N        = static_cast<size_t>(grid.width()) * static_cast<size_t>(grid.height());

    auto [ex, ey] = grid.idxToCoords(endIdx);

    std::vector<float> gScore(N, std::numeric_limits<float>::infinity());
    std::vector<bool> visited(N, false);
    std::unordered_map<size_t, size_t> parent;

    using PQEntry = std::pair<float, size_t>; // (f-score, index)
    std::priority_queue<PQEntry, std::vector<PQEntry>, std::greater<>> pq;

    gScore[startIdx] = 0.0f;
    auto [sx, sy] = grid.idxToCoords(startIdx);
    pq.push({heuristicCost(sx, sy, ex, ey, heuristic), startIdx});

    while (!pq.empty()) {
        auto [f, cur] = pq.top(); pq.pop();

        if (visited[cur]) continue;
        visited[cur] = true;

        if (cur != startIdx && cur != endIdx)
            snaps.push_back({cur, CellState::Visited});

        if (cur == endIdx) {
            auto pathSnaps = reconstructPath(parent, endIdx, startIdx);
            snaps.insert(snaps.end(), pathSnaps.begin(), pathSnaps.end());
            return snaps;
        }

        for (auto [nIdx, cost] : getNeighbors(grid, cur, allowDiagonal)) {
            float ng = gScore[cur] + cost;
            if (ng < gScore[nIdx]) {
                gScore[nIdx] = ng;
                parent[nIdx] = cur;
                auto [nx, ny] = grid.idxToCoords(nIdx);
                float h = heuristicCost(nx, ny, ex, ey, heuristic);
                if (!visited[nIdx] && nIdx != startIdx)
                    snaps.push_back({nIdx, CellState::Frontier});
                pq.push({ng + h, nIdx});
            }
        }
    }
    return snaps;
}

// ═══════════════════════════════════════════════════════════════════════════
// Greedy Best-First Search
// ═══════════════════════════════════════════════════════════════════════════
std::vector<CellStateChange> GreedyBFSPathfinder::solve(const Grid& grid, bool allowDiagonal) {
    std::vector<CellStateChange> snaps;
    if (!grid.hasStart() || !grid.hasEnd()) return snaps;

    size_t startIdx = grid.startIdx();
    size_t endIdx   = grid.endIdx();
    size_t N        = static_cast<size_t>(grid.width()) * static_cast<size_t>(grid.height());

    auto [ex, ey] = grid.idxToCoords(endIdx);

    std::vector<bool> visited(N, false);
    std::unordered_map<size_t, size_t> parent;

    using PQEntry = std::pair<float, size_t>;
    std::priority_queue<PQEntry, std::vector<PQEntry>, std::greater<>> pq;

    pq.push({0.0f, startIdx});
    visited[startIdx] = true;

    while (!pq.empty()) {
        auto [h, cur] = pq.top(); pq.pop();

        if (cur != startIdx && cur != endIdx)
            snaps.push_back({cur, CellState::Visited});

        if (cur == endIdx) {
            auto pathSnaps = reconstructPath(parent, endIdx, startIdx);
            snaps.insert(snaps.end(), pathSnaps.begin(), pathSnaps.end());
            return snaps;
        }

        for (auto [nIdx, cost] : getNeighbors(grid, cur, allowDiagonal)) {
            if (!visited[nIdx]) {
                visited[nIdx] = true;
                parent[nIdx]  = cur;
                auto [nx, ny] = grid.idxToCoords(nIdx);
                float nh = heuristicCost(nx, ny, ex, ey, heuristic);
                if (nIdx != endIdx)
                    snaps.push_back({nIdx, CellState::Frontier});
                pq.push({nh, nIdx});
            }
        }
    }
    return snaps;
}
