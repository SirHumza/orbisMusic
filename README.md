# orbisMusic

orbisMusic is developing local music playback for PS4. The **working host
preview** lists an MP3 library and renders tracks to standard stereo WAV. It
does not require Spotify, a network connection, or any account. PS4 output and
background mixing are not verified; this preview is not a console binary.

```sh
make
build/orbismusic list "/path/to/music"
build/orbismusic render --gain 75 "/path/to/track.mp3" "/path/to/track.wav"
```

Open the output in a WAV player. On macOS, for example:

```sh
afplay "/path/to/track.wav"
```

Gain defaults to 100%; 0–100% adjusts volume without adding clipping. The
renderer preserves the track's sample rate, converts mono to stereo, and
never replaces an existing output. The library command lists MP3 files in
one directory without following symlinks.

- [Build, tests and error behavior](INSTALL.md)
- [Host product evidence](docs/HOST_PLAYER.md)
- [PS4 audio feasibility and remaining blockers](m0/RESULTS.md)
- [Build brief](Prompt.md) · [Roadmap](roadmap.md) · [Research](research.md)
- [Native Spotify vs. local-file playback on PS4](docs/NATIVE_SPOTIFY_PS4.md)

## License

The project's license is not chosen; treat project code as all rights
reserved until a license is added. Vendored [minimp3](third_party/minimp3/UPSTREAM.md)
and synthetic test audio have separate CC0 notices.
