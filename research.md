# Archived research: local-file audio concept

This file preserves the original local-file music-player research. Local-file
decoding and daemon audio are no longer the product scope; see [Prompt.md](Prompt.md)
and [plan.md](plan.md) for the current Spotify-control scope. Treat all claims
below as historical hypotheses or platform constraints, not authorization to build a
local player or pivot to Spotify cache modification.

---

# Original local-audio research notes

Status: desk research plus inference from orbisRPC's proven constraints. Hardware
measurements are missing. Tags: `[fact]`, `[evidence]`, `[open]`, `[risk]`.

## 1. What is already proven on this platform
- `[fact]` orbisRPC runs a daemon-world payload on GoldHEN, FW 5.05–13.52, linking
  `libkernel_web.sprx`, `libSceLibcInternal.sprx`, `libSceNet.sprx` and
  `libSceSystemService.sprx` for foreground detection.
- `[fact]` Foreground title detection through `libSceSystemService` is what makes
  "music keeps playing while a game runs" observable: the daemon already knows the
  foreground app without hooking it.
- `[fact]` SDK must come from git, never the release ZIP (CRT firmware gate).
- `[fact]` Linking an app-world `.so` kills the payload before `main()` with no log.
- `[risk]` That same rule probably excludes the app-world audio output module. If
  `libSceAudioOut` is only exported to app world, a daemon-world music player is
  structurally impossible and the design must move to a PKG app + plugin bridge.

## 2. Audio output — the decisive unknown
- `[open]` Which audio sysmodules are reachable from a daemon-world ELF, and whether
  output mixes with game audio or takes exclusive ownership of the sink.
- `[open]` Whether opening the audio sink from a daemon steals focus or suspends the
  foreground title. Must be tested before any decoder work.
- `[open]` Sample-rate/format negotiation. Assume 48 kHz stereo 16-bit and treat any
  other configured rate as a resample case, not a supported native case.
- Decision gate: one throwaway test payload that opens the sink and plays a sine
  tone under a running retail title. Pass = continue as daemon; fail = pivot to
  plugin/PKG architecture. Nothing else gets built first.

## 3. Decoding
- `[fact]` minimp3 is a single-header MP3 decoder, public domain, no allocation
  beyond caller buffers — fits the single-owner reactor model.
- `[fact]` dr_flac and stb_vorbis are both single-header and permissively licensed.
- `[risk]` stb_vorbis is pull-based and allocates internally per stream; it needs an
  explicit allocation cap or it can fragment a long-running daemon.
- `[open]` Whether the CRC/bit-exactness of minimp3 output differs enough from a
  reference decoder to be audible on console output. Unlikely; measure once.
- `[risk]` Decoding inside the reactor loop must be time-sliced. A 10 ms audio
  budget per iteration is the working assumption; a 3-minute track must never be
  decoded in one call.

## 4. Buffering and glitch budget
- `[risk]` Underrun is the whole user-visible quality of this project. Ring buffer
  sized in milliseconds, not bytes. Target at least 200 ms of slack.
- `[open]` Whether console audio submission tolerates late buffers or hard-glitches.
  Determines whether the buffer can be small or must be generous.
- `[risk]` Game load spikes will starve the refill path. A skipped refill must
  produce a silence pad, not a crash and not a desync of the elapsed timer.

## 5. Library and metadata
- `[fact]` `/data` and `/user/data` are writable from the daemon; `/data/payloads`
  is the autorun path (per orbisRPC notes, autorun is not recommended on test builds).
- `[open]` ID3v2 parsing cost on a 5,000-file library. Bound the tag read to the
  first 64 KB per file; do not seek the whole file for art.
- `[risk]` Long paths and non-ASCII filenames. The orbisRPC codebase already had to
  stay conservative on string handling; reuse its bounded string helpers.

## 6. Presence integration
- `[evidence]` orbisRPC owns the Discord connection, token hygiene and privacy
  rules (guest profile, per-field disclosure, hide-wins precedence).
- `[fact]` Sending a track title to a publisher means the title can be visible to
  other Discord users. That is a privacy decision the publisher must own, not the
  music player.
- Decision: orbisMusic sends structured fields and never decides visibility. Local
  playback must work with zero presence infrastructure present.
