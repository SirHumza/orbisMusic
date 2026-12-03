# orbisMusic — canonical milestone plan

This plan controls implementation order and acceptance. [Prompt.md](Prompt.md)
defines product scope. [roadmap.md](roadmap.md) is a compatibility link only.
The previous local-file research remains historical context, not an active
requirement.

## Current decision

**No Spotify controller implementation yet.** Spotless demonstrates a PS5
cached-frontend patch that permits Spotify sign-in without Sony account linking;
it is not a supported PS4 control route. Preserve Sony's official linking flow.
An already-working native app or API-visible device is baseline evidence only,
not product acceptance. A controller is justified only if it fixes a reproduced
native PS4 failure through a documented, authorized flow.

## M0 progress — 2026-12-03

No native PS4 failure has been reproduced, and no API remediation has been
demonstrated. M0 remains **blocked on owner-authorized evidence**; no standalone
controller is in scope. Official support confirms the existing PS4 app and
controls, but does not publish a minimum PS4 system-software version for Spotify
or a 9.00 compatibility statement. Research detail and the current service
check are in [PROGRESS.md](PROGRESS.md).

## M0 — supported API and device feasibility

- Run `python3 tools/spotify_m0.py --help` for the offline diagnostic and
  `make test` for its host checks. The tool consumes sanitized observations
  only; it never authenticates or contacts Spotify/PS4 and cannot establish a
  product pass.
- Check current official Spotify/Sony documentation for the native login,
  account-linking, device, and firmware support boundary. A reported failure
  must be specific and reproducible before proposing a fix.
- Confirm the current Spotify Authorization Code with PKCE flow for a public
  client. Do not use a client secret or collect a user's password.
- Define the user-consent and callback UX, including how PKCE state/verifier and
  refresh tokens would be stored and revoked. Do not implement token storage
  until the policy is reviewed and a console-appropriate secure option exists.
- Use only documented Web API endpoints. Verify whether an already-linked PS4
  appears in `GET /me/player/devices`; if present, record `is_restricted` and
  test only documented controls with explicit owner consent.
- Record the Spotify app quota mode, user Premium requirement, and API error
  behavior. Do not use personal credentials in automated tests or logs.
- Verify separately the official native-app baseline: Spotify app launches,
  the existing linked session works, PS4 Quick Menu controls appear, and phone
  Spotify Connect discovers/controls it. Do not relink, sign in, reset, update,
  or alter the installed app during observation.
- Reproduce a concrete user-relevant native PS4 failure. Compare the supported
  Web API action with that exact failure; do not infer a product from device
  visibility or working stock playback.

**Pass:** a native PS4 failure is reproducible and an explicitly consented,
documented Spotify API/control flow fixes it. Authorization uses a public-client
flow without an embedded secret; the PS4 is available and unrestricted; the
control actually remedies the failure.

**Fail or blocked:** no relevant failure is reproduced; the only failure is
Sony's account-linking requirement; PS4 is omitted or restricted; supported
authorization UX/token storage is not acceptable; or policy/quota gates prevent
the intended users. Record the limitation and stop implementation. Do not switch
to cache patching, private protocols, token extraction, or account-linking bypass.

Deliver `docs/M0.md` with source links, exact test context, result and whether
the evidence is desk research, host mock, or owner-run console observation.
Never represent a mock or documentation review as hardware evidence.

## M1 — minimal authorized fix (gated on M0 pass)

- Implement only the smallest documented control that M0 proved fixes the
  reproduced failure. Ordinary pause/next controls are not sufficient unless
  they address that failure. Respect API device restrictions and errors.
- Use PKCE and least-privilege scopes. Keep client IDs public; keep tokens out
  of logs, source control, crash output, and test fixtures. Provide user revoke
  and local sign-out behavior before persistence ships.
- Host tests use mocked OAuth/API responses, including denied consent, expiry,
  malformed responses, HTTP errors, rate limits and restricted devices.
- Acceptance: authorized owner-run PS4 playback control succeeds, revoke and
  sign-out remove local authorization state, and all failure cases remain
  credential-safe.

## M2 — PS4 usability and release (gated on M1)

- Document app registration, user allowlisting or quota requirements, setup,
  supported firmware, expected native PS4 linking, and troubleshooting.
- Validate supported controls across relevant firmware/app versions. Do not
  claim broad PS4 availability from one device or Spotify Connect visibility.
- No release until required Spotify app approval, policy review, and test-user
  distribution constraints are understood.

## Spotify platform constraints to recheck

As checked on 2026-12-03, Spotify documents PKCE for clients that cannot keep
a secret. Its device API
states that some models are omitted and `is_restricted=true` devices accept no
Web API commands. Start/Resume Playback requires the listener to have Premium.
Current Development Mode also requires Premium for the app owner and limits the
app to five authorized users; wider access requires Spotify approval. These are
gates, not implementation details to work around. Recheck official policy before
each release because it can change.

Primary sources: [Spotify PKCE flow](https://developer.spotify.com/documentation/web-api/tutorials/code-pkce-flow),
[available devices](https://developer.spotify.com/documentation/web-api/reference/get-a-users-available-devices),
[Start/Resume Playback](https://developer.spotify.com/documentation/web-api/reference/start-a-users-playback),
[quota modes](https://developer.spotify.com/documentation/web-api/concepts/quota-modes),
[Sony PS4 Spotify setup](https://www.playstation.com/en-us/support/subscriptions/spotify-on-playstation/),
[Spotless README](https://github.com/abhi245y/spotless), and
[Spotless development notes](https://github.com/abhi245y/spotless/blob/main/docs/DEVELOPMENT.md).
