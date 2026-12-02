CC ?= cc
CFLAGS ?= -O2
STRICT = -std=c11 -Wall -Wextra -Wpedantic -Werror -UNDEBUG
SAN_FLAGS ?= -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer

.PHONY: test asan
test:
	sh tests/test_audit.sh
	@set -e; temp=$$(mktemp -d); trap 'rm -rf "$$temp"' EXIT HUP INT TERM; \
		$(CC) $(CPPFLAGS) $(CFLAGS) $(STRICT) src/pcm_ring.c tests/test_pcm_ring.c $(LDFLAGS) -o "$$temp/test_pcm"; \
		"$$temp/test_pcm"

asan:
	@set -e; temp=$$(mktemp -d); trap 'rm -rf "$$temp"' EXIT HUP INT TERM; \
		$(CC) $(CPPFLAGS) $(STRICT) $(SAN_FLAGS) src/pcm_ring.c tests/test_pcm_ring.c $(LDFLAGS) -o "$$temp/test_pcm"; \
		"$$temp/test_pcm"
