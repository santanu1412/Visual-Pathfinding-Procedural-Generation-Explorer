#pragma once
#include "Grid.hpp"
#include "Snapshot.hpp"
#include "MazeGenerators.hpp"
#include "Pathfinders.hpp"
#include "Renderer.hpp"

#include <SFML/Graphics.hpp>
#include <imgui.h>
#include <imgui-SFML.h>

#include <memory>
#include <string>
#include <vector>

/// Application state machine
enum class AppState { Idle, Generating, ReadyToSolve, Solving, Solved };

/// Main application class — owns the window, grid, renderer, and all UI state.
class App {
public:
    App();
    void run();

private:
    // ── Core loop phases ─────────────────────────────────────────────────
    void handleEvents();
    void update();
    void render();

    // ── UI ───────────────────────────────────────────────────────────────
    void drawUI();
    void drawComparisonUI();

    // ── Snapshot playback ────────────────────────────────────────────────
    void startAnimation(std::vector<CellStateChange> snaps, bool isGeneration);
    void tickAnimation();
    void applySnapshot(const CellStateChange& snap);
    void finishAnimation();

    // ── Comparison mode ──────────────────────────────────────────────────
    void startComparison();
    void tickComparison();

    // ── Helpers ──────────────────────────────────────────────────────────
    void recalcCellSize();
    [[nodiscard]] std::pair<int,int> mouseToCellCoords(int mx, int my) const;

    // ── Data ─────────────────────────────────────────────────────────────
    sf::RenderWindow m_window;
    Grid m_grid;
    Renderer m_renderer;
    sf::Clock m_deltaClock;

    AppState m_state = AppState::Idle;

    // Snapshot playback
    std::vector<CellStateChange> m_snapshots;
    size_t m_snapIdx = 0;
    sf::Clock m_animClock;

    // Speed: ms per step (0 = instant)
    float m_speedMs = 5.0f;

    // UI state
    int m_mazeAlgoIdx     = 0;
    int m_pathAlgoIdx     = 0;
    int m_heuristicIdx    = 0;
    bool m_allowDiagonal  = false;
    int m_gridW           = 51;
    int m_gridH           = 35;
    float m_cellSize      = 16.0f;
    float m_gridOffsetX   = 0.0f;
    float m_gridOffsetY   = 0.0f;

    // Paint mode
    enum class PaintMode { Wall, Start, End };
    PaintMode m_paintMode = PaintMode::Wall;

    // Stats
    int m_nodesExplored = 0;
    int m_pathLength    = 0;
    float m_solveTimeMs = 0.0f;

    // Comparison mode
    bool m_comparisonMode       = false;
    int m_compPathAlgoIdx1      = 0;
    int m_compPathAlgoIdx2      = 2; // A* by default
    Grid m_compGrid1{1, 1};
    Grid m_compGrid2{1, 1};
    std::vector<CellStateChange> m_compSnaps1, m_compSnaps2;
    size_t m_compSnapIdx1 = 0, m_compSnapIdx2 = 0;
    int m_compNodes1 = 0, m_compNodes2 = 0;
    int m_compPath1  = 0, m_compPath2  = 0;
    bool m_compRunning = false;
    sf::Clock m_compAnimClock;

    // Algorithm registries (filled in constructor)
    std::vector<std::unique_ptr<IMazeGenerator>> m_mazeAlgos;
    std::vector<std::unique_ptr<IPathfinder>>    m_pathAlgos;

    static constexpr float UI_PANEL_WIDTH = 280.0f;

#ifdef PATHFORGE_VERSION
    static constexpr const char* VERSION = PATHFORGE_VERSION;
#else
    static constexpr const char* VERSION = "dev";
#endif
};
