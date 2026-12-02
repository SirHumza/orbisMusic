ORBIS_CLANG ?= clang
ORBIS_LD ?= ld.lld
OO_PS4_TOOLCHAIN ?=
OUT ?= build
TARGET = $(OUT)/orbis-audio-probe

.PHONY: object elf check-root
object: $(TARGET).o
elf: $(TARGET).elf

check-root:
	@test -r "$(OO_PS4_TOOLCHAIN)/include/orbis/AudioOut.h" || { \
		echo "Set OO_PS4_TOOLCHAIN to the OpenOrbis source or built application SDK root." >&2; exit 1; }

$(TARGET).o: main.c tone.h | check-root
	@mkdir -p "$(OUT)"
	$(ORBIS_CLANG) --target=x86_64-pc-freebsd12-elf -ffreestanding -fPIC -funwind-tables \
		-std=c11 -Wall -Wextra -Werror -O2 -isysroot "$(OO_PS4_TOOLCHAIN)" \
		-isystem "$(OO_PS4_TOOLCHAIN)/include" -c main.c -o "$@"

$(TARGET).elf: $(TARGET).o
	$(ORBIS_LD) -m elf_x86_64 -pie --script "$(OO_PS4_TOOLCHAIN)/link.x" --eh-frame-hdr \
		-L"$(OO_PS4_TOOLCHAIN)/lib" "$(OO_PS4_TOOLCHAIN)/lib/crt1.o" \
		"$<" -lc -lkernel -lSceAudioOut -lSceUserService -o "$@"
