#include "App.hpp"
#include "JumpPointSearch.hpp"
#include "KruskalGenerator.hpp"
#include <algorithm>
#include <cmath>
#include <string>

// ═══════════════════════════════════════════════════════════════════════════
// Construction
// ═══════════════════════════════════════════════════════════════════════════
App::App()
    : m_window(sf::VideoMode({1280u, 720u}), "PathForge"),
      m_grid(51, 35)
{
    m_window.setFramerateLimit(60);
    if (!ImGui::SFML::Init(m_window)) {
        throw std::runtime_error("Failed to initialise ImGui-SFML");
    }

    // Style: dark rounded
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding   = 8.0f;
    style.FrameRounding    = 4.0f;
    style.GrabRounding     = 4.0f;
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.12f, 0.12f, 0.14f, 0.95f);

    // Register algorithms
    m_mazeAlgos.push_back(std::make_unique<PrimGenerator>());
    m_mazeAlgos.push_back(std::make_unique<BacktrackingGenerator>());
    m_mazeAlgos.push_back(std::make_unique<CellularAutomataGenerator>());
    m_mazeAlgos.push_back(std::make_unique<KruskalGenerator>());

    m_pathAlgos.push_back(std::make_unique<BFSPathfinder>());
    m_pathAlgos.push_back(std::make_unique<DijkstraPathfinder>());
    m_pathAlgos.push_back(std::make_unique<AStarPathfinder>());
    m_pathAlgos.push_back(std::make_unique<GreedyBFSPathfinder>());
    m_pathAlgos.push_back(std::make_unique<JumpPointSearchPathfinder>());

    recalcCellSize();
}

// ═══════════════════════════════════════════════════════════════════════════
// Main loop
// ═══════════════════════════════════════════════════════════════════════════
void App::run() {
    while (m_window.isOpen()) {
        handleEvents();
        update();
        render();
    }
    ImGui::SFML::Shutdown();
}

// ═══════════════════════════════════════════════════════════════════════════
// Events
// ═══════════════════════════════════════════════════════════════════════════
void App::handleEvents() {
    while (const auto event = m_window.pollEvent()) {
        ImGui::SFML::ProcessEvent(m_window, *event);

        if (event->is<sf::Event::Closed>()) {
            m_window.close();
            return;
        }

        if (event->is<sf::Event::Resized>()) {
            auto sz = event->getIf<sf::Event::Resized>();
            sf::FloatRect visibleArea({0.f, 0.f},
                                     {static_cast<float>(sz->size.x),
                                      static_cast<float>(sz->size.y)});
            m_window.setView(sf::View(visibleArea));
            recalcCellSize();
        }

        // Step-forward on Space
        if (const auto* kp = event->getIf<sf::Event::KeyPressed>()) {
            if (kp->code == sf::Keyboard::Key::Space) {
                if (m_state == AppState::Generating || m_state == AppState::Solving) {
                    if (m_snapIdx < m_snapshots.size()) {
                        applySnapshot(m_snapshots[m_snapIdx++]);
                        if (m_snapIdx >= m_snapshots.size()) finishAnimation();
                    }
                }
            }
        }
    }

    // ── Mouse painting (while not over ImGui) ────────────────────────────
    if (!ImGui::GetIO().WantCaptureMouse &&
        (m_state == AppState::Idle || m_state == AppState::ReadyToSolve || m_state == AppState::Solved))
    {
        auto mpos = sf::Mouse::getPosition(m_window);
        auto [gx, gy] = mouseToCellCoords(mpos.x, mpos.y);

        if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left) &&
            m_grid.inBounds(gx, gy))
        {
            if (m_state == AppState::Solved) {
                m_grid.clearPath();
                m_state = AppState::ReadyToSolve;
            }
            switch (m_paintMode) {
                case PaintMode::Wall:
                    if (m_grid.cellAt(gx, gy).state != CellState::Start &&
                        m_grid.cellAt(gx, gy).state != CellState::End)
                        m_grid.cellAt(gx, gy).state = CellState::Wall;
                    break;
                case PaintMode::Start: m_grid.setStart(gx, gy); break;
                case PaintMode::End:   m_grid.setEnd(gx, gy);   break;
            }
        }
        if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Right) &&
            m_grid.inBounds(gx, gy))
        {
            if (m_state == AppState::Solved) {
                m_grid.clearPath();
                m_state = AppState::ReadyToSolve;
            }
            auto& cell = m_grid.cellAt(gx, gy);
            if (cell.state == CellState::Wall) cell.state = CellState::Empty;
        }
    }
}

