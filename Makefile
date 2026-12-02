.PHONY: test asan
test:
	sh tests/test_audit.sh

asan:
	@echo "ASan not applicable: M0 is a shell-only source audit; no native project code is built."
