# NES Games

A small build platform for independently developed NES games. Each game lives in
its own folder and is built into a separate `.nes` ROM. The registry-driven
GitHub Actions workflow is designed so new games can be added without changing
the shared build pipeline.

## Current target

- **Pac-Man** — first game to implement.
- Future games (for example Tetris) can be registered independently.

## Repository layout

```
games/
  registry.yml
  pacman/
    game.yml
    src/main.c
platform/
Makefile
.github/workflows/build-games.yml
```

## Build locally

Install cc65, then run:

```sh
make list
make build GAME=pacman
```

The ROM is written to `build/pacman.nes`.

## Add another game

1. Create `games/<game-id>/game.yml` and its source directory.
2. Add the game ID to `games/registry.yml`.
3. Push. GitHub Actions builds each registered game as its own artifact.

The first Pac-Man source currently acts only as a toolchain/linker smoke test.
The playable maze, pellets, movement, ghost AI, graphics and audio are the
next implementation milestone. A successful ROM build does not yet mean the
game is complete.