// ═══════════════════════════════════════════════════════════════════════════
// Update
// ═══════════════════════════════════════════════════════════════════════════
void App::update() {
    ImGui::SFML::Update(m_window, m_deltaClock.restart());
    tickAnimation();
    if (m_comparisonMode && m_compRunning) tickComparison();
}

// ═══════════════════════════════════════════════════════════════════════════
// Render
// ═══════════════════════════════════════════════════════════════════════════
void App::render() {
    m_window.clear(sf::Color(20, 20, 22));

    if (m_comparisonMode && m_compRunning) {
        // Draw two grids side-by-side
        float halfW = (m_window.getSize().x - UI_PANEL_WIDTH) / 2.0f;
        float compCellSize = std::min(
            (halfW - 20.0f) / m_compGrid1.width(),
            static_cast<float>(m_window.getSize().y - 40) / m_compGrid1.height());
        compCellSize = std::max(2.0f, std::floor(compCellSize));

        m_renderer.draw(m_window, m_compGrid1, 10, 20, compCellSize);
        m_renderer.draw(m_window, m_compGrid2, halfW + 10, 20, compCellSize);
    } else {
        m_renderer.draw(m_window, m_grid, m_gridOffsetX, m_gridOffsetY, m_cellSize);

        // Hover highlight
        if (!ImGui::GetIO().WantCaptureMouse) {
            auto mpos = sf::Mouse::getPosition(m_window);
            auto [gx, gy] = mouseToCellCoords(mpos.x, mpos.y);
            if (m_grid.inBounds(gx, gy))
                m_renderer.drawHover(m_window, gx, gy, m_gridOffsetX, m_gridOffsetY, m_cellSize);
        }
    }

    // Legend (bottom-right of grid area)
    m_renderer.drawLegend(m_window,
                          m_window.getSize().x - UI_PANEL_WIDTH - 100,
                          m_window.getSize().y - 160.0f);

    drawUI();

    ImGui::SFML::Render(m_window);
    m_window.display();
}

