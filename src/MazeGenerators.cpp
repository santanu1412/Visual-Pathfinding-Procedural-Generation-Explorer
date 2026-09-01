#include "MazeGenerators.hpp"
#include <algorithm>
#include <random>
#include <stack>

static std::mt19937& rng() {
    thread_local std::mt19937 gen(std::random_device{}());
    return gen;
}

// ═══════════════════════════════════════════════════════════════════════════
// Prim's Algorithm
// ═══════════════════════════════════════════════════════════════════════════

// Helper: get neighbors at distance 2 (for maze carving on odd grid coords)
static std::vector<std::pair<int,int>> mazeNeighbors(int x, int y, int w, int h) {
    std::vector<std::pair<int,int>> n;
    constexpr int dirs[][2] = {{0,-2},{0,2},{-2,0},{2,0}};
    for (auto [dx, dy] : dirs) {
        int nx = x + dx, ny = y + dy;
        if (nx >= 1 && nx < w - 1 && ny >= 1 && ny < h - 1)
            n.push_back({nx, ny});
    }
    return n;
}

std::vector<CellStateChange> PrimGenerator::generate(Grid& grid) {
    std::vector<CellStateChange> snaps;
    int W = grid.width(), H = grid.height();

    // Fill everything with walls
    for (int i = 0; i < W * H; ++i) {
        grid.cellAt(static_cast<size_t>(i)).state = CellState::Wall;
        snaps.push_back({static_cast<size_t>(i), CellState::Wall});
    }

    // Start from a random odd cell
    std::uniform_int_distribution<int> distX(0, (W - 2) / 2);
    std::uniform_int_distribution<int> distY(0, (H - 2) / 2);
    int sx = distX(rng()) * 2 + 1;
    int sy = distY(rng()) * 2 + 1;

    size_t sIdx = grid.coordsToIdx(sx, sy);
    grid.cellAt(sIdx).state = CellState::Empty;
    snaps.push_back({sIdx, CellState::Empty});

    // Frontier: (cell_x, cell_y, parent_x, parent_y)
    struct FrontierEntry { int cx, cy, px, py; };
    std::vector<FrontierEntry> frontier;

    for (auto [nx, ny] : mazeNeighbors(sx, sy, W, H)) {
        size_t nIdx = grid.coordsToIdx(nx, ny);
        grid.cellAt(nIdx).state = CellState::Frontier;
        snaps.push_back({nIdx, CellState::Frontier});
        frontier.push_back({nx, ny, sx, sy});
    }

    while (!frontier.empty()) {
        std::uniform_int_distribution<size_t> pick(0, frontier.size() - 1);
        size_t fi = pick(rng());
        auto [fx, fy, px, py] = frontier[fi];
        frontier.erase(frontier.begin() + static_cast<long>(fi));

        size_t fIdx = grid.coordsToIdx(fx, fy);
        if (grid.cellAt(fIdx).state == CellState::Empty)
            continue;

        // Carve the wall between parent and this cell
        int wx = (fx + px) / 2, wy = (fy + py) / 2;
        size_t wIdx = grid.coordsToIdx(wx, wy);
        grid.cellAt(wIdx).state = CellState::Empty;
        snaps.push_back({wIdx, CellState::Empty});

        grid.cellAt(fIdx).state = CellState::Empty;
        snaps.push_back({fIdx, CellState::Empty});

        for (auto [nx, ny] : mazeNeighbors(fx, fy, W, H)) {
            size_t nIdx = grid.coordsToIdx(nx, ny);
            if (grid.cellAt(nIdx).state == CellState::Wall) {
                grid.cellAt(nIdx).state = CellState::Frontier;
                snaps.push_back({nIdx, CellState::Frontier});
                frontier.push_back({nx, ny, fx, fy});
            }
        }
    }
    return snaps;
}

