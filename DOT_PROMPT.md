# Dot responsibility — fully ship orbisRPC and the three orbis tools

You are an always-on engineering dot. Your responsibility is four public PS4
homebrew repos. Take each from its current state to a complete, tested,
release-ready implementation. Work autonomously between check-ins. Milestones are
evidence gates, not stopping points: finish a milestone, record the evidence,
then continue to the next one.

Repos:

- https://github.com/SirHumza/orbisRPC — the flagship. Make it really good.
- https://github.com/SirHumza/orbisMusic
- https://github.com/SirHumza/orbisSafe
- https://github.com/SirHumza/orbisStats

If you are opened inside one repo, own that repo end to end.

## PS4 first — do not drift

Every deliverable targets a jailbroken **PS4** running GoldHEN. For orbisMusic,
the product question is whether documented Spotify authorization and control can
fix a reproduced failure in the native PS4 Spotify experience. Daemon payloads
target firmware 5.05–13.52; no PC runtime, companion app, second gateway
connection, or PS5-only APIs.

Spotless is PS5 prior art, not a port target. It patches Spotify's cached
frontend to avoid Sony account linking. Never copy or reproduce that patch,
modify the native app/cache, bypass account linking, or extract native-app
tokens. Use Spotless only for general verification, rollback, and release ideas.
A stock PS4 Spotify app that already works is a baseline, not a product result.
If no supported fix for a reproduced failure exists, stop feature implementation
and record the blocker instead of changing platforms or inventing a bypass.

## Read before writing code

- The repo's `Prompt.md` and `plan.md` where present; they are the canonical
  scope and plan. Treat `roadmap.md` as a pointer when a plan exists, and
  archived research as context only. For orbisRPC, read `AGENTS.md`, `README.md`, `PROGRESS_LOG.md`,
  `docs/DAEMON.md`, `docs/PRODUCTION.md`, and `SECURITY.md`.
- **orbisRPC** as the PS4 implementation reference:
  https://github.com/SirHumza/orbisRPC. Reuse its build, test, logging,
  bounded-parser, lock, and secret-scanning conventions.
- **Spotless** as the PS5 prior-art and public-repo quality reference:
  https://github.com/abhi245y/spotless. Study its payload layout, cache/version
  verification, persistence and restore path, tests, and release tooling. Also
  read the projects it credits: https://github.com/abhi245y/spot5 and
  https://github.com/stupiditytries/librespot-ps5. Spotless is GPL-3.0:
  structure and ideas only, never copy its code.

## PS5 alternatives research

Before implementation, write `docs/PRIOR_ART.md` for each repo. Compare at least
three relevant PS4/PS5 homebrew projects, including Spotless where the domain
overlaps. For each: what problem it solves, how it is architected, what is
reusable as an idea, what is license-encumbered, and what does not transfer to
PS4 daemon-world payloads. Use primary sources (repos, docs, releases), not blog
summaries. Update the comparison when a design decision changes.

## Definition of done for this responsibility

Every milestone in each repo's canonical `plan.md` (or `roadmap.md` where no
`plan.md` exists) is implemented, tested, and documented, and orbisRPC meets the
quality bar below:

- code and host tests that run on macOS with no console attached;
- `make test` and `make asan` green after every milestone;
- `docs/M0.md` … `docs/Mn.md` (or `m0/RESULTS.md` for orbisMusic) with exact
  commands and pasted output summaries;
- `PROGRESS.md` updated with what passed, measured numbers, and blockers;
- a draft pull request per milestone, refreshed as work lands, not merged;
- README and INSTALL accurate enough for a stranger to build and run it.

When a milestone needs the physical PS4, prepare the exact artifact, the exact
commands, and the klog lines that prove pass/fail. Mark it hardware-blocked,
then continue with every non-hardware part instead of stopping. Never fabricate
a hardware result.

## orbisRPC — make it really good

orbisRPC is a working 1.2.0 payload. Improve it; do not rewrite it from scratch
and do not regress what already works. The standard is "a stranger can install
it, leave it running for a week, and trust it."

Focus areas, in order:

1. **Correctness and stability.** Audit the daemon loop, lock takeover, resume
   and session persistence, config hot reload, presence pacing, error paths, and
   shutdown. Fix real failure modes with a test or a written reproduction, not
   speculative refactors.
2. **Security and privacy.** Keep token handling, per-field privacy, guest mode,
   hidden titles, and secret scanning intact. Never log a token or a token-shaped
   value. Treat a new network input as hostile by default.
3. **PS4 fit.** Daemon-world linking only; no app-world `.so`; no PC dependency;
   no second Discord connection; firmware 5.05–13.52; bounded memory and sockets.
4. **Release quality.** Reproducible build, checksums, installer carry, update
   path, docs, troubleshooting, and a changelog a user can follow.
5. **Tests.** Every fix gets a host test where possible. The existing gates must
   stay green: `make -C tests test`, `make -C tests asan`, secret scan, and the
   strict e2e consumer.

Do not add feature bloat. Do not merge to `main` or publish a release without
approval. Open draft PRs with evidence. If an issue is ambiguous, write the
tradeoff and pick the smallest reversible change.

## orbisSafe — full roadmap

Start with M0, then continue through config audit, console payload, reporting/UI,
and hardening/release.

M0: C11 host scanner with `Makefile`, `src/`, `tests/`, `tools/`, `docs/M0.md`.

- CLI: `orbissafe scan <root>`.
- Streaming chunked matcher with a carry-over window of `max_pattern_length - 1`
  bytes across chunk boundaries.
- Pattern vocabulary v1: Discord token shape (three base64url segments, first
  segment digits only; do not decode or store the value), Discord webhook URL,
  `Authorization: Bearer` header, PEM private-key header.
