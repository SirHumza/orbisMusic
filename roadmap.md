# orbisMusic — roadmap

Sequenced so the cheapest fatal risk is retired first. If §2 of `research.md` fails,
M1 and later are rewritten, not patched.

## M0 — Audio feasibility gate (throwaway code, deleted after)
- Minimal daemon-world payload: open the audio sink, play a sine tone, log the
  negotiated format, launch a retail title while it plays.
- Record: does it mix, does it steal focus, does the title suspend, what format.
- Exit: a written answer with klog output. Pass → continue. Fail → stop and write
  the plugin/PKG architecture instead.

## M1 — Chunked decode + ring buffer
- minimp3 path only. Fixed-size PCM ring, 10 ms decode slices, silence-pad on
  underrun.
- Exit: 3-minute MP3 plays gapless on console, underrun count zero, RSS flat,
  CPU per track length measured and reported.

## M2 — Controls and library
- Bounded index of `/data/music` with 64 KB tag read cap. next/prev/pause/volume.
- Exit: 1,000-file library indexes within a stated time; corrupt file skips with a
  reason code; playback continues.

## M3 — Presence bridge
- Send `{playing, title, artist, elapsed}` to orbisRPC; render nothing when it is
  absent. Elapsed matches audible position within 2 s.
- Exit: presence tile observed; orbisRPC removed → playback identical, no errors.

## M4 — Optional formats
- FLAC via dr_flac. Vorbis only if the allocation cap test passes.
- Exit: same glitch budget as MP3, allocation ceiling enforced.

## M5 — Release hygiene
- Firmware matrix (5.05 / 9.00 / 13.52 where reachable), install/uninstall residue
  check, README states the mixing caveat and the privacy consequence of exposing
  track titles.

## Cut list if schedule slips
Vorbis, gamepad shortcuts, artwork in presence, playlist shuffle. Keep: MP3,
controls, ring buffer, presence degradation.
