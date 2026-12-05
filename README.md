# Vault Heist: The Escape Network

An interactive graph-algorithms game prototype built with **C++17** and **SFML 3.1.0** . All core data structures (`IntArray`, `IntQueue`, `IntStack`, `MinHeap`, `UnionFind`, `Graph`)

## Features

- **5 Acts / 10 Interactive Missions**:
  - **Act 1**: Map the City (Adjacency List, Matrix, Edge List) & Scout the Districts (BFS, DFS, Connected Components, Undirected Cycle Detection)

  <img src="src/assets/act1.png">

  - **Act 2**: Fastest Escape (Dijkstra with binary `MinHeap`) & Toll Trap (Bellman–Ford with negative edges & negative-cycle detection)

  <img src="src/assets/act2.png">
  
  - **Act 3**: Build the Tunnel (Kruskal + Union-Find) & Power the District (Prim with binary `MinHeap`)

  <img src="src/assets/act3.png">

  - **Act 4**: Schedule the Heist (Kahn's Topological Sort) & Crew Assignment (Bipartite BFS 2-Colouring)

  <img src="src/assets/act4.png">

  - **Act 5**: Find the Weak Point (Tarjan Articulation Points & Bridges) & Escape Capacity (Edmonds–Karp Maximum Flow & Min-Cut)

  <img src="src/assets/act5.png">

- **Progression, Stars & Heat**: Acts 2–5 unlock as you complete previous acts; levels award 0–3 stars based on correctness and mistakes.
- **Background Music & Settings**: Loops `bg.mp3` from startup; includes a Settings screen (`settings.png`) for music on/off, volume slider, and level lock/unlock toggling.

## Setup Instructions

### Prerequisites
- **Windows 10/11** (uses built-in Windows Media Foundation `mfplat`, `mfreadwrite`, `mfuuid`, `ole32` for `menu.mp4` video playback)
- **CMake 3.28+**
- **C++17 compiler** (Visual Studio 2022/2026 MSVC or MinGW-w64)
- **Git** (CMake `FetchContent` automatically downloads SFML 3.1.0)

### Building with Visual Studio
1. Open the repository folder in **Visual Studio** (`File -> Open -> Folder...`).
2. Visual Studio automatically configures `CMakeLists.txt` and fetches **SFML 3.1.0**.
3. Select the `main` startup target and press **F5** (or **Build -> Build All**).

### Building from Command Line
```powershell
cmake -B build
cmake --build build --config Release
```

## Run Instructions

Run the compiled executable (`main.exe`) from your build output directory (e.g. `out\build\x64-debug\bin\main.exe` or `build\bin\Release\main.exe`).

### Running the Unit Test Suite
```powershell
g++ -std=c++17 -Isrc -Iout\build\x64-debug\_deps\sfml-src\include tests\test_algorithms.cpp src\Graph.cpp src\GraphAlgorithms.cpp src\LevelManager.cpp src\Validator.cpp src\ScoreManager.cpp -o tests\test_runner.exe
.\tests\test_runner.exe
```

## Controls

- **Main Menu**: Mouse hover/click or `Up` / `Down` + `Enter` (`CITY MAP`, `SETTINGS`, `EXIT`).
- **Settings Screen**:
  - Click **MUSIC** box to toggle background music `ON` / `OFF`.
  - Click or drag **VOLUME** slider to adjust volume (`0%`–`100%`).
  - Click **UNLOCK ALL LEVELS** (or press `U`) to toggle unlocking/locking all acts.
  - Click top-left **Back Arrow** or press `Esc` to return.
- **City Map**:
  - Click an unlocked Act (`01`–`05`) to enter.
  - Press `U` to toggle unlocking all acts or re-locking uncompleted acts.
  - Click top-left **Back Arrow** or press `Esc` to return to the Main Menu.
- **Level Screens**:
  - Click input boxes and type answers; click radio buttons or dropdowns to select options.
  - Click vertices on the graph where supported (e.g., Level 1.1, 4.2, 5.1).
  - Use bottom-bar algorithm controls (`RUN`, `STEP`, `RESET`, `BACK TO MAP`, etc.) and click **Submit Answer** to validate.

## Project Structure

```text
The-Escape-Network/
├── CMakeLists.txt              # CMake build configuration (SFML 3.1.0 + Media Foundation)
├── README.md                   # Setup, run, controls, and structure documentation
├── tests/
│   └── test_algorithms.cpp     # Automated Section 7 & 7.1 unit test suite
└── src/
    ├── main.cpp                # Entry point (calls runMenu)
    ├── menu.cpp                # Main menu, Media Foundation intro video, bg.mp3 & Settings
    ├── Map.cpp                 # City map, act progression, star HUD, and U toggle
    ├── GameCore.hpp            # Shared structs, data structures, and module declarations
    ├── Graph.cpp               # Graph model & custom IntArray/IntQueue/IntStack/MinHeap/UnionFind
    ├── GraphAlgorithms.cpp     # Pure implementations of all 10 required graph algorithms
    ├── LevelManager.cpp        # 10 predefined campaign graphs & adjacency representations
    ├── Validator.cpp           # Independent answer & invariant validation
    ├── ScoreManager.cpp        # Heat/mistakes budget, star awards, and act unlocking
    ├── Renderer.cpp            # Graph renderer, StatePanel, rounded UI highlights, stars
    ├── Act1.cpp .. Act5.cpp    # Act hubs, level controllers, and pass/fail screens
    └── assets/                 # Images, menu.mp4, and bg.mp3
```
