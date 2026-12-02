# Synthetic audio fixtures

The samples are software-generated sine waves with no recording, music track,
samples or third-party assets. These fixtures are dedicated under CC0 1.0.
Regenerate with FFmpeg and libmp3lame:

```sh
ffmpeg -v error -f lavfi -i 'sine=frequency=523.25:sample_rate=48000:duration=2' \
  -ac 2 -c:a libmp3lame -b:a 128k -write_xing 0 -id3v2_version 0 -map_metadata -1 \
  -y tests/fixtures/sine-stereo.mp3
ffmpeg -v error -f lavfi -i 'sine=frequency=660:sample_rate=44100:duration=0.15' \
  -ac 1 -c:a libmp3lame -b:a 64k -write_xing 0 -id3v2_version 0 -map_metadata -1 \
  -y tests/fixtures/sine-mono.mp3
```

Encoder delay and padding are present. Tests do not claim gapless playback or
exact source durations.
