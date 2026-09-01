#include "KruskalGenerator.hpp"
#include <algorithm>
#include <numeric>
#include <random>
#include <vector>

// ═══════════════════════════════════════════════════════════════════════════
// Kruskal's Algorithm (Randomized)
//
// 1. Start with all odd-coordinate cells as isolated rooms (walls everywhere).
// 2. List all possible walls between adjacent rooms (at distance 2).
// 3. Shuffle the wall list randomly.
// 4. For each wall, if the two rooms it separates are in different sets,
//    remove the wall and union the sets.
//
// Uses Union-Find with path compression and union by rank for near-O(1)
// amortized set operations.
// ═══════════════════════════════════════════════════════════════════════════

namespace {

/// Disjoint Set (Union-Find) with path compression and union by rank.
class DisjointSet {
public:
    explicit DisjointSet(size_t n) : m_parent(n), m_rank(n, 0) {
        std::iota(m_parent.begin(), m_parent.end(), size_t{0});
    }

    size_t find(size_t x) {
        while (m_parent[x] != x) {
            m_parent[x] = m_parent[m_parent[x]]; // path compression (halving)
            x = m_parent[x];
        }
        return x;
    }

    bool unite(size_t a, size_t b) {
        size_t ra = find(a), rb = find(b);
        if (ra == rb) return false;
        if (m_rank[ra] < m_rank[rb]) std::swap(ra, rb);
        m_parent[rb] = ra;
        if (m_rank[ra] == m_rank[rb]) ++m_rank[ra];
        return true;
    }

private:
    std::vector<size_t> m_parent;
    std::vector<size_t> m_rank;
};

} // anonymous namespace

std::vector<CellStateChange> KruskalGenerator::generate(Grid& grid) {
    std::vector<CellStateChange> snaps;
    int W = grid.width(), H = grid.height();

    // Fill everything with walls
    for (int i = 0; i < W * H; ++i) {
        grid.cellAt(static_cast<size_t>(i)).state = CellState::Wall;
        snaps.push_back({static_cast<size_t>(i), CellState::Wall});
    }

    // Carve all odd-coordinate cells as individual rooms
    // Map each room to a sequential ID for the disjoint set
    std::vector<size_t> roomIndices; // grid index of each room
    std::unordered_map<size_t, size_t> gridIdxToRoom; // grid index → room ID

    for (int y = 1; y < H - 1; y += 2) {
        for (int x = 1; x < W - 1; x += 2) {
            size_t idx = grid.coordsToIdx(x, y);
            grid.cellAt(idx).state = CellState::Empty;
            snaps.push_back({idx, CellState::Empty});
            gridIdxToRoom[idx] = roomIndices.size();
            roomIndices.push_back(idx);
        }
    }

    // Build a list of all walls between adjacent rooms
    struct WallEdge {
        size_t room1;    // room ID
        size_t room2;    // room ID
        size_t wallIdx;  // grid index of the wall cell between them
    };

    std::vector<WallEdge> walls;

    for (int y = 1; y < H - 1; y += 2) {
        for (int x = 1; x < W - 1; x += 2) {
            size_t roomIdx = grid.coordsToIdx(x, y);
            size_t roomId = gridIdxToRoom[roomIdx];

            // Right neighbor (x+2, y)
            if (x + 2 < W - 1) {
                size_t neighborIdx = grid.coordsToIdx(x + 2, y);
                size_t neighborId = gridIdxToRoom[neighborIdx];
                size_t wallIdx = grid.coordsToIdx(x + 1, y);
                walls.push_back({roomId, neighborId, wallIdx});
            }

            // Down neighbor (x, y+2)
            if (y + 2 < H - 1) {
                size_t neighborIdx = grid.coordsToIdx(x, y + 2);
                size_t neighborId = gridIdxToRoom[neighborIdx];
                size_t wallIdx = grid.coordsToIdx(x, y + 1);
                walls.push_back({roomId, neighborId, wallIdx});
            }
        }
    }

    // Shuffle walls randomly
    thread_local std::mt19937 gen(std::random_device{}());
    std::shuffle(walls.begin(), walls.end(), gen);

    // Process walls using Union-Find
    DisjointSet dset(roomIndices.size());

    for (const auto& wall : walls) {
        if (dset.unite(wall.room1, wall.room2)) {
            // Remove the wall — carve the passage
            grid.cellAt(wall.wallIdx).state = CellState::Frontier;
            snaps.push_back({wall.wallIdx, CellState::Frontier});

            grid.cellAt(wall.wallIdx).state = CellState::Empty;
            snaps.push_back({wall.wallIdx, CellState::Empty});
        }
    }

    return snaps;
}
