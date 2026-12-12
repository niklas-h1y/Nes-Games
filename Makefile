CC65 ?= cl65
GAME ?=
REGISTRY := games/registry.yml
BUILD_DIR := build

.PHONY: list build clean check-game

list:
	@sed -n 's/^  - //p' $(REGISTRY)

check-game:
	@test -n "$(GAME)" || (echo "Usage: make build GAME=<game-id>"; exit 2)
	@test -f "games/$(GAME)/game.yml" || (echo "Unknown game: $(GAME)"; exit 2)
	@test -f "games/$(GAME)/src/main.c" || (echo "Missing entry point for $(GAME)"; exit 2)

build: check-game
	@mkdir -p $(BUILD_DIR)
	$(CC65) -t nes -Oirs -o $(BUILD_DIR)/$(GAME).nes games/$(GAME)/src/main.c
	@echo "Built $(BUILD_DIR)/$(GAME).nes"

clean:
	rm -rf $(BUILD_DIR)
