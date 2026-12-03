# Progress

Updated: 2026-12-03

## M0 — supported Spotify feasibility

**Status: blocked on owner-authorized evidence.** Desk research does not identify a
current native PS4 failure that a separate, documented API control could fix.
No account was signed in, linked, unlinked, or modified; no console or Spotify API
was accessed.

### Current official support boundary

- Spotify's PS4 help page lists sign-in with Spotify credentials, phone-based
  Spotify Connect, and a pairing PIN. Logging in links Spotify to PSN. It says
  Spotify can continue while playing and documents Quick Menu skip, play/pause,
  volume, and phone Connect controls. The app already covers ordinary playback.
- Sony's current update notes list PS4 system software 14.02. Sony also warns
  generally that some applications/content may require a system update. Neither
  Sony nor Spotify's public PS4 Spotify instructions specify a minimum firmware
  or confirm operation on firmware 9.00. Treat 9.00 as **unknown**, not supported
  and not proven broken. Do not update the console as a diagnostic step.
- Spotify's troubleshooting article recommends checking app/system updates,
  network access, free space, and same-Wi-Fi setup for Connect. These are
  candidate causes to record during an owner-run observation, not fixes tested
  here.
- Spotify's status page showed **All Systems Operational** on the check date,
  but its displayed components are generic and it does not report PS4 Spotify
  separately. PlayStation's status page rendered only a JavaScript shell in the
  research client, so PSN service status could not be independently read.

### Concrete reports, with limits

Spotify-hosted Community posts contain historical reports of PS4 Spotify
failure modes, but they are user reports rather than current compatibility or
incident confirmation:

- A PS4 user reported losing Spotify authentication after an app update and
  receiving a PSN connection error, while phone Connect could still control the
  console. A commenter said a firmware update resolved their case. This suggests
  the native UI/PSN auth path and Connect path can fail independently.
- A PS4 user on system software 6.20 and Spotify 2.07 reported playback pausing
  one second after starting in a game; Spotify staff later said the team had
  fixed it and advised using the latest app. This is a historical regression,
  not evidence of a current defect.
- An older report on system software 4.06 / Spotify 2.03 described DNS failure
  after using another network app and a frozen Now Playing screen. It is not a
  current firmware test.

Sources: [Spotify on PlayStation](https://support.spotify.com/us/article/spotify-on-playstation/),
[Spotify troubleshooting on PlayStation](https://community.spotify.com/forum/en/kb/articles/833-how-to-troubleshoot-spotify-on-playstation),
[Sony PS4 system software updates](https://www.playstation.com/en-gb/support/hardware/ps4/system-software-info/),
[Sony update guidance](https://www.playstation.com/en-gb/support/hardware/ps4/system-software/),
[Spotify Status](https://spotify.statuspage.io/),
[PlayStation Service Status](https://status.playstation.com/),
[historical PSN-auth report](https://community.spotify.com/forum/en/discussion/4383602/ps4-spotify-integration-lost-cant-get-it-back),
[historical playback-pause report](https://community.spotify.com/forum/en/discussion/4668657/music-on-playstation-keeps-pausing), and
[historical PS4 UI/network report](https://community.spotify.com/forum/en/discussion/1503194/a-few-ongoing-bugs-with-ps4-spotify-app).

### Decision and next evidence

A request to sign in without linking PSN conflicts with Spotify's documented PS4
flow; no bypass is in scope. An already-working PS4 app, Connect discovery, or
an API-visible device is baseline evidence only. Continue only if an owner
reproduces a distinct failure on the existing installation and a documented,
authorized API action demonstrably remedies that failure. Otherwise stop without
a standalone controller.

### Host diagnostic

The offline M0 tool and 12 unit tests are implemented. `make test` runs only the
credential-free host checks. CI is configured for macOS; it cannot establish
native app, firmware, network-service, or API behavior.
