# Native Spotify on PS4: decision and observation matrix

**Use native Spotify first when the app is already installed and linked.**
[Sony's setup and playback guide](https://www.playstation.com/en-us/support/subscriptions/spotify-on-playstation/)
documents account linking, the PS4 Quick Menu music controls for compatible
games, and phone control through
[Spotify Connect](https://support.spotify.com/us/article/spotify-connect/).
That is the lowest-maintenance route when it already works. Neither source
verifies first-time setup without PlayStation account linking or functionality
on an old firmware such as 9.00. Do not treat discovery, an already-linked
session, or a single successful game as proof of general support.

| Goal | Use | Boundary |
|---|---|---|
| Play Spotify alongside supported PS4 games | Installed, linked native app; use Quick Menu for console controls or official Connect on the same network. | Native app, account state, app version and game compatibility matter. |
| First-time setup without PSN/account linking on 9.00 | No verified supported route in these sources. | Do not bypass linking or solicit, use, or log credentials. |
| Build a supported Spotify controller | Treat visibility and control as separate capabilities. | [Get Available Devices](https://developer.spotify.com/documentation/web-api/reference/get-a-users-available-devices) can omit models; `is_restricted` means Web API commands are not accepted. Seeing the PS4 in the phone app does not prove it appears in the API, exposes a PS4-specific device type, or permits commands. [Start/Resume Playback](https://developer.spotify.com/documentation/web-api/reference/start-a-users-playback) requires listener Premium. [Development Mode](https://developer.spotify.com/documentation/web-api/concepts/quota-modes) separately requires owner Premium and allows up to five allowlisted users. |
| Play personal local files from USB | Use the built-in [PS4 USB Music Player](https://manuals.playstation.net/document/en/ps4/music/usbmusic.html). | Sony documents background MP3, FLAC and AAC playback plus Quick Menu controls. No new decoder is needed for this use. |
| Improve local-file playback beyond the USB baseline | Continue orbisMusic only where it can demonstrate a specific improvement. | Candidates: a verified library on internal storage, improved reliability on named titles with a reproducible baseline, or opt-in presence. These are not verified; the [PS4 local-audio gate](../m0/RESULTS.md) is open. |

## Optional owner-run observations on firmware 9.00 (not performed)

Only use an already installed native app, existing sessions, and a game the
owner is comfortable launching. No sign-in, downloads, relinking, resets,
updates, or changes to the installed app. Do not enter or share credentials.
If any mandatory setup, link, sign-in or update prompt appears, stop at it.

1. Open the installed app as-is. Record **blocked at launch** if it cannot
   reach the player, with a generic reason such as update or linking required.
2. On the existing phone session and same local network, open the Spotify
   Connect picker and check whether the console appears. If it appears but
   does not receive playable audio, record **discovered only**. If it does
   not appear, record **not discovered**, not that Connect never works on PS4.
3. Start a track only through the already-working native app or its existing
   Connect session. If audible outside a game, record **plays**. Begin or
   return to a game, then check whether the same music continues and both
   game and music are audible. Record **mixes** only if observed, noting the
   tested game if useful.
4. While the title remains active, hold the PS button and use the Quick Menu
   music controls if shown. Observe pause/resume, next track, and whether music
   stays in the game through the transition. A menu entry alone is not a pass.
   Record failures separately, e.g. pause works but next fails.
5. Record firmware, app version only if already visible, and the outcomes
   above. No device ID, account name, link code, screenshot with account data,
   or implied test across other game/app versions.

## Product threshold

Compare against both native players before building a replacement. Normal
Spotify playback and basic USB background audio already have supported routes.
Keep local files separate from Spotify and do not claim a native-player gap
without repeatable evidence of it.

## What transfers from Spotless

[Spotless on PS5](https://github.com/abhi245y/spotless/blob/ba6981d10c39f86c4c9e10eab8be67aa923587ae/README.md)
uses ordinary Spotify sign-in and the console's native Spotify audio path
after its PS5-specific frontend integration. System music controls and mixing
come from that native path, not a standalone decoder or portable daemon.
Only transfer the engineering practices: verify exact versions and known
hashes, fail closed on unknown versions, provide independent rollback,
and publish checked build artifacts with compatibility evidence. Do not
transfer its frontend changes, licensed code, or any account-linking behavior.
