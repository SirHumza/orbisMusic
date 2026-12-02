# M0: PS4 audio feasibility

**Status: desk gate investigated; daemon target and console acceptance blocked.**
The supported daemon link route has no AudioOut stub at the inspected revision.
OpenOrbis declares AudioOut and shows a normal application using it. That is
evidence of an app route and a stock SDK gap, **not** proof the module is
inaccessible to every daemon on every firmware.

## Evidence

Snapshots checked: [PS4 Payload SDK 908baf5](https://github.com/ps4-payload-dev/sdk/tree/908baf5b1ac3b48bac0bebf213753d65e25e3c77)
and [OpenOrbis 0a1aaf9](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/tree/0a1aaf9dd4a92695538bdeb09fb056d06dd11725).
The [SDK stub build](https://github.com/ps4-payload-dev/sdk/blob/908baf5b1ac3b48bac0bebf213753d65e25e3c77/sce_stubs/Makefile)
generates link artifacts from the checked-in stubs. The
[orbisRPC build](https://github.com/SirHumza/orbisRPC/blob/main/scripts/build_sdk.sh)
uses the SDK compiler; its installer Makefile separately uses OpenOrbis.

| Module / route | Evidence | Conclusion |
|---|---|---|
| `libkernel_web`, `libSceLibcInternal`, `libSceNet`, `libSceSystemService` | Each has a source stub in the Payload SDK. | The known daemon link group has source support. |
| `libSceAudioOut` via stock Payload SDK | No AudioOut source stub. | No stock static-import path; do not graft application stubs into the daemon build. |
| `libSceAudioOut` via OpenOrbis | AudioOut header declares init/open/output/close; WAV sample links AudioOut with app-world kernel and UserService. | Evidence for conventional app audio only. |
| Mix, focus, cleanup, 48 kHz stereo S16 | No console exercise. | Unknown. |

Commands and output on the Linux x86_64 host:

```text
$ make test
sh tests/test_audit.sh
M0 audit fixtures passed (missing trees, pinned module inventory, declarations, evidence boundaries)
$ make asan
ASan not applicable: M0 is a shell-only source audit; no native project code is built.
$ ./m0/audit-sdk.sh "$PS4_SDK_SRC" "$OPENORBIS_SRC"
payload_sdk_revision=908baf5b1ac3b48bac0bebf213753d65e25e3c77
openorbis_revision=0a1aaf9dd4a92695538bdeb09fb056d06dd11725
payload_sdk_libkernel_web=present
payload_sdk_libSceLibcInternal=present
payload_sdk_libSceNet=present
payload_sdk_libSceSystemService=present
payload_sdk_libSceAudioOut=absent
payload_sdk_stub_rule=SOURCES  := $(wildcard *.c)
openorbis_audio_sample_imports=LIBS        := -lc -lkernel -lc++ -lSceAudioOut -lSceUserService
openorbis_sceAudioOutInit=declared
openorbis_sceAudioOutOpen=declared
openorbis_sceAudioOutOutput=declared
openorbis_sceAudioOutClose=declared
target_link=not_attempted
device_audio=not_tested
```

### Recheck at orbisRPC's actual CI pin

[orbisRPC CI](https://github.com/SirHumza/orbisRPC/blob/main/.github/workflows/ci.yml)
selects [Payload SDK 573b4a0](https://github.com/ps4-payload-dev/sdk/tree/573b4a0d0d5fa8695cfeee5f5e2f0447c550035d).
The same audit on a detached worktree at that exact commit reports the same
module inventory and stock stub rule:

```text
$ git -C "$PS4_SDK_SRC" worktree add --detach "$PS4_SDK_PIN" 573b4a0
$ ./m0/audit-sdk.sh "$PS4_SDK_PIN" "$OPENORBIS_SRC"
payload_sdk_revision=573b4a0d0d5fa8695cfeee5f5e2f0447c550035d
payload_sdk_libkernel_web=present
payload_sdk_libSceLibcInternal=present
payload_sdk_libSceNet=present
payload_sdk_libSceSystemService=present
payload_sdk_libSceAudioOut=absent
payload_sdk_stub_rule=SOURCES  := $(wildcard *.c)
target_link=not_attempted
device_audio=not_tested
```

OpenOrbis output was identical to the first run and is omitted here.

The initial SDK inventory ran before LLVM cross-tools were configured.
`make -C "$PS4_SDK_SRC/sce_stubs" -n` emitted
`make: --bindir: No such file or directory`. That is a missing toolchain, not
a target linker diagnostic. No daemon ELF was produced or run. A subsequent [app-world experiment](app_probe/README.md)
compiled an object with Clang 19.1.7, but could not link without OpenOrbis
application CRT and import libraries. That result does not alter this gate. The audit never
runs SDK commands; it reads committed Git blobs at HEAD, ignoring dirty files.
The commands use POSIX shell and Git; only Linux was exercised.

## Hardware gate and fallback

Consider the daemon route only when a supported SDK audio import and acceptable
link dependencies are documented. Then a disposable authorized test should log
format, open/output/close status and number of submitted frames, without touching
save data. Pass requires a short tone audible alongside an already running title,
no focus theft or suspend, and successful output/cleanup. An accepted port with
inaudible output, focus loss or a crash is not a pass. No probe, run command,
or logs are represented as available today.

Fallback to investigate: an OpenOrbis PKG audio app using its normal AudioOut
path. Keep decoding, PCM buffering and controls independent of the platform
adapter. Only add an integration if a supported non-invasive lifecycle API can
prove background coexistence. If a normal app suspends while a game runs and
no such integration is available, label it a foreground player; do not market
it as background audio. Keep optional presence local and opt-in through
orbisRPC; a missing publisher must not interfere with playback. This gate
precedes M1; the later milestones remain unverified.
