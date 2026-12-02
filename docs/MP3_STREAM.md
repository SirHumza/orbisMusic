# Bounded MP3 adapter (host preparation, not M1 completion)

The adapter uses the pinned [CC0 minimp3 frame decoder](../third_party/minimp3/UPSTREAM.md)
and an injected reader. No whole-file decode API, network, malloc or device API
is called. Each step makes at most one read of 4 KiB, or decodes at most one
frame using at most 20 KiB of buffered compressed input. It generally buffers
at least 16 KiB before decoding, as upstream recommends for synchronization;
at EOF, it passes the remaining bytes. More than 64 KiB of consecutive skipped
input terminates the stream rather than scanning an unbounded bad track.

The PCM view contains at most 1,152 stereo S16 frames valid until the next
step; mono duplicates into left/right channels. Output is at the MP3 sample
rate. The adapter does not resample, handle gapless metadata or accept
mid-stream sample rate/channel changes. The sink owner must drain or retain
the view before stepping again. ID3 and other discarded bytes can lead to
`END_WITH_SKIPS` even if all decodable audio was recovered; the status is not a
claim that every prior frame was valid. EOF without usable audio, unrecoverable
input, format change and reader errors have separate sticky terminal states
when applicable. A new track must reset the decoder.

## Evidence

On the Linux x86_64 host, GCC 14.2:

```text
$ make test
sh tests/test_audit.sh
M0 audit fixtures passed (missing trees, pinned module inventory, declarations, evidence boundaries)
PCM ring passed (edges and 100000 FIFO-model transitions)
Library index passed (bounded tags, limits, links/FIFO, 1000-file scan)
MP3 stream passed (stereo 97920 frames/9 reads, mono 8064 frames, short reads, truncation, junk and I/O failure)
$ ASAN_OPTIONS=detect_leaks=0 make asan
PCM ring passed (edges and 100000 FIFO-model transitions)
Library index passed (bounded tags, limits, links/FIFO, 1000-file scan)
MP3 stream passed (stereo 97920 frames/9 reads, mono 8064 frames, short reads, truncation, junk and I/O failure)
```

The same stereo PCM frame count and sample digest were produced by 4,096-byte
versus 113-byte reader chunks. Fixture generation is in
[tests/fixtures](../tests/fixtures/README.md). Address/undefined sanitizers
passed these fixtures only; leak detection is disabled for this sandbox.
No realtime budget, codec fidelity, full malformed-input audit, console ABI,
or background playback has been measured. The integration still needs a
supported output sink, resampling policy, scheduler, and playback evidence.
[M0](../m0/RESULTS.md) and M1 remain open.