// ═══════════════════════════════════════════════════════════════════════════
// UI Panel
// ═══════════════════════════════════════════════════════════════════════════
void App::drawUI() {
    ImGui::SetNextWindowPos(ImVec2(m_window.getSize().x - UI_PANEL_WIDTH, 0));
    ImGui::SetNextWindowSize(ImVec2(UI_PANEL_WIDTH, static_cast<float>(m_window.getSize().y)));

    std::string title = std::string("PathForge v") + VERSION;
    ImGui::Begin(title.c_str(), nullptr,
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                 ImGuiWindowFlags_NoCollapse);

    // ── Grid size ────────────────────────────────────────────────────────
    ImGui::SeparatorText("Grid");
    bool sizeChanged = false;
    sizeChanged |= ImGui::SliderInt("Width",  &m_gridW, 11, 151);
    sizeChanged |= ImGui::SliderInt("Height", &m_gridH, 11, 101);
    // Force odd for maze generators
    if (m_gridW % 2 == 0) m_gridW++;
    if (m_gridH % 2 == 0) m_gridH++;
    if (sizeChanged) {
        m_grid.resize(m_gridW, m_gridH);
        m_state = AppState::Idle;
        recalcCellSize();
    }

    // ── Maze generation ──────────────────────────────────────────────────
    ImGui::SeparatorText("Maze Generation");
    {
        std::vector<const char*> names;
        for (auto& g : m_mazeAlgos) names.push_back(g->name().c_str());
        ImGui::Combo("Algorithm##maze", &m_mazeAlgoIdx, names.data(),
                     static_cast<int>(names.size()));
    }

    bool canGenerate = (m_state == AppState::Idle ||
                        m_state == AppState::ReadyToSolve ||
                        m_state == AppState::Solved);
    if (!canGenerate) ImGui::BeginDisabled();
    if (ImGui::Button("Generate Maze", ImVec2(-1, 0))) {
        m_grid.clearAll();
        m_comparisonMode = false;
        m_compRunning = false;
        auto snaps = m_mazeAlgos[m_mazeAlgoIdx]->generate(m_grid);
        // Reset grid then replay via animation
        m_grid.clearAll();
        startAnimation(std::move(snaps), true);
    }
    if (!canGenerate) ImGui::EndDisabled();

    // ── Pathfinding ──────────────────────────────────────────────────────
    ImGui::SeparatorText("Pathfinding");
    {
        std::vector<const char*> names;
        for (auto& p : m_pathAlgos) names.push_back(p->name().c_str());
        ImGui::Combo("Algorithm##path", &m_pathAlgoIdx, names.data(),
                     static_cast<int>(names.size()));
    }

    // Heuristic dropdown (only for A* and Greedy)
    if (m_pathAlgoIdx >= 2) {
        const char* heuristics[] = {"Manhattan", "Euclidean", "Chebyshev"};
        ImGui::Combo("Heuristic", &m_heuristicIdx, heuristics, 3);
    }

    ImGui::Checkbox("Allow Diagonal", &m_allowDiagonal);

    bool canSolve = (m_state == AppState::ReadyToSolve || m_state == AppState::Solved) &&
                     m_grid.hasStart() && m_grid.hasEnd();
    if (!canSolve) ImGui::BeginDisabled();
    if (ImGui::Button("Solve", ImVec2(-1, 0))) {
        m_grid.clearPath();
        m_comparisonMode = false;
        m_compRunning = false;

        // Set heuristic if applicable
        if (auto* astar = dynamic_cast<AStarPathfinder*>(m_pathAlgos[m_pathAlgoIdx].get()))
            astar->heuristic = static_cast<Heuristic>(m_heuristicIdx);
        if (auto* gbfs = dynamic_cast<GreedyBFSPathfinder*>(m_pathAlgos[m_pathAlgoIdx].get()))
            gbfs->heuristic = static_cast<Heuristic>(m_heuristicIdx);
        if (auto* jps = dynamic_cast<JumpPointSearchPathfinder*>(m_pathAlgos[m_pathAlgoIdx].get()))
            jps->heuristic = static_cast<Heuristic>(m_heuristicIdx);

        // Run algorithm on a copy, then animate on the real grid
        Grid copy = m_grid;
        auto snaps = m_pathAlgos[m_pathAlgoIdx]->solve(copy, m_allowDiagonal);
        startAnimation(std::move(snaps), false);
    }
    if (!canSolve) ImGui::EndDisabled();

    // ── Speed ────────────────────────────────────────────────────────────
    ImGui::SeparatorText("Speed");
    ImGui::SliderFloat("ms/step", &m_speedMs, 0.0f, 200.0f, "%.0f");
    if (ImGui::Button("Instant")) m_speedMs = 0.0f;
    ImGui::SameLine();
    if (ImGui::Button("Fast")) m_speedMs = 2.0f;
    ImGui::SameLine();
    if (ImGui::Button("Slow")) m_speedMs = 100.0f;

    // ── Paint mode ───────────────────────────────────────────────────────
    ImGui::SeparatorText("Paint Mode");
    if (ImGui::RadioButton("Wall",  m_paintMode == PaintMode::Wall))  m_paintMode = PaintMode::Wall;
    ImGui::SameLine();
    if (ImGui::RadioButton("Start", m_paintMode == PaintMode::Start)) m_paintMode = PaintMode::Start;
    ImGui::SameLine();
    if (ImGui::RadioButton("End",   m_paintMode == PaintMode::End))   m_paintMode = PaintMode::End;

    // ── Actions ──────────────────────────────────────────────────────────
    ImGui::SeparatorText("Actions");
    if (ImGui::Button("Clear Path", ImVec2(-1, 0))) {
        m_grid.clearPath();
        if (m_state == AppState::Solved) m_state = AppState::ReadyToSolve;
        m_comparisonMode = false;
        m_compRunning = false;
    }
    if (ImGui::Button("Reset All", ImVec2(-1, 0))) {
        m_grid.clearAll();
        m_state = AppState::Idle;
        m_nodesExplored = 0;
        m_pathLength = 0;
        m_solveTimeMs = 0.0f;
        m_comparisonMode = false;
        m_compRunning = false;
    }

    // ── Comparison Mode ──────────────────────────────────────────────────
    ImGui::SeparatorText("Comparison Mode");
    drawComparisonUI();

    // ── Stats ────────────────────────────────────────────────────────────
    ImGui::SeparatorText("Stats");
    if (m_comparisonMode && m_compRunning) {
        // Get algo names
        auto name1 = m_pathAlgos[m_compPathAlgoIdx1]->name();
        auto name2 = m_pathAlgos[m_compPathAlgoIdx2]->name();
        ImGui::Text("%s: %d nodes, %d path", name1.c_str(), m_compNodes1, m_compPath1);
        ImGui::Text("%s: %d nodes, %d path", name2.c_str(), m_compNodes2, m_compPath2);
    } else {
        ImGui::Text("Nodes explored: %d", m_nodesExplored);
        ImGui::Text("Path length:    %d", m_pathLength);
        ImGui::Text("Solve time:     %.1f ms", m_solveTimeMs);
    }

    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f),
                       "LMB: paint | RMB: erase\nSpace: step forward");

    ImGui::End();
}

