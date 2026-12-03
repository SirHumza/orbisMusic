# orbisMusic

Explore supported Spotify playback control on jailbroken PS4 using the native
Spotify app and documented Spotify authorization. The project will not patch
Spotify or bypass Sony account linking.

## Scope and status

The [product scope](Prompt.md) and [milestone plan](plan.md) are canonical. The
first milestone is a product gate: reproduce a concrete native PS4 failure,
then prove a supported API/control path remedies it. Device visibility or an
already-working stock app alone does not qualify.

Sony documents official PS4 Spotify playback, Quick Menu controls, and Spotify
Connect from a phone. [Spotless](https://github.com/abhi245y/spotless) is PS5
prior art whose cached-frontend patch and account-linking bypass are expressly
out of scope. See [research notes](research.md)
for the archived local-audio research and current evidence limits.

## Development

This checkout is in scope and feasibility work. There is no supported PS4
controller command yet. The [offline M0 diagnostic](tools/README.md) validates
sanitized evidence without authenticating or contacting Spotify. Run its host
checks with `make test`. Current support research and blockers are in
[PROGRESS.md](PROGRESS.md). Follow the gates in [plan.md](plan.md) before adding
runtime code.

## License

Not chosen yet. Treat as all rights reserved until a license is added.
