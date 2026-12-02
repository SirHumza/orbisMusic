#ifndef ORBISMUSIC_MP3_STREAM_H
#define ORBISMUSIC_MP3_STREAM_H

#include <stddef.h>
#include <stdint.h>
#include "../third_party/minimp3/minimp3.h"

enum {
    MUSIC_MP3_MAX_READ = 4096,
    MUSIC_MP3_SYNC_BYTES = 16384,
    MUSIC_MP3_INPUT_BYTES = MUSIC_MP3_SYNC_BYTES + MUSIC_MP3_MAX_READ,
    MUSIC_MP3_MAX_FRAMES = MINIMP3_MAX_SAMPLES_PER_FRAME / 2,
    MUSIC_MP3_JUNK_BUDGET = 65536,
};

enum music_mp3_state {
    MUSIC_MP3_PROGRESS, MUSIC_MP3_FRAME, MUSIC_MP3_END,
    MUSIC_MP3_END_WITH_SKIPS, MUSIC_MP3_READ_ERROR,
    MUSIC_MP3_INVALID_STREAM, MUSIC_MP3_FORMAT_CHANGED,
};

/* Callback must not read more than capacity. Returns bytes, 0 at EOF,
 * or negative on failure. Callback owns blocking/delivery behavior. */
typedef int (*music_mp3_read_fn)(void *ctx, uint8_t *dst, size_t capacity);

struct music_mp3_frame {
    const int16_t *pcm;  /* Interleaved stereo; valid until next step/reset. */
    size_t frames;
    unsigned sample_rate;
};

/* Fixed-size caller storage, one owner. Fields are private. */
struct music_mp3_stream {
    mp3dec_t decoder;
    uint8_t compressed[MUSIC_MP3_INPUT_BYTES];
    int16_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
    size_t first, pending, skipped_run;
    unsigned rate;
    int channels, eof, skipped;
    enum music_mp3_state terminal;
};

void music_mp3_init(struct music_mp3_stream *stream);

/* Calls the reader at most once (<=4 KiB), OR invokes at most one minimp3
 * decode (<=20 KiB of input), per step. A FRAME result owns no heap allocation;
 * caller should drain/queue it before taking another step. Terminal results
 * are sticky until reset. Callback, out and initialized stream are required. */
enum music_mp3_state music_mp3_step(struct music_mp3_stream *stream,
                                   music_mp3_read_fn read, void *ctx,
                                   struct music_mp3_frame *out);
#endif
