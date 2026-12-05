# RAMIFY — Binary Tree Maze Adventure

RAMIFY is a C desktop game built with **raylib 6.2**. Its central academic feature is a visible Binary Tree maze-generation demonstration. The game then uses BFS for tree-diameter and entity-placement calculations, while the rendering, input, audio and window handling are provided by raylib.

> **Build status note:** This is a complete first implementation scaffold with working module code and a Windows/VS Code build setup. The current environment does not contain raylib 6.2 or a Windows MinGW toolchain, so the full raylib executable could not be compiled or played here. The maze/BFS algorithms are separately testable; the README includes the exact Windows build steps.

## Project layout

```text
RAMIFY_Project/
├── main.c                     # Shared entry point; no member label
├── CMakeLists.txt
├── build_windows_mingw.bat
├── include/
│   ├── common.h                # Shared game/maze/player/enemy data structures
│   ├── game.h
│   ├── maze_generation.h       # Faith
│   ├── spawn_point.h           # April
│   ├── fog_of_war.h            # Kellie
│   ├── player_movement.h       # Jhon Ray
│   ├── level.h                 # Cedrix
│   ├── ui.h                    # Jhylle
│   ├── enemy_ai.h
│   ├── save_system.h
│   ├── audio.h
│   ├── audio_config.h          # Empty, labelled custom-audio paths
│   └── rendering.h
├── src/
│   ├── game.c                  # Shared coordinator
│   ├── maze_generation.c       # Faith
│   ├── spawn_point.c           # April
│   ├── fog_of_war.c            # Kellie
│   ├── player_movement.c       # Jhon Ray
│   ├── level.c                 # Cedrix
│   ├── ui.c                    # Jhylle
│   ├── enemy_ai.c              # Shared supporting module
│   ├── save_system.c           # Shared supporting module
│   ├── audio.c                 # Shared supporting module
│   └── rendering.c             # Shared supporting module
├── assets/                     # Add optional sprites, fonts and audio here
├── saves/                      # Three save-slot files are created here
├── references/provided/        # Copies of the source material available here
├── docs/                        # Algorithm, integration and commenting guides
└── .vscode/                     # Build, run and debugger configuration
```

## Member label convention

The first line of each individually assigned `.c` and `.h` file is the assigned member's name in a C comment:

- `// Faith` — Binary Tree maze generation
- `// April` — Randomized spawn, exit, chest/key and enemy placement
- `// Kellie` — Fog of war
- `// Jhon Ray` — Player movement
- `// Cedrix` — Level reset and progression
- `// Jhylle` — UI/HUD

Shared files such as `main.c`, `game.c`, `common.h` and common supporting modules intentionally have **no individual member label**.

## Requirements

- Windows 10/11 (64-bit)
- raylib **6.2**
- MinGW-w64 GCC (for the included `.bat` build) or CMake with a raylib CMake package
- VS Code with the Microsoft C/C++ extension (recommended)

## Build with VS Code + MinGW

1. Install raylib 6.2 and MinGW-w64.
2. Make sure `gcc` is available in PATH.
3. Set the environment variable `RAYLIB_PATH` to the raylib folder containing `src/raylib.h`. The default expected folder is `C:\raylib\raylib`.
4. Open this `RAMIFY_Project` folder in VS Code.
5. Press `Ctrl+Shift+B` and select **RAMIFY: Build (MinGW + raylib 6.2)**.
6. Run the output from the project root: `build\RAMIFY.exe`.

The project uses relative paths such as `assets/audio/...` and `saves/...`, so launch it with the project root as the working directory.

### CMake alternative

