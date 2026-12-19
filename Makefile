CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic -g
CPPFLAGS = -Iinclude -I$(BPLUS_DIR) $(shell pkg-config --cflags sdl2 2>/dev/null)
BPLUS_DIR = third_party/bplus
BUILD_DIR = build
SANITIZER_FLAGS = -fsanitize=address,undefined -fno-omit-frame-pointer

WIDTH ?= 64
HEIGHT ?= 48
FRAMES ?= 3
DATA ?= dados_reais/arquivo.dat
ROOT ?= dados_reais/raizABM.dat
OUTPUT ?= dados_reais/video_recuperado.yuv

SRC_FILES = $(wildcard src/*.c)
SRC_OBJECTS = $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SRC_FILES))

TEST_BINS = $(BUILD_DIR)/video-info \
            $(BUILD_DIR)/test-bplus-s02 \
            $(BUILD_DIR)/test-mock-source \
            $(BUILD_DIR)/test-cache-source \
            $(BUILD_DIR)/test-filters \
            $(BUILD_DIR)/test-hud-controls \
            $(BUILD_DIR)/test-yuv-source \
            $(BUILD_DIR)/test-source-compare

ifneq ($(wildcard tests/test_playback.c),)
TEST_BINS += $(BUILD_DIR)/test-playback
endif

.PHONY: all test test-video video-info extract-real debug clean player-demo player-bplus-demo

all: $(BUILD_DIR)/ed2-smoke $(SRC_OBJECTS) $(BUILD_DIR)/player-mock-demo \
	$(BUILD_DIR)/player-bplus-demo $(BUILD_DIR)/video-info

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/ed2-smoke: tools/build_smoke.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $<

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

$(BUILD_DIR)/video-info: tools/video_info.c $(BPLUS_DIR)/bmais.c $(BPLUS_DIR)/pilha.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ tools/video_info.c $(BPLUS_DIR)/bmais.c $(BPLUS_DIR)/pilha.c

$(BUILD_DIR)/extract: tools/extract.c $(BPLUS_DIR)/bmais.c $(BPLUS_DIR)/pilha.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ tools/extract.c $(BPLUS_DIR)/bmais.c $(BPLUS_DIR)/pilha.c

$(BUILD_DIR)/test-yuv-source: tests/test_yuv_source.c src/yuv_source.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ src/yuv_source.c tests/test_yuv_source.c

$(BUILD_DIR)/test-source-compare: tests/test_source_compare.c src/bplus_source.c src/yuv_source.c $(BPLUS_DIR)/bmais.c $(BPLUS_DIR)/pilha.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ src/bplus_source.c src/yuv_source.c $(BPLUS_DIR)/bmais.c $(BPLUS_DIR)/pilha.c tests/test_source_compare.c

$(BUILD_DIR)/test-bplus-s02: docs/bplus_spike_teste.c $(BPLUS_DIR)/bmais.c $(BPLUS_DIR)/pilha.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $(BPLUS_DIR)/bmais.c $(BPLUS_DIR)/pilha.c $<

$(BUILD_DIR)/test-mock-source: tests/test_mock_source.c src/mock_source.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ src/mock_source.c $<

$(BUILD_DIR)/test-cache-source: tests/test_cache_source.c src/frame_cache.c src/mock_source.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ src/frame_cache.c src/mock_source.c $<

$(BUILD_DIR)/test-filters: tests/test_filters.c src/filters.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ src/filters.c $< -lm

$(BUILD_DIR)/test-hud-controls: tests/test_hud_controls.c src/hud.c src/playback.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ src/hud.c src/playback.c $< $(shell pkg-config --libs sdl2)

$(BUILD_DIR)/test-playback: tests/test_playback.c src/playback.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ src/playback.c $<

$(BUILD_DIR)/player-mock-demo: tools/player_mock_demo.c $(BUILD_DIR)/player_app.o $(BUILD_DIR)/playback.o $(BUILD_DIR)/mock_source.o $(BUILD_DIR)/frame_cache.o $(BUILD_DIR)/hud.o $(BUILD_DIR)/filters.o | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ tools/player_mock_demo.c $(BUILD_DIR)/player_app.o $(BUILD_DIR)/playback.o $(BUILD_DIR)/mock_source.o $(BUILD_DIR)/frame_cache.o $(BUILD_DIR)/hud.o $(BUILD_DIR)/filters.o $(shell pkg-config --libs sdl2) -lm

$(BUILD_DIR)/player-bplus-demo: tools/player_bplus_demo.c $(BUILD_DIR)/player_app.o $(BUILD_DIR)/playback.o $(BUILD_DIR)/bplus_source.o $(BUILD_DIR)/yuv_source.o $(BUILD_DIR)/frame_cache.o $(BUILD_DIR)/hud.o $(BUILD_DIR)/filters.o $(BPLUS_DIR)/bmais.c $(BPLUS_DIR)/pilha.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ tools/player_bplus_demo.c $(BUILD_DIR)/player_app.o $(BUILD_DIR)/playback.o $(BUILD_DIR)/bplus_source.o $(BUILD_DIR)/yuv_source.o $(BUILD_DIR)/frame_cache.o $(BUILD_DIR)/hud.o $(BUILD_DIR)/filters.o $(BPLUS_DIR)/bmais.c $(BPLUS_DIR)/pilha.c $(shell pkg-config --libs sdl2) -lm

player-demo: $(BUILD_DIR)/player-mock-demo

player-bplus-demo: $(BUILD_DIR)/player-bplus-demo

extract-real: $(BUILD_DIR)/extract
	./$(BUILD_DIR)/extract "$(DATA)" "$(ROOT)" "$(WIDTH)" "$(HEIGHT)" "$(FRAMES)" "$(OUTPUT)"

video-info: $(BUILD_DIR)/video-info
	./$(BUILD_DIR)/video-info "$(DATA)" "$(ROOT)" "$(WIDTH)" "$(HEIGHT)"

test: $(TEST_BINS)
	@set -e; \
	tmp=$$(mktemp -d); trap 'rm -rf "$$tmp"' EXIT; \
	(cd "$$tmp" && "$(CURDIR)/$(BUILD_DIR)/test-bplus-s02"); \
	"$(BUILD_DIR)/test-mock-source"; \
	"$(BUILD_DIR)/test-cache-source"; \
	"$(BUILD_DIR)/test-filters"; \
	"$(BUILD_DIR)/test-hud-controls"; \
	"$(BUILD_DIR)/test-yuv-source"; \
	if [ -x "$(BUILD_DIR)/test-playback" ]; then "$(BUILD_DIR)/test-playback"; fi
	CFLAGS="$(CFLAGS)" BPLUS_FLAGS="$(CFLAGS)" bash tests/run_data_pipeline.sh
	@./$(BUILD_DIR)/test-source-compare "$(BUILD_DIR)/sample_tree.dat" "$(BUILD_DIR)/sample_root.dat" "$(BUILD_DIR)/sample_extracted.yuv" 64 48 3
	@./$(BUILD_DIR)/video-info "$(BUILD_DIR)/sample_tree.dat" "$(BUILD_DIR)/sample_root.dat" 64 48 | \
		grep -q '^Quantidade de frames: 3$$' && echo "PASS: video-info identificou 3 frames."
test-video:
	TEST_WIDTH="$(WIDTH)" TEST_HEIGHT="$(HEIGHT)" TEST_FRAMES="$(FRAMES)" \
		bash tests/run_data_pipeline.sh

debug:
	$(MAKE) clean
	$(MAKE) CFLAGS="$(CFLAGS) $(SANITIZER_FLAGS)" all test

clean:
	rm -rf $(BUILD_DIR)
