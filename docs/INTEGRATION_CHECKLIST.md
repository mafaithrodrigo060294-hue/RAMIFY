# RAMIFY Integration Checklist

## Member modules

- [ ] Faith: `maze_generation.c/.h` — shape masks, north/east Binary Tree, DSU connectors, event order, tree validation.
- [ ] April: `spawn_point.c/.h` — BFS, diameter endpoints, chest detour, enemy branch placement.
- [ ] Kellie: `fog_of_war.c/.h` — current visibility, permanent exploration, character radii, M toggle.
- [ ] Jhon Ray: `player_movement.c/.h` — WASD/arrows, wall validation, movement timing and interpolation.
- [ ] Cedrix: `level.c/.h` — new game, restart, new-level initialization, carving timeline, camera transitions.
- [ ] Jhylle: `ui.c/.h` — keyboard-only screens, HUD, save slots, menus and win/lose screens.

## Shared supporting modules

- `main.c`: raylib window and main loop only.
- `game.c`: coordinates the modules and game-state transitions.
- `enemy_ai.c`: chase/return state machine; non-blocking enemies.
- `save_system.c`: three save slots and highest-cleared progression.
- `audio.c` + `audio_config.h`: labelled, optional audio paths.
- `rendering.c`: maze, characters, orcs, chest, key and door rendering.
- `common.h`: single source of truth for shared types and constants.

## Important integration rules

- Shared files have no individual member label.
- Assigned member `.c` and `.h` files begin with their assigned member comment.
- Do not define `Game`, `Maze`, `Player` or `Enemy` again inside individual modules; include `common.h` instead.
- Logical grid coordinates control collision and BFS. Visual coordinates are for interpolation only.
- Enemy cells never become walls and never block BFS.
- Respawn preserves `player.has_key` and `fog.seen[][]` but resets player/enemy positions.
- New level resets key, chest, enemies, fog and current visibility; restores three hearts.
- A new seed is generated for every new level and restart.
- Only a successful exit with the key counts as a cleared level.
- The win screen waits for NEXT LEVEL confirmation.
- Audio paths may remain empty and must not be loaded when empty.

## Before classroom presentation

- [ ] Build using the exact raylib 6.2 package used by the group.
- [ ] Test all ten letter masks and several seeds per letter.
- [ ] Confirm tree validation succeeds: connected and `edges == valid_cells - 1`.
- [ ] Confirm the visible normal carve is under six seconds.
- [ ] Confirm `R` slow replay and `SPACE` skip.
- [ ] Test key-required exit, all three hearts, respawn, cooldown and retained fog/key.
- [ ] Test both characters' speeds and visibility radii.
- [ ] Test enemies begin chase at path distance 3 and return within seven cells of home.
- [ ] Test all three save slots, overwriting, loading and highest-progress preservation.
- [ ] Test new levels restore three hearts and clear fog/key state.
- [ ] Test keyboard-only menu navigation.