If your raylib 6.2 installation exports a CMake package:

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="$env:RAYLIB_PATH"
cmake --build build --config Release
```

## Keyboard controls

### Title and menus

- `UP` / `DOWN`: move the menu selection
- `LEFT` / `RIGHT` or `A` / `D`: select a character
- `ENTER`: confirm
- `ESC`: go back, pause or resume depending on the current screen

### Gameplay

- Arrow keys or `WASD`: move
- `M`: toggle fog of war
- `R`: replay the current maze carving slowly (defense demonstration)
- `SPACE`: skip the normal or replay carving demonstration
- `ESC`: pause

There is no mouse navigation. Menu interaction is keyboard-only.

## Gameplay rules included

- Levels 1–10 are letter-shaped mazes spelling `HELLOWORLD`; level 11 onward uses square mazes.
- Each letter uses a 50-column bounding box, 49 rows, and thick strokes generated from a connected 5×7 bitmap expanded into cell blocks.
- Each valid cell makes a Binary Tree north/east choice. For an irregular letter mask, the result is a forest. Disjoint Set Union then adds exactly enough adjacent connector edges to join the components without cycles.
- The carve animation is 5.7 seconds in normal play, then the camera zooms to 1.75×. `R` replays it over approximately 18 seconds.
- BFS finds a tree diameter for the player and exit. The chest is placed to maximize `d(spawn,chest) + d(chest,exit)` among eligible cells, prioritizing an off-path branch.
- Enemies prefer other side-branch cells, begin chasing at a path distance of 3, and return after reaching a maximum 7-cell distance from their original spawn.
- Enemies are non-blocking hazards. Entering the same cell or crossing positions causes a heart loss. The player respawns at the original spawn; key and explored fog are retained. A short respawn-protection period prevents instant repeated damage.
- Lancelot: 6 cells/second and 6-cell vision. The Archivist: 9 cells/second and 4-cell vision.
- Fog uses squared Euclidean distance. Previously seen cells remain explored until the level changes. Enemies are shown only inside the current light radius.
- The chest contains the required key. The exit is locked until the key is collected.
- New levels and restarts restore three hearts. A win zooms back out, then waits for `ENTER` on the YOU WON screen before advancing.
- Three save slots store only the highest cleared level and selected character. Loading starts at highest-cleared + 1 with a fresh maze.

## Audio customization

Open `include/audio_config.h`. Every audio path is initially an empty string, so no audio file is required for the game to run. Put your own files under `assets/audio/music/` or `assets/audio/sfx/`, then fill the matching path macro.

Examples:

```c
#define RAMIFY_MUSIC_TITLE       "assets/audio/music/title.mp3"
#define RAMIFY_MUSIC_GAMEPLAY    "assets/audio/music/gameplay.mp3"
#define RAMIFY_SFX_KEY_PICKUP    "assets/audio/sfx/key_pickup.mp3"
```

All labels are listed in `include/audio_config.h`. If a slot is left empty or its file is absent, the game silently skips that sound. The standard raylib 6.2 source includes MP3 decoding support. If you use a custom raylib build, make sure its audio decoders have not been disabled. Empty paths are safe and require no audio files.

## Important source-availability note

The following originals were available and are copied to `references/provided/`:

- RAMIFY concept board image
- Handwritten gameplay guide, pages 1 and 2
- Master build specification text
- Original player movement C file
- `Radius.c.docx`

The separate `level.c.docx`, `random-spawn-point.docx`, entity-drawing C file, and binary-tree reference MP4 were named in the specification but were not present in the mounted files for this build. Their intended behavior was implemented from the approved requirements and discussion, but those missing originals could not be preserved or compared line-by-line.

## Current visual assets

The game currently draws pixel-style character, orc, chest, key, door and UI approximations using raylib drawing primitives. No separate transparent sprite sheets or audio recordings were supplied in the mounted files. Replace or augment these drawings with approved transparent PNG sprite sheets later if desired; the game logic is not tied to a specific sprite sheet.

## Troubleshooting

- **`raylib.h` not found:** check `RAYLIB_PATH` and confirm it contains `src/raylib.h`.
- **`-lraylib` not found:** make sure the matching 64-bit MinGW raylib library exists in `RAYLIB_PATH\src` or `RAYLIB_PATH\lib`.
- **Program opens then assets are missing:** run from the project root. Audio paths are optional and initially empty.
- **Save folder:** the game creates `saves/` when it starts. Make sure the folder is writable.

Run `run_algorithm_tests.bat` to verify 2,200 seeded maze/placement scenarios, tree connectivity/no-cycles, BFS diameter, chest detours and side-branch enemy placement. See `docs/ALGORITHM_WALKTHROUGH.md`, `docs/INTEGRATION_CHECKLIST.md`, and `docs/COMMENTING_GUIDE.md` for the algorithm explanation, module hand-off rules, and the comment conventions used in the code.
