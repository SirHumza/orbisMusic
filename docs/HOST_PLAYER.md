# Host product: bounded local library and WAV render

This preview wires the existing MP3 decoder and PCM ring together. It reads
compressed data in at most 4 KiB per step, queues complete frames into a fixed
2,048-frame ring, applies gain, and writes 256-frame S16 little-endian chunks.
It retains a bounded working buffer, not a whole track. The final partial
block is emitted without underrun padding. Output is ordinary RIFF/WAVE PCM,
limited by its 32-bit chunk length field. The reader and file sink are
synchronous host filesystem operations, not a tested PS4 realtime loop.

Verified on Linux x86_64, GCC 14.2:

```text
$ make test-player
CLI player passed (WAV decoding, gain, partial/invalid files, racing no-overwrite, safe listing)
$ build/orbismusic render --gain 75 tests/fixtures/sine-stereo.mp3 [new output path]
rendered frames=97920 sample_rate=48000 channels=2 gain=75%
$ ffprobe -v error -show_entries stream=codec_name,channels,sample_rate,duration ...
codec_name=pcm_s16le
sample_rate=48000
channels=2
duration=2.040000
```

The Python standard WAV reader independently checked the sample count, exact
gain scaling, mono duplication and silent gain. FFmpeg decoded the result
without error. ASan/UBSan ran the same CLI tests with LeakSanitizer disabled
for this sandbox. The tests also check malformed/partial input, no partial
publication on invalid input, two concurrent writers, and terminal-safe
listing of hostile filenames. No physical speaker output, macOS runtime,
PS4 playback, game mixing, or Spotify integration was tested.
