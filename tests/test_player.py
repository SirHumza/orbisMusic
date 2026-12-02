"""Exercise the actual command line, then validate WAV without its own parser."""
from pathlib import Path
import array
import os
import subprocess
import sys
import tempfile
import wave

PLAYER = Path(sys.argv[1]).resolve()
FIXTURES = Path(__file__).parent / "fixtures"
STEREO = FIXTURES / "sine-stereo.mp3"
MONO = FIXTURES / "sine-mono.mp3"


def call(*args, expected=0):
    proc = subprocess.run([PLAYER, *args], capture_output=True, check=False, timeout=15)
    assert proc.returncode == expected, (args, proc.returncode, proc.stdout, proc.stderr)
    return proc


def wav(path, rate, count):
    with wave.open(str(path), "rb") as f:
        assert (f.getnchannels(), f.getsampwidth(), f.getframerate(), f.getnframes()) == (
            2, 2, rate, count
        )
        samples = array.array("h", f.readframes(count))
        if sys.byteorder != "little":
            samples.byteswap()
        assert len(samples) == count * 2 and f.readframes(1) == b""
    assert path.stat().st_size == 44 + 4 * count
    return samples


with tempfile.TemporaryDirectory() as t:
    root = Path(t)
    std = root / "stereo.wav"
    quiet = root / "quiet.wav"
    mono = root / "mono.wav"
    silent = root / "silent.wav"
    r = call("render", STEREO, std)
    assert b"frames=97920 sample_rate=48000 channels=2 gain=100%" in r.stdout
    assert not r.stderr
    samples = wav(std, 48000, 97920)
    assert max(map(abs, samples)) > 1000
    call("render", "--gain", "25", STEREO, quiet)
    assert all(int(x / 4) == y for x, y in zip(samples, wav(quiet, 48000, 97920)))
    call("render", "--gain", "0", MONO, silent)
    assert not any(wav(silent, 44100, 8064))
    call("render", MONO, mono)
    mono_samples = wav(mono, 44100, 8064)
    assert max(map(abs, mono_samples)) > 1000
    assert mono_samples[::2] == mono_samples[1::2]
    call("render", "--gain", "101", MONO, root / "gain.wav", expected=2)
    assert not (root / "gain.wav").exists()

    previous = std.read_bytes()
    r = call("render", MONO, std, expected=1)
    assert b"output_exists" in r.stderr and std.read_bytes() == previous
    link = root / "symlink.wav"
    link.symlink_to(std)
    call("render", MONO, link, expected=1)
    assert link.is_symlink() and std.read_bytes() == previous
    source_link = root / "symlink.mp3"
    source_link.symlink_to(MONO)
    blocked = root / "blocked.wav"
    call("render", source_link, blocked, expected=1)
    assert not blocked.exists()

    bad = root / "bad.mp3"
    bad.write_bytes(b"not audio\n")
    bad_result = root / "bad.wav"
    r = call("render", bad, bad_result, expected=1)
    assert b"invalid_mp3" in r.stderr and not bad_result.exists()
    partial = root / "partial.mp3"
    partial.write_bytes(STEREO.read_bytes()[:-113])
    partial_out = root / "partial.wav"
    r = call("render", partial, partial_out)
    assert b"warning: decoder skipped" in r.stderr
    assert partial_out.stat().st_size > 44
    race = root / "race.wav"
    contenders = [
        subprocess.Popen([PLAYER, "render", STEREO, race], stdout=subprocess.PIPE,
                         stderr=subprocess.PIPE)
        for _ in range(2)
    ]
    outputs = [p.communicate(timeout=15) for p in contenders]
    assert sorted(p.returncode for p in contenders) == [0, 1]
    assert sum(b"output_exists" in err for _, err in outputs) == 1
    assert wav(race, 48000, 97920) == samples
    assert not list(root.glob("*.orbismusic.*"))

    malicious_name = root / "line\n\tbreak.MP3"
    malicious_name.write_bytes(MONO.read_bytes())
    os.mkfifo(root / "pipe.mp3")
    result = call("list", root)
    rows = result.stdout.splitlines()
    assert rows[0] == b"filename\ttitle\tsize_bytes"
    assert len(rows) == 4  # Bad, escaped, partial; no symlinks or special files.
    assert any(b"line\\x0a\\x09break.MP3\t\t" in line for line in rows)
    assert b"pipe.mp3" not in result.stdout and b"symlink.mp3" not in result.stdout

print("CLI player passed (WAV decoding, gain, partial/invalid files, racing no-overwrite, safe listing)")
