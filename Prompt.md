# orbisMusic — product scope

## Purpose

Investigate whether Spotify's documented authorization and control flows can
fix a reproduced, user-relevant failure in the native PS4 Spotify experience.
A stock app that already works is only the baseline; see the canonical
[plan](plan.md) for the product gate.

## In scope

- Use Sony's supported PS4 Spotify setup and linking flow unchanged.
- Evaluate an optional controller using Spotify Authorization Code with PKCE
  and documented Web API endpoints. Require explicit Spotify user consent.
- Evaluate documented API control only as a candidate fix for a reproduced
  native-PS4 failure. Leave audio playback and mixing to Spotify.
- Keep any future orbisRPC metadata bridge optional and privacy-controlled by
  the publisher. It must not open another Discord connection.

## Out of scope

- Spotify cache/frontend patching, Sony account-linking bypass, private
  protocols, extracting tokens from the native app, or altering Sony/Spotify
  software.
- DRM circumvention, audio capture, decryption, re-streaming, or a replacement
  Spotify decoder/player.
- Handling Spotify passwords, embedding client secrets, or printing/storing
  credentials in source, logs, or test fixtures. Authorization tokens require
  an explicitly designed, user-controlled storage policy before implementation.
- PS5 support or claims that PS4 is an API-controllable Spotify Connect device
  without direct evidence.

Spotless is PS5 feasibility prior art, not a port target. It patches a cached
Spotify frontend to avoid Sony account linking; that behavior and its GPL-3.0
code are not to be reproduced or copied. Only non-product engineering ideas
such as version checks, rollback, and test discipline may inform this project.

## Platform constraints

- Target PS4 and GoldHEN. Do not mix daemon-world code with app-world libraries.
- Keep Spotify's own app responsible for authentication, streaming, DRM, and
  audio output. Any external control must use the documented Web API and an
  OAuth flow approved for a public client; no client secret in a console build.
- A host mock or API schema check is not evidence that the PS4 app is visible or
  controllable. Hardware observations require exact firmware/app context and
  must not expose account identifiers or authorization data.
- Missing Spotify, API access, or orbisRPC must fail closed with no credentials
  leaked and no attempt to bypass linking or device restrictions.

## Completion evidence

Do not claim product success from native playback, Connect discovery, API
device visibility, or controls alone. An explicitly authorized test must first
reproduce a concrete native-PS4 failure and then show a documented control path
fixing it without bypassing platform requirements. Report account tier, app
mode, device visibility, and failures without personal identifiers. See
[plan.md](plan.md) for gates and current status.