void App::drawComparisonUI() {
    std::vector<const char*> names;
    for (auto& p : m_pathAlgos) names.push_back(p->name().c_str());

    ImGui::Combo("Algo 1", &m_compPathAlgoIdx1, names.data(),
                 static_cast<int>(names.size()));
    ImGui::Combo("Algo 2", &m_compPathAlgoIdx2, names.data(),
                 static_cast<int>(names.size()));

    bool canCompare = (m_state == AppState::ReadyToSolve || m_state == AppState::Solved) &&
                       m_grid.hasStart() && m_grid.hasEnd();
    if (!canCompare) ImGui::BeginDisabled();
    if (ImGui::Button("Compare!", ImVec2(-1, 0))) {
        startComparison();
    }
    if (!canCompare) ImGui::EndDisabled();
}

// ═══════════════════════════════════════════════════════════════════════════
// Animation
// ═══════════════════════════════════════════════════════════════════════════
void App::startAnimation(std::vector<CellStateChange> snaps, bool isGeneration) {
    m_snapshots = std::move(snaps);
    m_snapIdx = 0;
    m_state = isGeneration ? AppState::Generating : AppState::Solving;
    m_animClock.restart();
    m_nodesExplored = 0;
    m_pathLength = 0;
    m_solveTimeMs = 0.0f;
}

void App::tickAnimation() {
    if (m_state != AppState::Generating && m_state != AppState::Solving) return;
    if (m_snapIdx >= m_snapshots.size()) { finishAnimation(); return; }

    if (m_speedMs <= 0.0f) {
        // Instant: apply all remaining
        while (m_snapIdx < m_snapshots.size())
            applySnapshot(m_snapshots[m_snapIdx++]);
        finishAnimation();
        return;
    }

    float elapsedMs = m_animClock.getElapsedTime().asSeconds() * 1000.0f;
    if (elapsedMs >= m_speedMs) {
        int steps = std::max(1, static_cast<int>(elapsedMs / m_speedMs));
        for (int i = 0; i < steps && m_snapIdx < m_snapshots.size(); ++i)
            applySnapshot(m_snapshots[m_snapIdx++]);
        m_animClock.restart();
    }
}

void App::applySnapshot(const CellStateChange& snap) {
    auto curState = m_grid.cellAt(snap.idx).state;
    // Don't overwrite Start/End
    if (curState == CellState::Start || curState == CellState::End) return;
    m_grid.cellAt(snap.idx).state = snap.newState;

    if (m_state == AppState::Solving) {
        if (snap.newState == CellState::Visited) m_nodesExplored++;
        if (snap.newState == CellState::Path) m_pathLength++;
        m_solveTimeMs = m_animClock.getElapsedTime().asSeconds() * 1000.0f;
    }
}

void App::finishAnimation() {
    if (m_state == AppState::Generating)
        m_state = AppState::ReadyToSolve;
    else if (m_state == AppState::Solving)
        m_state = AppState::Solved;
}

// ═══════════════════════════════════════════════════════════════════════════
// Comparison Mode
// ═══════════════════════════════════════════════════════════════════════════
void App::startComparison() {
    m_grid.clearPath();
    m_comparisonMode = true;
    m_compRunning = true;

    // Deep copy the grid for each algo
    m_compGrid1 = m_grid;
    m_compGrid2 = m_grid;

    // Set heuristics
    if (auto* a = dynamic_cast<AStarPathfinder*>(m_pathAlgos[m_compPathAlgoIdx1].get()))
        a->heuristic = static_cast<Heuristic>(m_heuristicIdx);
    if (auto* a = dynamic_cast<AStarPathfinder*>(m_pathAlgos[m_compPathAlgoIdx2].get()))
        a->heuristic = static_cast<Heuristic>(m_heuristicIdx);
    if (auto* g = dynamic_cast<GreedyBFSPathfinder*>(m_pathAlgos[m_compPathAlgoIdx1].get()))
        g->heuristic = static_cast<Heuristic>(m_heuristicIdx);
    if (auto* g = dynamic_cast<GreedyBFSPathfinder*>(m_pathAlgos[m_compPathAlgoIdx2].get()))
        g->heuristic = static_cast<Heuristic>(m_heuristicIdx);
    if (auto* j = dynamic_cast<JumpPointSearchPathfinder*>(m_pathAlgos[m_compPathAlgoIdx1].get()))
        j->heuristic = static_cast<Heuristic>(m_heuristicIdx);
    if (auto* j = dynamic_cast<JumpPointSearchPathfinder*>(m_pathAlgos[m_compPathAlgoIdx2].get()))
        j->heuristic = static_cast<Heuristic>(m_heuristicIdx);

    // Solve both on copies
    Grid copy1 = m_grid, copy2 = m_grid;
    m_compSnaps1 = m_pathAlgos[m_compPathAlgoIdx1]->solve(copy1, m_allowDiagonal);
    m_compSnaps2 = m_pathAlgos[m_compPathAlgoIdx2]->solve(copy2, m_allowDiagonal);
    m_compSnapIdx1 = 0;
    m_compSnapIdx2 = 0;
    m_compNodes1 = 0; m_compNodes2 = 0;
    m_compPath1  = 0; m_compPath2  = 0;
    m_compAnimClock.restart();
}

