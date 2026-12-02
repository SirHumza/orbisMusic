# Prior art: orbisMusic

Scope: locally owned music files on PS4. The PS5 projects below are quality and
architecture references, not software dependencies or evidence of PS4 audio.
No third-party source, assets or patches were copied.

| Primary source | Purpose and architecture | Idea worth carrying forward | License and portability boundary |
|---|---|---|---|
| [Spotless at ba6981d](https://github.com/abhi245y/spotless/tree/ba6981d10c39f86c4c9e10eab8be67aa923587ae) | PS5 payload verifies the native player's cached frontend and keeps a backup before altering it; the console's native player supplies audio. It ships a separate restore artifact and checksum manifest. | Preflight compatibility and hash checks; keep rollback independent; test release generation and compatibility; produce measurable logs. | GPL-3.0. No frontend or payload code reuse. Native app/cache paths, playback and integration are PS5-specific and out of scope. |
| [Spot5 at 2dc0c6c](https://github.com/abhi245y/spot5/tree/2dc0c6c174c4bf2bde38b37e0e291039fa9ae5cf) | Standalone PS5 player with its own UI, queue, playback backend and native audio output. Uses a pinned SDK and sound/resampler tests. | Decouple transport controls from the renderer. Exercise decode/resampling with host fixtures; pin SDK input and document artifacts. | GPL-3.0-or-later; no code/assets reuse. Its PS5 SDK, rendering, app lifecycle and Spotify protocol do not carry to PS4. |
| [librespot-ps5 at 480e140](https://github.com/stupiditytries/librespot-ps5/tree/480e1404fb2d133dd58ee62d4f35a7df5fbf9ef2) | PS5 receiver/player split, bounded PCM transport and explicit firmware compatibility. Includes ring/socket tests and scripted release builds. | Keep an audio-sink boundary separate from the decoder; test discontinuity, transport recovery and bounds. List tested firmware rather than implying universal support. | GPL-3.0-or-later for the project; some vendored librespot crates are MIT. No code reuse here. PS5 audio service integration and firmware-specific internals do not establish PS4 feasibility. |
| [OpenOrbis audio-wav sample at 0a1aaf9](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/tree/0a1aaf9dd4a92695538bdeb09fb056d06dd11725/samples/audio-wav) | User-facing PS4 app sample uses its toolchain's AudioOut API and application link group. | Conventional API baseline and test-tone behavior for an app-world feasibility spike. | [Toolchain license](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/0a1aaf9dd4a92695538bdeb09fb056d06dd11725/LICENSE); no source/assets copied. Sample uses app-world linkage and cannot establish background mixing or daemon feasibility. |
| [orbisRPC PS4 daemon](https://github.com/SirHumza/orbisRPC/blob/main/docs/DAEMON.md) | Bounded PS4 daemon publishes presence and owns Discord privacy rules. Its daemon toolchain path deliberately excludes application linkage. | Separate privacy ownership, no second network connection, host-test state transitions, and log installation failures by phase. | orbisRPC's licensing remains undecided according to its contributor notes; no source reuse. Its existing daemon link allowlist does not include AudioOut. |

The latest design decision is in [M0 results](../m0/RESULTS.md): SDK-supported
daemon audio is not established, so no claimed background player or pivot to a
PS5-only implementation.
