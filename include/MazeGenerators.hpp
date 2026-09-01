#pragma once
#include "IMazeGenerator.hpp"
#include <random>

// ─── Randomized Prim's ─────────────────────────────────────────────────────
class PrimGenerator : public IMazeGenerator {
public:
    [[nodiscard]] std::vector<CellStateChange> generate(Grid& grid) override;
    [[nodiscard]] std::string name() const override { return "Prim's Algorithm"; }
};

// ─── Recursive Backtracking (randomized DFS) ───────────────────────────────
class BacktrackingGenerator : public IMazeGenerator {
public:
    [[nodiscard]] std::vector<CellStateChange> generate(Grid& grid) override;
    [[nodiscard]] std::string name() const override { return "Recursive Backtracker"; }
};

// ─── Cellular Automata cave generation ──────────────────────────────────────
class CellularAutomataGenerator : public IMazeGenerator {
public:
    [[nodiscard]] std::vector<CellStateChange> generate(Grid& grid) override;
    [[nodiscard]] std::string name() const override { return "Cellular Automata"; }
};
