# PathForge

A highly polished, interactive C++ desktop visualizer for procedural maze generation and pathfinding algorithms. Built with SFML 3 and Dear ImGui, PathForge is designed to explore the mechanics and efficiency of classic algorithms in real-time.

![PathForge Demo](assets/demo.gif) *(Placeholder for demo GIF)*

## Features

- **Procedural Maze Generation**: Watch mazes build themselves step-by-step using:
  - Randomized Prim's Algorithm
  - Recursive Backtracking (Randomized DFS)
  - Cellular Automata (Cave generation)
- **Pathfinding Visualisation**: Compare search strategies in real-time with:
  - Breadth-First Search (BFS)
  - Dijkstra's Algorithm
  - A* Search (Manhattan, Euclidean, and Chebyshev heuristics)
  - Greedy Best-First Search
- **Side-by-Side Comparison Mode**: Run two different algorithms (e.g., A* vs. Dijkstra) on the identical maze simultaneously to visually demonstrate efficiency differences.
- **Interactive Grid**: Paint walls, place start and end nodes, and erase paths with simple mouse controls.
- **Real-time Stats**: Live tracking of nodes explored, final path length, and elapsed solve time.
- **Animation Engine**: Fully controllable playback speed, from instant resolution to slow-motion step-by-step debugging.

## Architecture

PathForge uses a clean Model-View-Controller architecture:
- **Model (`Grid`, `Cell`)**: A cache-friendly 1D vector representing the grid state.
- **Algorithms (`IMazeGenerator`, `IPathfinder`)**: Strategy pattern interfaces. Algorithms execute synchronously and record lightweight `CellStateChange` snapshots, decoupling complex algorithmic logic from the rendering loop.
- **Renderer (`Renderer`)**: A "dumb" renderer that translates grid state to SFML draw calls.
- **UI (`App`)**: Manages the state machine, ImGui overlay, and snapshot playback timing.

## Build Instructions

PathForge is built using CMake and C++17. Dependencies (SFML 3 and ImGui) are automatically fetched during the configuration step.

### Prerequisites
- C++17 compliant compiler (GCC/MinGW, MSVC, Clang)
- CMake 3.14 or higher

### Building

```bash
# Clone the repository
git clone https://github.com/yourusername/PathForge.git
cd PathForge

# Configure the project
cmake -S . -B build

# Build the executable
cmake --build build --config Release
```

The executable will be located in the `build` directory.

## Controls

| Action | Control |
| :--- | :--- |
| **Paint Wall / Place Node** | Left Mouse Button (drag) |
| **Erase Wall** | Right Mouse Button (drag) |
| **Step Animation** | Spacebar |
| **UI Panel** | Configurable speed, algorithms, and grid size |

## License

This project is licensed under the MIT License - see the LICENSE file for details.
