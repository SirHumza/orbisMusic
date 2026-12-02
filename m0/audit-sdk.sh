#!/bin/sh
# Read-only inspection of the selected source trees. Never executes SDK code.
set -eu
if [ "$#" -ne 2 ]; then
    printf 'usage: %s <ps4-payload-sdk-git-tree> <openorbis-git-tree>\n' "$0" >&2
    exit 64
fi
sdk=$1
oo=$2
sdk_rev=$(git -C "$sdk" rev-parse --verify "HEAD^{commit}" 2>/dev/null) ||
    { printf '%s\n' 'error: invalid payload SDK git checkout' >&2; exit 65; }
oo_rev=$(git -C "$oo" rev-parse --verify "HEAD^{commit}" 2>/dev/null) ||
    { printf '%s\n' 'error: invalid OpenOrbis git checkout' >&2; exit 65; }
has_path() { git -C "$1" cat-file -e "$2:$3" 2>/dev/null; }
read_path() { git -C "$1" show "$2:$3"; }

if ! has_path "$sdk" "$sdk_rev" sce_stubs/Makefile ||
   ! has_path "$oo" "$oo_rev" include/orbis/AudioOut.h ||
   ! has_path "$oo" "$oo_rev" samples/audio-wav/Makefile; then
    printf '%s\n' 'error: expected SDK files not in selected git revisions' >&2
    exit 65
fi

printf 'payload_sdk_revision=%s\n' "$sdk_rev"
printf 'openorbis_revision=%s\n' "$oo_rev"

# The normal SDK build links an output stub for each C source here. A missing
# AudioOut stub is evidence about that SDK build, not the console runtime.
for module in libkernel_web libSceLibcInternal libSceNet libSceSystemService libSceAudioOut; do
    if has_path "$sdk" "$sdk_rev" "sce_stubs/$module.c"; then
        printf 'payload_sdk_%s=present\n' "$module"
    else
        printf 'payload_sdk_%s=absent\n' "$module"
    fi
done
printf 'payload_sdk_stub_rule='
read_path "$sdk" "$sdk_rev" sce_stubs/Makefile | grep -E '^[[:space:]]*SOURCES[[:space:]]*:='
printf 'openorbis_audio_sample_imports='
read_path "$oo" "$oo_rev" samples/audio-wav/Makefile | grep -E '^[[:space:]]*LIBS[[:space:]]*:='
for symbol in sceAudioOutInit sceAudioOutOpen sceAudioOutOutput sceAudioOutClose; do
    if read_path "$oo" "$oo_rev" include/orbis/AudioOut.h | grep -Eq "[[:space:]]${symbol}[(]"; then
        printf 'openorbis_%s=declared\n' "$symbol"
    else
        printf 'openorbis_%s=not_declared\n' "$symbol"
    fi
done
printf '%s\n' 'target_link=not_attempted' 'device_audio=not_tested'
