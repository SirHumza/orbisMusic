# orbisMusic

Background music on a jailbroken PS4 that keeps playing while a game runs, with
track metadata bridged to [orbisRPC](https://github.com/SirHumza/orbisRPC)
instead of opening a second Discord gateway.

**Status:** design stage. M0 is the audio-feasibility gate. If daemon-world audio
output is not reachable, the project pivots to a plugin/PKG architecture before
any decoder work.

- [Build brief](Prompt.md)
- [Research notes](research.md)
- [Roadmap](roadmap.md)
- [Dot agent prompt](DOT_PROMPT.md)

Reference implementation: [orbisRPC](https://github.com/SirHumza/orbisRPC).

## License

Not chosen yet. Treat as all rights reserved until a license is added.

## Development status

This repo does not yet ship a player or a PS4 binary. See the [M0 evidence and
fallback decision](m0/RESULTS.md) and [prior-art review](docs/PRIOR_ART.md).
Run `make test` on a host to verify the SDK audit logic; this does not test
console audio. No console deployment has been performed.

The separate portable PCM ring is host-tested only. See
[PCM evidence](docs/PCM_CORE.md) for what it does and what remains.

The separate [portable library index](docs/LIBRARY_INDEX.md) is also host-only.
It is not a PS4 music library or application yet.

The separate [MP3 stream adapter](docs/MP3_STREAM.md) incrementally decodes
host fixtures. It does not provide playback or verify the console audio sink.
