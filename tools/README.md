# Spotify M0 diagnostic

`spotify_m0.py` creates a sanitized, offline evidence summary for M0. It does
not authenticate, call Spotify, contact the PS4, or prove that operator-entered
observations are true.

## Run

```sh
python3 tools/spotify_m0.py --help
python3 -m unittest discover -s tests -p 'test_spotify_m0.py'
```

To assess a sanitized response from Spotify's documented
`GET /me/player/devices` endpoint without saving it:

```sh
python3 tools/spotify_m0.py --devices-json - --firmware 9.00 \
  --failure-code playback_stops_in_game --failure-reproduced \
  --in-game stops --pkce-authorized --owner-consent \
  --api-fix-result fixes_failure --quota-mode development \
  --developer-premium yes --listener-premium yes < devices.json
```

`devices.json` must contain only the device endpoint's JSON response, never HTTP
headers, OAuth data, profile data, or credentials. The tool rejects common
credential fields and emits no device names or IDs. If a custom device name
prevents automatic matching, `--ps4-index N` selects a row privately, but the
result remains unverified and requires human review. No name match does not prove
the PS4 is absent; Spotify documents that some device models may not be listed.

The report can only return `candidate_requires_human_review`, never a product
pass. M0 still requires a reproduced native PS4 failure and independent evidence
that a documented, authorized control fixes it. An account-linking failure is
out of scope and cannot pass this gate. Do not include account names, device
names, IDs, or authorization values in issue reports.