// ═══════════════════════════════════════════════════════════════════════════
// Recursive Backtracking (randomized DFS)
// ═══════════════════════════════════════════════════════════════════════════
std::vector<CellStateChange> BacktrackingGenerator::generate(Grid& grid) {
    std::vector<CellStateChange> snaps;
    int W = grid.width(), H = grid.height();

    for (int i = 0; i < W * H; ++i) {
        grid.cellAt(static_cast<size_t>(i)).state = CellState::Wall;
        snaps.push_back({static_cast<size_t>(i), CellState::Wall});
    }

    std::uniform_int_distribution<int> distX(0, (W - 2) / 2);
    std::uniform_int_distribution<int> distY(0, (H - 2) / 2);
    int sx = distX(rng()) * 2 + 1;
    int sy = distY(rng()) * 2 + 1;

    std::stack<std::pair<int,int>> stack;
    stack.push({sx, sy});

    size_t sIdx = grid.coordsToIdx(sx, sy);
    grid.cellAt(sIdx).state = CellState::Empty;
    snaps.push_back({sIdx, CellState::Empty});

    while (!stack.empty()) {
        auto [cx, cy] = stack.top();

        // Collect unvisited neighbors at distance 2
        auto nbrs = mazeNeighbors(cx, cy, W, H);
        std::vector<std::pair<int,int>> unvisited;
        for (auto [nx, ny] : nbrs) {
            if (grid.cellAt(grid.coordsToIdx(nx, ny)).state == CellState::Wall)
                unvisited.push_back({nx, ny});
        }

        if (unvisited.empty()) {
            stack.pop();
            continue;
        }

        std::uniform_int_distribution<size_t> pick(0, unvisited.size() - 1);
        auto [nx, ny] = unvisited[pick(rng())];

        // Carve wall between current and neighbor
        int wx = (cx + nx) / 2, wy = (cy + ny) / 2;
        size_t wIdx = grid.coordsToIdx(wx, wy);
        grid.cellAt(wIdx).state = CellState::Empty;
        snaps.push_back({wIdx, CellState::Empty});

        size_t nIdx = grid.coordsToIdx(nx, ny);
        grid.cellAt(nIdx).state = CellState::Frontier;
        snaps.push_back({nIdx, CellState::Frontier});
        grid.cellAt(nIdx).state = CellState::Empty;
        snaps.push_back({nIdx, CellState::Empty});

        stack.push({nx, ny});
    }
    return snaps;
}

// ═══════════════════════════════════════════════════════════════════════════
// Cellular Automata cave generation
// ═══════════════════════════════════════════════════════════════════════════
std::vector<CellStateChange> CellularAutomataGenerator::generate(Grid& grid) {
    std::vector<CellStateChange> snaps;
    int W = grid.width(), H = grid.height();
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);

    // Seed random noise
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            size_t idx = grid.coordsToIdx(x, y);
            if (x == 0 || y == 0 || x == W - 1 || y == H - 1) {
                grid.cellAt(idx).state = CellState::Wall;
                snaps.push_back({idx, CellState::Wall});
            } else {
                CellState s = dist(rng()) < 0.45f ? CellState::Wall : CellState::Empty;
                grid.cellAt(idx).state = s;
                snaps.push_back({idx, s});
            }
        }
    }

    // Run 4 smoothing iterations
    for (int iter = 0; iter < 4; ++iter) {
        std::vector<CellState> next(static_cast<size_t>(W) * static_cast<size_t>(H));
        for (int y = 0; y < H; ++y) {
            for (int x = 0; x < W; ++x) {
                size_t idx = grid.coordsToIdx(x, y);
                if (x == 0 || y == 0 || x == W - 1 || y == H - 1) {
                    next[idx] = CellState::Wall;
                    continue;
                }
                int walls = 0;
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx) {
                        if (dx == 0 && dy == 0) continue;
                        if (grid.cellAt(x + dx, y + dy).state == CellState::Wall)
                            ++walls;
                    }

                bool isWall = grid.cellAt(idx).state == CellState::Wall;
                if (isWall)
                    next[idx] = walls >= 4 ? CellState::Wall : CellState::Empty;
                else
                    next[idx] = walls >= 5 ? CellState::Wall : CellState::Empty;
            }
        }
        // Apply and record changes
        for (int y = 1; y < H - 1; ++y) {
            for (int x = 1; x < W - 1; ++x) {
                size_t idx = grid.coordsToIdx(x, y);
                if (grid.cellAt(idx).state != next[idx]) {
                    grid.cellAt(idx).state = next[idx];
                    snaps.push_back({idx, next[idx]});
                }
            }
        }
    }
    return snaps;
}
