# Frigo Rush
#
#   make            compile le jeu (bureau)        -> build/frigo-rush
#   make run        compile et lance le jeu
#   make test       compile et lance les tests unitaires (sans raylib)
#   make web        compile la version navigateur  -> build/web/index.html
#   make serve      sert la version web sur http://localhost:8123 (PORT=... pour changer)
#   make shots      régénère les captures d'écran du README et l'aperçu de partage
#   make gif        enregistre la démo animée du README (nécessite Pillow)
#   make clean      supprime build/

CC       ?= cc
CSTD     := -std=c99
WARNINGS := -Wall -Wextra -Wpedantic -Wshadow
CFLAGS   ?= -O2
CPPFLAGS += -Isrc

BUILD    := build
TARGET   := $(BUILD)/frigo-rush

CORE_SRC := src/core/ring_queue.c src/core/priority_heap.c src/game/food.c src/game/game.c
APP_SRC  := $(wildcard src/app/*.c) src/main.c
HEADERS  := $(wildcard src/*/*.h)
TESTS    := test_ring_queue test_priority_heap test_game

# raylib (bureau) : trouvée avec pkg-config (brew install raylib / apt install libraylib-dev)
RAYLIB_CFLAGS = $(shell pkg-config --cflags raylib)
RAYLIB_LIBS   = $(shell pkg-config --libs raylib)
ifeq ($(shell uname -s),Darwin)
  PLATFORM_LIBS := -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
else
  PLATFORM_LIBS := -lGL -lm -lpthread -ldl -lrt -lX11
endif

# Les tests tournent avec les sanitizers pour détecter toute erreur mémoire.
SANITIZE ?= -fsanitize=address,undefined -fno-omit-frame-pointer

# raylib compilée pour le web (téléchargée dans deps/ au premier `make web`)
RAYLIB_TAG     ?= 6.2
RAYLIB_DIR     := deps/raylib
RAYLIB_WEB_LIB := $(RAYLIB_DIR)/src/libraylib.web.a
WEB_DIR        := $(BUILD)/web
PORT           ?= 8123

.PHONY: all run test web serve shots gif clean

all: $(TARGET)

$(TARGET): $(CORE_SRC) $(APP_SRC) $(HEADERS) | $(BUILD)
	$(CC) $(CSTD) $(WARNINGS) $(CFLAGS) $(CPPFLAGS) $(RAYLIB_CFLAGS) \
		$(CORE_SRC) $(APP_SRC) -o $@ $(RAYLIB_LIBS) $(PLATFORM_LIBS) -lm

run: $(TARGET)
	./$(TARGET)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_%: tests/test_%.c tests/test.h $(CORE_SRC) $(HEADERS) | $(BUILD)
	$(CC) $(CSTD) $(WARNINGS) -g $(SANITIZE) $(CPPFLAGS) -Itests $(CORE_SRC) $< -o $@ -lm

test: $(addprefix $(BUILD)/,$(TESTS))
	@status=0; for t in $(TESTS); do ./$(BUILD)/$$t || status=1; done; \
	if [ $$status -eq 0 ]; then echo "Tous les tests passent."; else echo "Des tests echouent."; fi; \
	exit $$status

$(RAYLIB_WEB_LIB):
	@if [ ! -d $(RAYLIB_DIR) ]; then \
		git clone --depth 1 --branch $(RAYLIB_TAG) https://github.com/raysan5/raylib.git $(RAYLIB_DIR); \
	fi
	$(MAKE) -C $(RAYLIB_DIR)/src PLATFORM=PLATFORM_WEB -B

web: $(RAYLIB_WEB_LIB) $(CORE_SRC) $(APP_SRC) $(HEADERS) web/shell.html
	mkdir -p $(WEB_DIR)
	emcc $(CSTD) $(WARNINGS) -Os $(CPPFLAGS) -I$(RAYLIB_DIR)/src -DPLATFORM_WEB \
		$(CORE_SRC) $(APP_SRC) $(RAYLIB_WEB_LIB) -o $(WEB_DIR)/index.html \
		-s USE_GLFW=3 -s ALLOW_MEMORY_GROWTH=1 -s EXPORTED_RUNTIME_METHODS=ccall \
		--preload-file assets --shell-file web/shell.html
	cp docs/preview.png $(WEB_DIR)/preview.png

serve: web
	@echo "Jeu disponible sur http://localhost:$(PORT)  (Ctrl+C pour arreter)"
	@python3 -m http.server $(PORT) --bind 127.0.0.1 --directory $(WEB_DIR)

shots: $(TARGET)
	mkdir -p docs
	for s in menu play xray help over settings tutorial1; do (cd docs && ../$(TARGET) --shot $$s.png --scene $$s) || exit 1; done
	cd docs && ../$(TARGET) --shot preview.png --scene menu --window 1200x630

gif: $(TARGET)
	rm -rf $(BUILD)/gif && mkdir -p $(BUILD)/gif
	./$(TARGET) --record $(BUILD)/gif --frames 150 --fps 15 --seconds 12
	python3 tools/make_gif.py $(BUILD)/gif docs/demo.gif --width 800 --fps 15

clean:
	rm -rf $(BUILD)
