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
test:
	sh tests/test_audit.sh
	$(call test_native,$(CFLAGS))

asan:
	$(call test_native,$(SAN_FLAGS))
