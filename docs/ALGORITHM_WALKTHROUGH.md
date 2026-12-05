# RAMIFY Algorithm Walkthrough

This guide is intended for group review and the project defense. The visible Binary Tree construction is the central algorithm; BFS and DSU are supporting algorithms, not replacements for Binary Tree.

## 1. Level-to-shape selection

- Levels 1–10 map to `H E L L O W O R L D`.
- Each letter uses a 5×7 bitmap expanded to 10 columns by 7 rows per bitmap cell, producing a 50-column by 49-row bounding box.
- Each bitmap stroke is at least 7 cells thick in the vertical direction and 10 cells thick in the horizontal direction.
- Level 11 onward uses a square 40×40 valid-cell mask.
- Cell pixel size is calculated separately for every generated level and remains square.

## 2. Binary Tree carving (Faith)

For every valid cell in row-major order:

1. Check whether its north neighbour is valid.
2. Check whether its east neighbour is valid.
3. If both exist, choose one with a 50/50 random choice.
4. If only one exists, choose that neighbour.
5. If neither exists, this cell is a root for this local tree component.
6. Remove the selected shared wall and record the chosen neighbour as the binary parent.

The north/east direction is acyclic because every selected edge moves strictly north or east. On an irregular letter mask, not every region is guaranteed to belong to one component; the binary-tree pass can therefore produce a forest.

## 3. Component joining with DSU (Faith's supporting step)

1. Initialize a Disjoint Set Union structure for every valid cell.
2. Union the cell pairs already connected by Binary Tree edges.
3. Build a list of adjacent valid-cell pairs whose wall is still closed.
4. Shuffle that list using the level seed.
5. For each candidate, open it only if its cells belong to different DSU components.
6. Stop once there is one component.

Each accepted connector reduces the component count by exactly one. Therefore, exactly `component_count - 1` connectors are added. Since a connector is never added within one component, no cycle is introduced. The final connected graph has `N - 1` edges for `N` valid cells and is a tree.

The carving event list keeps Binary Tree visits first and connector edges second. Cyan connector marks distinguish the extra joins from original Binary Tree choices during the animation.

## 4. BFS placement (April)

The maze is treated as an unweighted graph:

- each valid cell is a vertex;
- each open passage is an edge;
- every edge has movement cost one cell.

Two BFS traversals find a diameter of the connected tree:

1. Start at any valid cell and find a farthest cell A.
2. Start BFS at A and find a farthest cell B.
3. Place the player at A and the exit at B.
4. Follow BFS parent pointers to mark the unique A-to-B path.

The chest candidate score is `distance(A,C) + distance(C,B)`. A candidate in a branch of height h away from the diameter adds a `2h` key detour. Candidates outside the main path therefore receive priority. If no off-path cell exists, the algorithm falls back to the best available non-endpoint cell.

Enemies prefer valid cells outside the main path, away from the player spawn, exit and chest. They are hazards, not walls, so enemy occupancy never changes maze connectivity.

## 5. Enemy pathfinding (shared supporting module)

- Idle enemies begin chasing when BFS path distance to the player is at most 3.
- Chasing enemies follow the unique BFS route toward the player.
- Their distance from their original spawn is measured with BFS and is capped at 7 cells.
- When the next step would exceed the cap, the enemy returns home along the unique route.
- Enemies do not block the player's movement.

## 6. Fog of war (Kellie)

For each valid cell `(r,c)`, calculate:

`dr = r - player_r`

`dc = c - player_c`

The cell is currently visible when:

`dr*dr + dc*dc <= radius*radius`

Lancelot uses radius 6; the Archivist uses radius 4. `visible[][]` is recalculated on player movement. `seen[][]` is permanent during the current level and is reset only when a new level is initialized. The `M` key toggles fog rendering without deleting exploration history.

This intentionally matches the approved distance-only specification: it does not perform line-of-sight checks against walls.

## 7. Player movement (Jhon Ray)

- Arrow keys and WASD select one of four directions.
- The movement module checks the wall and valid destination before beginning a step.
- Logical coordinates update at the destination cell centre.
- Sprite position is interpolated using elapsed frame time, making movement smooth at different frame rates.
- New direction input is read every frame and applied at the next safe cell centre so the visual path never cuts diagonally through a wall.
- Lancelot moves at 6 cells/second; the Archivist moves at 9 cells/second.

## 8. Level management (Cedrix)

- New game begins at level 1.
- Restart generates a new seed for the same level and restores three hearts.
- Level completion updates the highest-cleared value, zooms out, shows YOU WON and waits for `ENTER` on NEXT LEVEL.
- Advancing increments the level and initializes a new maze, positions, key, enemies, visibility, camera and animation.
- Every new level restores three hearts.

## 9. Save system

Three text save slots store:

- highest cleared level;
- selected character.

They do not store an unfinished maze, current coordinates, enemies, health, key state or fog. Loading a slot starts at `highest_cleared + 1` with a fresh maze. Saving takes the maximum of the old and current highest-cleared levels, so an older session cannot reduce progress.

## 10. Defense presentation suggestion

During the defense, explain the sequence in this order:

1. Show the empty letter-shaped cell mask.
2. Explain the two Binary Tree choices (north/east).
3. Let the audience see the first few cells carved slowly.
4. Show the remainder complete quickly.
5. Point out the cyan connector edges and explain that they join forest components without cycles.
6. State the validation condition: all valid cells are connected and the final edge count is `N - 1`.
7. Press `R` during play to replay the process slowly.
8. Explain BFS after the generation stage: it finds the tree diameter and supports the chest detour and enemy routes.
