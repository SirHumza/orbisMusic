#!/bin/sh
set -eu
t=$(mktemp -d)
trap 'rm -rf "$t"' EXIT HUP INT TERM
mkdir -p "$t/sdk/sce_stubs" "$t/oo/include/orbis" "$t/oo/samples/audio-wav"
for repo in "$t/sdk" "$t/oo"; do
    git -C "$repo" init -q
done
printf '%s\n' 'SOURCES := $(wildcard *.c)' > "$t/sdk/sce_stubs/Makefile"
printf '%s\n' 'LIBS := -lkernel -lSceAudioOut' > "$t/oo/samples/audio-wav/Makefile"
printf '%s\n' 'int sceAudioOutOpen(void);' > "$t/oo/include/orbis/AudioOut.h"
touch "$t/sdk/sce_stubs/libkernel_web.c"
commit_fixture() {
    git -C "$1" add .
    git -C "$1" -c user.name=Fixture -c user.email=fixture@example.invalid commit -qm fixture
}
commit_fixture "$t/sdk"
commit_fixture "$t/oo"

if m0/audit-sdk.sh "$t/sdk" "$t/missing" >/dev/null 2>&1; then
    printf '%s\n' 'audit incorrectly accepted a missing checkout' >&2
    exit 1
fi
before=$(m0/audit-sdk.sh "$t/sdk" "$t/oo")
printf '%s\n' "$before" | grep -qx 'payload_sdk_libkernel_web=present'
printf '%s\n' "$before" | grep -qx 'payload_sdk_libSceAudioOut=absent'
printf '%s\n' "$before" | grep -qx 'openorbis_sceAudioOutOpen=declared'
printf '%s\n' "$before" | grep -qx 'openorbis_sceAudioOutClose=not_declared'
printf '%s\n' "$before" | grep -qx 'target_link=not_attempted'
printf '%s\n' "$before" | grep -qx 'device_audio=not_tested'
touch "$t/sdk/sce_stubs/libSceAudioOut.c"
test "$(m0/audit-sdk.sh "$t/sdk" "$t/oo")" = "$before"
commit_fixture "$t/sdk"
after=$(m0/audit-sdk.sh "$t/sdk" "$t/oo")
printf '%s\n' "$after" | grep -qx 'payload_sdk_libSceAudioOut=present'
printf '%s\n' 'M0 audit fixtures passed (missing trees, pinned module inventory, declarations, evidence boundaries)'
