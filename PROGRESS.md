# Progress

- **M0 desk work verified:** source audit and fixture tests pass on Linux.
- **M0 target gate open:** stock daemon SDK lacks an AudioOut stub; app-world
  evidence is not runtime proof. No target artifact, probe or device access.
- **Next:** establish a supported daemon audio interface or evaluate the normal
  PS4 app fallback, then verify coexistence on an authorized PS4 before M1.
- Evidence: [M0 results](m0/RESULTS.md) and [prior art](docs/PRIOR_ART.md).

- **Portable preparation verified:** a no-allocation stereo PCM ring has 100,000
  reference-model transitions and ASan/UBSan coverage on Linux. No decoder or
  device sink is integrated; this is not an M1 acceptance result.
  See [PCM evidence](docs/PCM_CORE.md).
- **Portable library preparation verified:** a bounded local MP3 index passed
  synthetic tag and unsafe-entry fixtures plus a 1,000-file scan under
  ASan/UBSan on Linux. Controls, real library timing, duration and playback are
  unverified. See [library evidence](docs/LIBRARY_INDEX.md).
- **Portable MP3 preparation verified:** a pinned CC0 decoder adapter
  incrementally decoded synthetic mono/stereo MP3 on Linux. Read limits, audio
  equality across short reads, corruption and I/O failure passed host checks.
  See [MP3 evidence](docs/MP3_STREAM.md). No realtime or console claim.
- **App AudioOut probe compiled:** Clang 19.1.7 produced a FreeBSD x86-64
  relocatable object against the exact OpenOrbis headers, and host tone tests
  passed. The reference source checkout lacks the app CRT and import libraries;
  LLD did not link. No device or background result.
  See [app probe evidence](m0/app_probe/README.md).
- **Working host preview:** the integrated `orbismusic` CLI lists local MP3
  libraries and streams MP3 through the PCM ring to a machine-verified WAV.
  Gain, bounded conversion, no-overwrite publication, and malformed input
  were verified through CLI tests. See [host evidence](docs/HOST_PLAYER.md).
  PS4 and native Spotify behavior remain separate and unverified.