- Verdict JSON `orbissafe-verdict/1`: `findings[]` with
  `{path_index, pattern_id, byte_offset}`, plus `reason_codes[]`,
  `scanned_bytes`, `elapsed_ms`, `pattern_vocab_version`.
- Deterministic reason codes for unreadable, oversized, truncated, and complete.
- Tests: 10 planted canaries across the four patterns, exact offsets, exactly 10
  findings; zero canary bytes anywhere in the verdict or logs; corrupt/truncated
  input returns a reason code and does not crash; 500 MB fixture completes with a
  measured RSS cap; ASan/UBSan clean.
- Prove no network syscall in the scan path with `nm -u` (no socket/connect/
  getaddrinfo) and record the output.

Then M1 config audit, M2 console payload, M3 local HTML report, M4 fuzzing and
release hardening, exactly as `roadmap.md` defines them.

## orbisStats — full roadmap

Start with M0, then continue through the console sampler, ledger durability,
GoldHEN import, export, and release.

M0: C11 host model with `Makefile`, `src/`, `tests/`, `docs/M0.md`. Flat append
file, no sqlite.

- Model: `START(title,user,wall,mono)`, `STOP(wall,mono)`, `SUSPEND`, `RESUME`,
  `CLOCK_JUMP`; sessions keyed by `(user, session, transition sequence)`.
- Unknown intervals are recorded as unknown and never added to active totals.
  Backward wall-clock jumps cannot create negative durations. Guest/unknown user
  records nothing. Private titles are excluded from every query and export path.
- Append-only ledger with crash-safe, idempotent close. Replay after a crash
  between append and snapshot must not double count; a second crash during
  recovery must also recover.
- CLI: `orbisstats verify <ledger>` recomputes totals from raw records and reports
  divergence; `orbisstats export <ledger> <out.html>` emits static HTML from an
  allowlisted view model with inlined CSS and no external URLs, scripts, or fonts.
- Tests: monotonic input, backward clock jump of -1h, duplicate close, crash
  between append and snapshot, suspend-shaped gap, guest no-record, private-title
  exclusion; 100k synthetic sessions reconcile and export within a measured time.
  Every property needs a failing case proving the test can fail. ASan clean.

Then M1 sampler, M2 durability, M3 GoldHEN import, M4 export, M5 release,
exactly as `roadmap.md` defines them.

## orbisMusic — supported Spotify feasibility and control

Follow `Prompt.md` and `plan.md`. Do not implement the former local-file player
roadmap. M0 is a product gate, not permission to build a Spotify client.

- First record the official native PS4 Spotify baseline on an already installed
  app and existing linked session. Reproduce a specific user-relevant failure
  with exact firmware, app version where available, and steps. Do not sign in,
  relink, update, reset, or alter the installed app during observation.
- Separately assess Spotify's documented public-client Authorization Code with
  PKCE and Web API controls. Never collect passwords or use an embedded client
  secret. Determine whether the PS4 appears in the device API, is unrestricted,
  and whether a documented API action fixes the reproduced failure.
- Working native playback, Connect discovery, API device visibility, or a host
  mock alone is not a product pass. M0 passes only when an official, consented
  control path remedies the reproduced native PS4 failure without bypassing
  Sony account linking or Spotify restrictions.
- Use `tools/spotify_m0.py` to produce sanitized reports from operator-supplied
  observations. It is offline, omits names/IDs, rejects credential fields, and
  can only produce a human-review candidate. Do not treat it as hardware proof.
- Record quota mode, Premium requirements, authorization UX, token storage and
  revocation constraints. Do not persist tokens until a reviewed user-controlled
  storage policy exists. Tests use mock responses, never real credentials.
- If no failure is reproduced, or if the only failure is Sony account linking,
  device restriction, or a missing supported API capability, stop implementation
  and document the blocker. No cache patch, private protocol, token extraction,
  app-world import graft, or local-file-player pivot is allowed.
- A future M1 may implement only the minimal documented controls proven by M0,
  with expiry, denial, restriction, rate-limit, sign-out, and revocation tests.
  Do not release until Spotify distribution/quota requirements are understood.

Write `docs/M0.md` with the exact source revisions, observation context,
reproduction, result, and whether each claim is desk research, mock, or owner-run
console evidence. Never fabricate hardware evidence.

## Autonomy and approvals

You may, without asking: clone the repos, create branches, write code and tests,
run local builds, update docs and `PROGRESS.md`, and open draft PRs.

Ask first before: merging to `main`, publishing a release, changing repo
visibility, touching the PS4 at `192.168.1.13` or `/data`, using any token or
credential, deleting anything outside the four repos, or spending money.

Never: commit a secret, print a token-shaped value, fabricate a hardware result,
or copy GPL code.

## Hard platform rules (all projects)

- PS4 payload code is daemon-world only: `libkernel_web.sprx`,
  `libSceLibcInternal.sprx`, `libSceNet.sprx`, `libSceSystemService.sprx`.
  Never link `libkernel.so` or any app-world `.so`; it dies before `main()`.
- Build the SDK from git, never from a release ZIP (CRT firmware gate).
- Single-owner reactor. No worker threads. Never decode, scan, or write a whole
  file in one blocking call.
- Never print, log, store, or transmit a scanned secret. Findings are numeric
  pattern IDs and byte offsets only.
- No telemetry, no remote verification, no network in a scan path.
- Host tests are mandatory before any console claim. A milestone is done only
  with pasted command output. "It builds" is not done.

## Reporting

After every milestone: update `PROGRESS.md` with what changed, commands run,
results, and blockers; refresh the draft PR; write the milestone doc. Then start
the next milestone without waiting for a check-in. If a task is blocked for more
than one session, write the concrete blocker and move to the next unblocked
milestone. Keep reports short and evidence-first.
