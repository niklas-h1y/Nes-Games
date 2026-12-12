# Pac-Man (NES)

A first playable, homebrew Pac-Man-style maze game for the NES target.

## Controls

- D-pad: steer Pac-Man (turns are buffered until the next open tile).
- START: restart after being caught or clearing all pellets.

## Current gameplay

- Scroll-free maze with solid walls, corridors, pellets and a central ghost pen.
- Tile-based movement and wall collision.
- Four ghosts with different target selection: direct chase, look-ahead ambush, vector-style targeting, and a distance-based scatter/chase mode.
- Ghost collision ends the run; clearing the pellet field wins.
- Square-wave APU chirps on pellet pickup and capture.

## Build

From the repository root:

```sh
make build GAME=pacman
```

The ROM is written to `build/pacman.nes`. The GitHub Actions workflow builds every game listed in `games/registry.yml` and publishes each ROM as a workflow artifact.

## Notes

This is an original homebrew implementation inspired by the maze-chase genre, not a byte-for-byte reproduction of Namco's arcade code or graphics. It is an early playable milestone; scoring, frightened-mode power-pellet logic, attract mode, and full arcade-accurate pathfinding remain future improvements.
