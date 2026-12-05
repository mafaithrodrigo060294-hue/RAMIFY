# RAMIFY Commenting Guide

Comments in this project are intended as maintenance and learning guides. They should explain the purpose of a module, the reason for an important algorithm decision, assumptions, edge cases, and how one member's module hands information to another. Avoid comments that merely repeat the next line of C.

## 1. Member label rule

The first line of each individually assigned source/header file is the member's name in a C comment:

- `// Faith` — `maze_generation.c` and `maze_generation.h`
- `// April` — `spawn_point.c` and `spawn_point.h`
- `// Kellie` — `fog_of_war.c` and `fog_of_war.h`
- `// Jhon Ray` — `player_movement.c` and `player_movement.h`
- `// Cedrix` — `level.c` and `level.h`
- `// Jhylle` — `ui.c` and `ui.h`

Shared files such as `main.c`, `game.c`, `common.h`, shared support modules, and shared tests do not have an individual member label.

## 2. What to explain in comments

1. **Module purpose:** what responsibility belongs in this file and what belongs elsewhere.
2. **Inputs and outputs:** what the function receives and what it changes or returns.
3. **Algorithm reason:** why BFS is used for shortest paths, why tree diameter is found with two BFS passes, why DSU only joins different components, or why fog uses squared Euclidean distance.
4. **Invariants:** conditions that must remain true, such as every valid maze cell being connected and `edge_count == valid_cell_count - 1` for the final tree.
5. **Edge cases:** invalid coordinates, a blocked wall, no available placement, an empty audio path, or a save slot that does not exist.
6. **Module hand-off:** which shared structure or function other modules use.

## 3. Function comment pattern

Use this style for important functions:

```c
/*
 * purpose: one sentence describing the job of this function.
 * inputs: describe required pointers, coordinates, or state.
 * result: explain the return value and important state changes.
 * note: record an algorithm invariant or a non-obvious design choice.
 */
```

A short inline comment is appropriate for a non-obvious condition. Do not add comments to every assignment or brace; too many obvious comments make code harder to read.

## 4. Shared data rule

Use `include/common.h` as the single source of truth for `Game`, `Maze`, `Player`, `Enemy`, screen states, and constants. Do not redeclare those structures inside a member module. If a shared field changes, update the owning interface and check every module that reads it.

## 5. Before submitting a module

- Keep the required first-line member label.
- Keep public function declarations in the matching header.
- Explain non-obvious algorithm steps.
- Check array indexing against live `rows` and `cols`.
- Compile with warnings enabled.
- Run the algorithm tests when the change affects maze generation or placement.
