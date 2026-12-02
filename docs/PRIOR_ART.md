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

## Spotless: what transfers, and what does not

The [Spotless project README at ba6981d](https://github.com/abhi245y/spotless/blob/ba6981d10c39f86c4c9e10eab8be67aa923587ae/README.md)
describes an integration with the existing PS5 Spotify app, not an independent
Spotify decoder. At an architectural level, it adapts the app's local web
frontend, then uses ordinary Spotify sign-in and the console's native player.
The PS5 player already owns audio mixing and system music controls. Spotless
therefore does not demonstrate that a separate PS5 or PS4 daemon can open an
audio port, and its sign-in flow does not change Spotify account entitlements.

Its reusable engineering ideas are compatibility checks against a known
version and source hash, a refusal to operate when the expected input does
not match, a verified backup and independent rollback, checksums on generated
artifacts, and separate host/release tests. These are delivery and safety
patterns, not code or Sony/Spotify integration mechanisms to port.

[PlayStation's supported PS4 flow](https://www.playstation.com/en-us/support/subscriptions/spotify-on-playstation/)
already documents Spotify under the PS4 system's music controls for compatible
games, with normal account linking. That is evidence about the native player,
not an SDK capability available to this project. A supported third-party
Spotify controller is a different product: Spotify's
[start/resume endpoint](https://developer.spotify.com/documentation/web-api/reference/start-a-users-playback)
requires Premium for the listener, and
[Development Mode](https://developer.spotify.com/documentation/web-api/concepts/quota-modes)
separately requires Premium for the app owner and allowlists up to five users.
That API controls Spotify playback; it does not open a PS4 sink for local PCM.

Decision: keep orbisMusic a PS4 local-files player candidate. Keep the
[daemon audio outcome](../m0/RESULTS.md) separate from the native Spotify
experience, and validate a conventional app route only through supported
audio and lifecycle interfaces. Do not copy GPL code or infer PS4 support
from the PS5 frontend, version, or media service.

For the supported native PS4 path and a no-change firmware 9.00 observation
check, see [Native Spotify decision](NATIVE_SPOTIFY_PS4.md).
