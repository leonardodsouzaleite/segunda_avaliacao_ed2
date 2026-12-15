CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic -g
BPLUS_DIR = third_party/bplus
BUILD_DIR = build

.PHONY: all test debug clean

all: $(BUILD_DIR)/ed2-smoke

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/ed2-smoke: tools/build_smoke.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $<

$(BUILD_DIR)/test-bplus-s02: docs/bplus_spike_teste.c $(BPLUS_DIR)/bmais.c $(BPLUS_DIR)/pilha.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(BPLUS_DIR) -o $@ $(BPLUS_DIR)/bmais.c $(BPLUS_DIR)/pilha.c docs/bplus_spike_teste.c

test: $(BUILD_DIR)/test-bplus-s02
	@tmp=$$(mktemp -d); trap 'rm -rf "$$tmp"' EXIT; cd "$$tmp" && "$(CURDIR)/$(BUILD_DIR)/test-bplus-s02"

debug: | $(BUILD_DIR)
	$(CC) $(CFLAGS) -fsanitize=address,undefined -fno-omit-frame-pointer -I$(BPLUS_DIR) -o $(BUILD_DIR)/test-bplus-s02-debug $(BPLUS_DIR)/bmais.c $(BPLUS_DIR)/pilha.c docs/bplus_spike_teste.c
	@tmp=$$(mktemp -d); trap 'rm -rf "$$tmp"' EXIT; cd "$$tmp" && ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 "$(CURDIR)/$(BUILD_DIR)/test-bplus-s02-debug"

clean:
	rm -rf $(BUILD_DIR)
