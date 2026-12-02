# Ordinary PS4 application AudioOut probe

This is an isolated source experiment for a conventional OpenOrbis app, not a
daemon payload or released package. It generates an original quiet 500 Hz
stereo tone (12,032 frames at 48 kHz), requests an app audio port, submits
bounded buffers, and closes what it opened. It does not inspect or modify
games or other applications and does not access any files or network.

## Compile evidence

[OpenOrbis source 0a1aaf9](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/tree/0a1aaf9dd4a92695538bdeb09fb056d06dd11725),
Clang and LLD 19.1.7, Linux x86_64:

```sh
make -C m0/app_probe object OO_PS4_TOOLCHAIN="$OPENORBIS_SRC" ORBIS_CLANG="$CLANG"
file m0/app_probe/build/orbis-audio-probe.o
llvm-nm -u m0/app_probe/build/orbis-audio-probe.o
make -C m0/app_probe elf OO_PS4_TOOLCHAIN="$OPENORBIS_SRC" ORBIS_LD="$LLD"
```

```text
ELF 64-bit LSB relocatable, x86-64, version 1 (FreeBSD), not stripped
U printf
U sceAudioOutClose
U sceAudioOutInit
U sceAudioOutOpen
U sceAudioOutOutput
U sceUserServiceGetInitialUser
U sceUserServiceInitialize
U sceUserServiceTerminate
ld.lld: error: cannot open …/lib/crt1.o: No such file or directory
ld.lld: error: unable to find library -lc
ld.lld: error: unable to find library -lkernel
ld.lld: error: unable to find library -lSceAudioOut
ld.lld: error: unable to find library -lSceUserService
```

The OpenOrbis Git checkout contains only the placeholder in `lib/`. The
upstream-built app-world sysroot is the missing prerequisite. No stubs were
invented, no package or launchable artifact built, and no console accessed.

## Host regression and remaining gate

The repository's `make test` and `ASAN_OPTIONS=detect_leaks=0 make asan` both
reported `App probe tone passed (12032 PCM frames, stereo and gain envelope)`.
That test covers PCM generation, not user lookup, audio output, audibility,
cleanup on hardware, or mixing/focus behavior.

For a future supported foreground-app test on authorized hardware, the
app's logs should show successful init, port open, no `output_error`,
successful close, and `submitted_frames=12032 outcome=0`. A listener must
confirm the tone is audible. Those values do not prove that audio can coexist
with a retail title. Compatibility with background operation remains a
separate gate and is not claimed here.
