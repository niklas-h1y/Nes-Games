# Shared platform conventions

- Each game owns its code and assets under `games/<id>/`.
- Game IDs are lowercase, URL/path-safe identifiers.
- Every game provides `game.yml` and `src/main.c`.
- The shared Makefile owns the cc65 invocation and output naming.
- Keep gameplay rules inside each game's folder.
- Shared NES helpers can be added under `platform/` when multiple games need them.
- CI builds every registered game independently and uploads one ROM artifact
  per game.

The initial target is the cc65 NES target. Mapper-specific support should be
introduced explicitly as a platform change.
