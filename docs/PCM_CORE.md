# Portable PCM core (host evidence, not M1 completion)

The buffer is an audio-sink-independent component for either conventional PS4 app
audio or a daemon route if the latter becomes supported. It allocates nothing,
starts no threads, and touches no devices. A single owner supplies bounded
stereo S16 storage, pushes decoded samples in frames, and pulls the sink's frame
budget. The caller must pass properly sized nonoverlapping buffers. Sample
rate and device timing belong to the adapter; this component does not resample.

- Backpressure: a push reports frames accepted and never overwrites unread data.
- Underrun: a pull emits silence for missing frames and reports only real frames
  consumed. The caller advances track position only for source frames
  successfully submitted to the sink.
- Seek/skip: clear queued frames before inserting the next track, rather than
  presenting mixed data for two tracks.
- Storage: a 200 ms, 48 kHz stereo S16 buffer is 9,600 frames or 38,400 sample
  bytes. This is sizing arithmetic, not measured console RSS or latency.

Linux x86_64, GCC 14.2:

```text
$ make test
sh tests/test_audit.sh
M0 audit fixtures passed (missing trees, pinned module inventory, declarations, evidence boundaries)
PCM ring passed (edges and 100000 FIFO-model transitions)
$ ASAN_OPTIONS=detect_leaks=0 make asan
PCM ring passed (edges and 100000 FIFO-model transitions)
```

The default sanitizer invocation reached the end of the executable but the
sandbox rejected LeakSanitizer's process inspection. The successful invocation
keeps address and undefined-behavior checks enabled and disables leak checks
only. The ring implementation contains no dynamic allocation. A throwaway
mutation changing silence bytes from zero to one failed the padding assertion
as intended. This proves neither a decoder nor a viable audio sink.

[The M0 hardware gate](../m0/RESULTS.md) remains open. M1 still needs a decoder,
bounded scheduling, a supported output adapter, and a 3-minute console
measurement with no underruns alongside an active retail title.
