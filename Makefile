CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic -g
CPPFLAGS = -Iinclude -I$(BPLUS_DIR)
SDL_CPPFLAGS = $(shell pkg-config --cflags sdl2 2>/dev/null)
BPLUS_DIR = third_party/bplus
BUILD_DIR = build
SANITIZER_FLAGS = -fsanitize=address,undefined -fno-omit-frame-pointer

# Compila todos os modulos existentes, nao apenas o executavel smoke.
SRC_FILES = $(wildcard src/*.c)
SRC_OBJECTS = $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SRC_FILES))

TEST_BINS = $(BUILD_DIR)/test-bplus-s02 \
            $(BUILD_DIR)/test-mock-source \
            $(BUILD_DIR)/test-cache-source \
            $(BUILD_DIR)/test-filters

# B2 pode ser integrado sem quebrar o build anterior a sua chegada.
ifneq ($(wildcard tests/test_playback.c),)
TEST_BINS += $(BUILD_DIR)/test-playback
endif

.PHONY: all test debug clean

all: $(BUILD_DIR)/ed2-smoke $(SRC_OBJECTS)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/ed2-smoke: tools/build_smoke.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -Iinclude -I$(BPLUS_DIR) -o $@ $<

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

$(BUILD_DIR)/player_app.o: src/player_app.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(SDL_CPPFLAGS) -c $< -o $@

$(BUILD_DIR)/test-bplus-s02: docs/bplus_spike_teste.c $(BPLUS_DIR)/bmais.c $(BPLUS_DIR)/pilha.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $(BPLUS_DIR)/bmais.c $(BPLUS_DIR)/pilha.c $<

$(BUILD_DIR)/test-mock-source: tests/test_mock_source.c src/mock_source.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ src/mock_source.c $<

$(BUILD_DIR)/test-cache-source: tests/test_cache_source.c src/frame_cache.c src/mock_source.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ src/frame_cache.c src/mock_source.c $<

$(BUILD_DIR)/test-filters: tests/test_filters.c src/filters.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ src/filters.c $< -lm

$(BUILD_DIR)/test-playback: tests/test_playback.c src/playback.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ src/playback.c $<

test: $(TEST_BINS)
	@set -e; \
	tmp=$$(mktemp -d); trap 'rm -rf "$$tmp"' EXIT; \
	(cd "$$tmp" && "$(CURDIR)/$(BUILD_DIR)/test-bplus-s02"); \
	"$(BUILD_DIR)/test-mock-source"; \
	"$(BUILD_DIR)/test-cache-source"; \
	"$(BUILD_DIR)/test-filters"; \
	if [ -x "$(BUILD_DIR)/test-playback" ]; then "$(BUILD_DIR)/test-playback"; fi
	CC="$(CC)" CFLAGS="$(CFLAGS)" BPLUS_FLAGS="$(CFLAGS)" bash tests/run_data_pipeline.sh

debug:
	$(MAKE) clean
	$(MAKE) CFLAGS="$(CFLAGS) $(SANITIZER_FLAGS)" all test

clean:
	rm -rf $(BUILD_DIR)
