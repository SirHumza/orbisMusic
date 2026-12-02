# orbisMusic — build brief

## Mission
Background music on a jailbroken PS4 that keeps playing while a game runs, and
publishes the current track to Discord presence through orbisRPC instead of
opening a second gateway connection.

## Non-goals
- Not a music *store* or a streaming client. No accounts, no DRM, no catalogue.
- Not a media-server browser. Local files only; optionally an HTTP source the user
  configures themselves.
- Not a replacement for the system music player on unmodified consoles.
- No lyric fetching, no artwork scraping, no telemetry.

## Why this exists
PS4's built-in USB music player is limited and dies on some titles. A homebrew
daemon that decodes locally and mixes alongside game audio solves a real gap, and
orbisRPC already solves the hard part of presence.

## Constraints
- Daemon-world linking only (`libkernel_web`, `libSceLibcInternal`, `libSceNet`,
  `libSceSystemService`). Audio output module availability in daemon world is the
  first thing to prove — see `research.md` §2. If audio is app-world only, this
  project becomes a plugin/PKG app and the plan changes.
- Single-owner reactor, no worker threads. Decode must be chunked and interruptible
  by the reactor loop, never a blocking decode of a whole file.
- Never restart after a system-wide fault. A failed track is a skipped track.
- Presence goes through orbisRPC's local interface. Do not open a second Discord
  connection and do not require the user's token.
- Guest profile plays nothing and publishes nothing.

## Deliverables
1. `decoder` — chunked MP3 (minimp3) and FLAC (dr_flac) with a fixed PCM ring
   buffer. OGG/Vorbis (stb_vorbis) only if the ring buffer survives its pull API.
2. `mixer` — formats to the console output rate, applies a configured gain, and
   holds a hard ceiling so game audio is never clipped by the music.
3. `library` — bounded index of `/data/music` (path, duration, title tag, mtime).
   No recursive symlink following, no more than N entries.
4. `presence bridge` — sends `{playing, title, artist, elapsed}` to orbisRPC; the
   publisher decides fields. Music presence must degrade to nothing when orbisRPC
   is absent.
5. Controls: next/prev/pause/volume via a local HTTP or FTP-adjacent control
   surface, plus optional gamepad shortcut if a safe hook exists.

## Acceptance criteria
- Plays a 3-minute MP3 end to end with no dropout under a running retail title.
- CPU and memory measured, not estimated; reported per track length.
- Corrupt file skips with a reason code and playback continues with the next track.
- Removing orbisRPC leaves playback unaffected and presence clean.
- Elapsed time in presence matches the audible position within 2 seconds.

## Definition of done
Measured on console, output pasted: track played, CPU/RSS sampled, presence tile
observed. "It builds" is not done.
