.DEFAULT_GOAL := all

CC ?= cc
CFLAGS ?= -O2
STRICT = -std=c11 -Wall -Wextra -Wpedantic -Werror -UNDEBUG
SAN_FLAGS ?= -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer

define test_native
	@set -e; temp=$$(mktemp -d); trap 'rm -rf "$$temp"' EXIT HUP INT TERM; \
		for name in pcm_ring library_index mp3_stream; do \
			$(CC) $(CPPFLAGS) $(STRICT) $(1) src/$$name.c tests/test_$$name.c $(LDFLAGS) -o "$$temp/test_native"; \
			"$$temp/test_native"; \
		done; \
		$(CC) $(CPPFLAGS) $(STRICT) $(1) tests/test_probe_tone.c $(LDFLAGS) -o "$$temp/test_native"; \
		"$$temp/test_native"
endef

.PHONY: test asan
test: test-player
	sh tests/test_audit.sh
	$(call test_native,$(CFLAGS))

asan:
	$(call test_native,$(SAN_FLAGS))
	@set -e; temp=$$(mktemp -d); trap 'rm -rf "$$temp"' EXIT HUP INT TERM; \
		$(CC) $(CPPFLAGS) $(STRICT) $(SAN_FLAGS) $(PLAYER_SOURCES) $(LDFLAGS) -o "$$temp/player"; \
		python3 tests/test_player.py "$$temp/player"

PLAYER_SOURCES = src/player_main.c src/wav_render.c src/pcm_ring.c src/mp3_stream.c src/library_index.c
PLAYER_HEADERS = src/wav_render.h src/pcm_ring.h src/mp3_stream.h src/library_index.h third_party/minimp3/minimp3.h
PLAYER = build/orbismusic

.PHONY: all player test-player
all: player
player: $(PLAYER)
$(PLAYER): $(PLAYER_SOURCES) $(PLAYER_HEADERS) Makefile
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(STRICT) $(CFLAGS) $(PLAYER_SOURCES) $(LDFLAGS) -o "$@"

test-player: $(PLAYER)
	python3 tests/test_player.py "$(PLAYER)"
