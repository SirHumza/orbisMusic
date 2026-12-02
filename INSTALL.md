# Build and run

The host preview requires a POSIX host, C11 compiler, and Make. Git and
Python 3 are additionally needed for the tests. The commands below were
verified on Linux; the macOS example is an intended use, not a test result.

```sh
make
build/orbismusic list tests/fixtures
build/orbismusic render --gain 75 tests/fixtures/sine-stereo.mp3 /tmp/orbis-preview.wav
make test
```

Use a new output name. The output folder must already exist and support
hard links (such as common Linux or macOS filesystems). The renderer writes
to a private same-directory temporary file, fills in the final WAV header,
syncs it, and publishes it without replacing the destination. On failed
decode it removes the temporary file. An interrupted or forcibly killed
process may leave a file with an `.orbismusic.*` suffix.

Exit status 0 means a WAV was produced, though a warning can indicate
metadata or damaged bytes were skipped. Exit 1 means an operation failed;
in particular an undecodable file or midstream audio format change is not
published. Exit 2 means invalid usage. Library listing is bounded and
represents non-printable and non-ASCII bytes as `\xHH`.

Run the optional address and undefined-behavior checks with `make asan`.
In the restricted test environment only, LeakSanitizer process inspection
was disallowed; `ASAN_OPTIONS=detect_leaks=0 make asan` keeps ASan and UBSan
enabled.

No PS4 build is installable from this host preview. See the [app probe
evidence](m0/app_probe/README.md) for what compiled and why no target
executable was produced.
