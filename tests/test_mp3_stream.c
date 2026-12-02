#include "../src/mp3_stream.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

struct source {
    FILE *fixture;
    size_t read_limit, calls, bytes, remaining, offset;
    int use_remaining, force_error, junk_mode;
};

static int bounded_read(void *ctx, uint8_t *dst, size_t capacity)
{
    struct source *r = ctx;
    assert(capacity && capacity <= MUSIC_MP3_MAX_READ);
    ++r->calls;
    if (r->force_error) return -1;
    if (capacity > r->read_limit) capacity = r->read_limit;
    if (r->use_remaining && capacity > r->remaining) capacity = r->remaining;
    size_t n;
    if (r->junk_mode) {
        memset(dst, 0x7f, capacity);
        n = capacity;
    } else {
        n = fread(dst, 1, capacity, r->fixture);
        if (!n && ferror(r->fixture)) return -1;
    }
    r->offset += n;
    r->bytes += n;
    if (r->use_remaining) r->remaining -= n;
    return (int)n;
}

struct result {
    enum music_mp3_state end;
    unsigned hz;
    size_t total, output_calls, calls, bytes;
    uint64_t hash, absolute_energy;
};

static struct result run(struct source *src, int require_identical_channels)
{
    struct music_mp3_stream stream;
    music_mp3_init(&stream);
    struct result result = {0};
    result.hash = UINT64_C(0xcbf29ce484222325);
    for (size_t step = 0; step < 10000; ++step) {
        struct music_mp3_frame f;
        const size_t calls = src->calls;
        const enum music_mp3_state status = music_mp3_step(&stream, bounded_read, src, &f);
        assert(src->calls <= calls + 1);
        if (status == MUSIC_MP3_PROGRESS) {
            assert(!f.pcm && f.frames == 0);
        } else if (status == MUSIC_MP3_FRAME) {
            assert(src->calls == calls);
            assert(f.pcm && f.frames > 0 && f.frames <= MUSIC_MP3_MAX_FRAMES);
            assert(result.hz == 0 || f.sample_rate == result.hz);
            ++result.output_calls;
            for (size_t i = 0; i < f.frames * 2; ++i) {
                if (require_identical_channels && i % 2)
                    assert(f.pcm[i] == f.pcm[i - 1]);
                int sample = f.pcm[i];
                result.absolute_energy += (unsigned)(sample < 0 ? -sample : sample);
                result.hash ^= (uint16_t)sample;
                result.hash *= UINT64_C(0x100000001b3);
            }
            result.total += f.frames;
            result.hz = f.sample_rate;
        } else {
            assert(!f.pcm && !f.frames);
            assert(music_mp3_step(&stream, bounded_read, src, &f) == status);
            assert(src->calls <= calls + 1);
            result.end = status;
            result.calls = src->calls;
            result.bytes = src->bytes;
            return result;
        }
    }
    assert(!"step budget exhausted");
    return result;
}

static struct result fixture(const char *path, size_t max_read,
                             size_t trunc_bytes, int mono)
{
    FILE *fp = fopen(path, "rb");
    assert(fp);
    struct source s = { .fixture = fp, .read_limit = max_read };
    if (trunc_bytes) {
        assert(fseek(fp, 0, SEEK_END) == 0);
        const long length = ftell(fp);
        assert(length > 0 && (size_t)length > trunc_bytes);
        rewind(fp);
        s.use_remaining = 1;
        s.remaining = (size_t)length - trunc_bytes;
    }
    struct result r = run(&s, mono);
    assert(fclose(fp) == 0);
    return r;
}

int main(void)
{
    const char *stereo = "tests/fixtures/sine-stereo.mp3";
    const struct result normal = fixture(stereo, MUSIC_MP3_MAX_READ, 0, 0);
    const struct result short_read = fixture(stereo, 113, 0, 0);
    assert(normal.end == MUSIC_MP3_END && short_read.end == MUSIC_MP3_END);
    assert(normal.hz == 48000 && short_read.hz == normal.hz);
    assert(normal.total >= 96000 && normal.total <= 100000);
    assert(normal.total == short_read.total && normal.hash == short_read.hash);
    assert(normal.absolute_energy > 10000 && normal.output_calls > 64);
    assert(normal.bytes > MUSIC_MP3_SYNC_BYTES && normal.calls < short_read.calls);

    const struct result mono = fixture("tests/fixtures/sine-mono.mp3", 311, 0, 1);
    assert(mono.end == MUSIC_MP3_END && mono.hz == 44100);
    assert(mono.total >= 6000 && mono.total <= 10000 && mono.absolute_energy > 10000);

    const struct result truncated = fixture(stereo, 193, 113, 0);
    assert(truncated.end == MUSIC_MP3_END_WITH_SKIPS);
    assert(truncated.total > 0 && truncated.total < normal.total);

    struct source junk = { .read_limit = MUSIC_MP3_MAX_READ, .junk_mode = 1 };
    const struct result malformed = run(&junk, 0);
    assert(malformed.end == MUSIC_MP3_INVALID_STREAM);
    assert(malformed.total == 0 && malformed.bytes <= MUSIC_MP3_JUNK_BUDGET +
           MUSIC_MP3_INPUT_BYTES);
    struct source io = { .read_limit = MUSIC_MP3_MAX_READ, .force_error = 1 };
    assert(run(&io, 0).end == MUSIC_MP3_READ_ERROR);

    printf("MP3 stream passed (stereo %zu frames/%zu reads, mono %zu frames, short reads, truncation, junk and I/O failure)\n",
           normal.total, normal.calls, mono.total);
    return 0;
}
