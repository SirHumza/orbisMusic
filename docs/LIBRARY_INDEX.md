# Portable library index (host preparation, not M2 completion)

The index accepts a caller-opened trusted directory and enumerates its immediate
children without following symlinks. It keeps only files with an MP3 extension
that open and still identify as the same regular file. It skips nested folders,
named pipes and symlinks. It does not decode media; extension recognition is not
a validity check, and duration remains unknown. The library stores raw relative
filenames, size, last-modified time, and an identified title source.

- At most 4,096 non-dot entries are inspected and at most 1,000 are retained.
  Both budgets can be lowered by the caller. Results are sorted by raw filename
  bytes; if truncated, the subset depends on directory iteration order.
- Metadata reads per file stay within the first 64 KiB, at most 128 frame header
  attempts, and at most one bounded title payload. Unsupported or corrupt ID3
  falls back to a safe filename title or to no title.
- The intentionally narrow parser accepts uncomplicated ID3v2.3 ASCII and
  ID3v2.4 ASCII/UTF-8 titles. Transformed/flagged tags, unsupported text encodings
  and invalid UTF-8 use the fallback. Raw filenames may have invalid UTF-8;
  neither filenames nor even valid titles should be interpolated into markup.
- The caller owns the entry array and the trusted directory FD. No network
  connection or console mount is involved. Keep the root and its parent trusted;
  do not use this index as a sandbox for a privileged scanner in a directory
  concurrently modified by an untrusted process.
- The index itself is synchronous POSIX. A future adapter must schedule
  indexing away from playback or split it into bounded reactor ticks; this
  implementation does not prove a foreground-title glitch or latency budget.

Linux x86_64, GCC 14.2:

```text
$ make test
sh tests/test_audit.sh
M0 audit fixtures passed (missing trees, pinned module inventory, declarations, evidence boundaries)
PCM ring passed (edges and 100000 FIFO-model transitions)
Library index passed (bounded tags, limits, links/FIFO, 1000-file scan)
$ ASAN_OPTIONS=detect_leaks=0 make asan
PCM ring passed (edges and 100000 FIFO-model transitions)
Library index passed (bounded tags, limits, links/FIFO, 1000-file scan)
```

The compiled host fixture took 0.014 s wall clock in one run, including creation
and removal of 1,000 empty synthetic files. This is not a representative
physical PS4 storage measurement. GCC `-fanalyzer` reported no diagnostics.
macOS and the PS4 POSIX adapter were not exercised. See
[M0 results](../m0/RESULTS.md) and [PCM evidence](PCM_CORE.md); none of M0's
hardware gate, M1 or M2 is marked passed.