void App::tickComparison() {
    if (!m_compRunning) return;

    bool done1 = m_compSnapIdx1 >= m_compSnaps1.size();
    bool done2 = m_compSnapIdx2 >= m_compSnaps2.size();
    if (done1 && done2) { m_compRunning = false; return; }

    if (m_speedMs <= 0.0f) {
        while (m_compSnapIdx1 < m_compSnaps1.size()) {
            auto& s = m_compSnaps1[m_compSnapIdx1++];
            auto cur = m_compGrid1.cellAt(s.idx).state;
            if (cur != CellState::Start && cur != CellState::End) {
                m_compGrid1.cellAt(s.idx).state = s.newState;
                if (s.newState == CellState::Visited) m_compNodes1++;
                if (s.newState == CellState::Path)    m_compPath1++;
            }
        }
        while (m_compSnapIdx2 < m_compSnaps2.size()) {
            auto& s = m_compSnaps2[m_compSnapIdx2++];
            auto cur = m_compGrid2.cellAt(s.idx).state;
            if (cur != CellState::Start && cur != CellState::End) {
                m_compGrid2.cellAt(s.idx).state = s.newState;
                if (s.newState == CellState::Visited) m_compNodes2++;
                if (s.newState == CellState::Path)    m_compPath2++;
            }
        }
        m_compRunning = false;
        return;
    }

    float elapsedMs = m_compAnimClock.getElapsedTime().asSeconds() * 1000.0f;
    if (elapsedMs >= m_speedMs) {
        int steps = std::max(1, static_cast<int>(elapsedMs / m_speedMs));
        for (int i = 0; i < steps; ++i) {
            if (m_compSnapIdx1 < m_compSnaps1.size()) {
                auto& s = m_compSnaps1[m_compSnapIdx1++];
                auto cur = m_compGrid1.cellAt(s.idx).state;
                if (cur != CellState::Start && cur != CellState::End) {
                    m_compGrid1.cellAt(s.idx).state = s.newState;
                    if (s.newState == CellState::Visited) m_compNodes1++;
                    if (s.newState == CellState::Path)    m_compPath1++;
                }
            }
            if (m_compSnapIdx2 < m_compSnaps2.size()) {
                auto& s = m_compSnaps2[m_compSnapIdx2++];
                auto cur = m_compGrid2.cellAt(s.idx).state;
                if (cur != CellState::Start && cur != CellState::End) {
                    m_compGrid2.cellAt(s.idx).state = s.newState;
                    if (s.newState == CellState::Visited) m_compNodes2++;
                    if (s.newState == CellState::Path)    m_compPath2++;
                }
            }
        }
        m_compAnimClock.restart();
    }
}

// ═══════════════════════════════════════════════════════════════════════════
// Helpers
// ═══════════════════════════════════════════════════════════════════════════
void App::recalcCellSize() {
    float availW = m_window.getSize().x - UI_PANEL_WIDTH - 20.0f;
    float availH = static_cast<float>(m_window.getSize().y) - 20.0f;
    float csW = availW / m_grid.width();
    float csH = availH / m_grid.height();
    m_cellSize = std::max(2.0f, std::floor(std::min(csW, csH)));

    // Center the grid in the available area
    float totalW = m_cellSize * m_grid.width();
    float totalH = m_cellSize * m_grid.height();
    m_gridOffsetX = (availW - totalW) / 2.0f + 10.0f;
    m_gridOffsetY = (static_cast<float>(m_window.getSize().y) - totalH) / 2.0f;
}

std::pair<int,int> App::mouseToCellCoords(int mx, int my) const {
    int gx = static_cast<int>((mx - m_gridOffsetX) / m_cellSize);
    int gy = static_cast<int>((my - m_gridOffsetY) / m_cellSize);
    return {gx, gy};
}
