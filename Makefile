CC65 ?= cl65
AR65 ?= ar65
GAME ?=
REGISTRY := games/registry.yml
BUILD_DIR := build
NES_LIB := $(BUILD_DIR)/nes.lib

.PHONY: list build clean check-game

list:
	@sed -n 's/^  - //p' $(REGISTRY)

check-game:
	@test -n "$(GAME)" || (echo "Usage: make build GAME=<game-id>"; exit 2)
	@test -f "games/$(GAME)/game.yml" || (echo "Unknown game: $(GAME)"; exit 2)
	@test -f "games/$(GAME)/src/main.c" || (echo "Missing entry point for $(GAME)"; exit 2)

$(NES_LIB):
	@mkdir -p $(BUILD_DIR)
	cp /usr/share/cc65/lib/nes.lib $(NES_LIB)
	cp /usr/share/cc65/lib/nes.o $(BUILD_DIR)/nes.o
	$(AR65) d $(NES_LIB) neschar.o

build: check-game $(NES_LIB)
	@mkdir -p $(BUILD_DIR)
	$(CC65) -t nes --lib-path $(BUILD_DIR) -Oirs -o $(BUILD_DIR)/$(GAME).nes games/$(GAME)/src/main.c
	@echo "Built $(BUILD_DIR)/$(GAME).nes"

clean:
	rm -rf $(BUILD_DIR)
