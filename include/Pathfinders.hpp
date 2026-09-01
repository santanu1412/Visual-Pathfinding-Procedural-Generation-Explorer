#pragma once
#include "IPathfinder.hpp"
#include <cmath>
#include <functional>
#include <numbers>
#include <string>

/// Heuristic functions for A* and Greedy Best-First
enum class Heuristic { Manhattan, Euclidean, Chebyshev };

[[nodiscard]] inline float heuristicCost(int x1, int y1, int x2, int y2, Heuristic h) {
    int dx = std::abs(x1 - x2), dy = std::abs(y1 - y2);
    switch (h) {
        case Heuristic::Manhattan:  return static_cast<float>(dx + dy);
        case Heuristic::Euclidean:  return std::sqrt(static_cast<float>(dx*dx + dy*dy));
        case Heuristic::Chebyshev:  return static_cast<float>(std::max(dx, dy));
    }
    return 0.0f;
}

// ─── BFS ────────────────────────────────────────────────────────────────────
class BFSPathfinder : public IPathfinder {
public:
    [[nodiscard]] std::vector<CellStateChange> solve(const Grid& grid, bool allowDiagonal) override;
    [[nodiscard]] std::string name() const override { return "BFS"; }
};

// ─── Dijkstra ───────────────────────────────────────────────────────────────
class DijkstraPathfinder : public IPathfinder {
public:
    [[nodiscard]] std::vector<CellStateChange> solve(const Grid& grid, bool allowDiagonal) override;
    [[nodiscard]] std::string name() const override { return "Dijkstra"; }
};

// ─── A* ─────────────────────────────────────────────────────────────────────
class AStarPathfinder : public IPathfinder {
public:
    Heuristic heuristic = Heuristic::Manhattan;
    [[nodiscard]] std::vector<CellStateChange> solve(const Grid& grid, bool allowDiagonal) override;
    [[nodiscard]] std::string name() const override { return "A*"; }
};

// ─── Greedy Best-First ──────────────────────────────────────────────────────
class GreedyBFSPathfinder : public IPathfinder {
public:
    Heuristic heuristic = Heuristic::Manhattan;
    [[nodiscard]] std::vector<CellStateChange> solve(const Grid& grid, bool allowDiagonal) override;
    [[nodiscard]] std::string name() const override { return "Greedy Best-First"; }
};
