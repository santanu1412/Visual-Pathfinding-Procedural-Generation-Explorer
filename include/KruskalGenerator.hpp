#pragma once
#include "IMazeGenerator.hpp"

/// Randomized Kruskal's algorithm for maze generation.
/// Uses a Union-Find (Disjoint Set) data structure to efficiently merge
/// connected components while carving passages.
class KruskalGenerator : public IMazeGenerator {
public:
    [[nodiscard]] std::vector<CellStateChange> generate(Grid& grid) override;
    [[nodiscard]] std::string name() const override { return "Kruskal's Algorithm"; }
};
