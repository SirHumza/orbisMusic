#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#include "mp3_stream.h"

#define OUTPUT_CHANNELS 2

void music_mp3_init(struct music_mp3_stream *s)
{
    s->first = 0;
    s->pending = 0;
    s->skipped_run = 0;
    s->rate = 0;
    s->channels = 0;
    s->eof = 0;
    s->skipped = 0;
    s->terminal = MUSIC_MP3_PROGRESS;
    mp3dec_init(&s->decoder);
}

static enum music_mp3_state terminal(struct music_mp3_stream *s, enum music_mp3_state why)
{
    s->terminal = why;
    return why;
}

static int track_skip(struct music_mp3_stream *s, size_t skipped)
{
    if (!skipped) return 1;
    s->skipped = 1;
    if (skipped > MUSIC_MP3_JUNK_BUDGET - s->skipped_run) return 0;
    s->skipped_run += skipped;
    return 1;
}

enum music_mp3_state music_mp3_step(struct music_mp3_stream *s,
                                   music_mp3_read_fn read, void *ctx,
                                   struct music_mp3_frame *out)
{
    *out = (struct music_mp3_frame){0};
    if (s->terminal != MUSIC_MP3_PROGRESS) return s->terminal;

    if (!s->eof && s->pending < MUSIC_MP3_SYNC_BYTES) {
        size_t tail = s->first + s->pending;
        if (MUSIC_MP3_INPUT_BYTES - tail < MUSIC_MP3_MAX_READ) {
            memmove(s->compressed, s->compressed + s->first, s->pending);
            s->first = 0;
            tail = s->pending;
        }
        const int n = read(ctx, s->compressed + tail, MUSIC_MP3_MAX_READ);
        if (n < 0 || n > MUSIC_MP3_MAX_READ)
            return terminal(s, MUSIC_MP3_READ_ERROR);
        s->pending += (size_t)n;
        if (!n) s->eof = 1;
        return MUSIC_MP3_PROGRESS;
    }
    if (!s->pending)
        return terminal(s, !s->rate ? MUSIC_MP3_INVALID_STREAM :
                            s->skipped ? MUSIC_MP3_END_WITH_SKIPS : MUSIC_MP3_END);

    mp3dec_frame_info_t info = {0};
    const int frames = mp3dec_decode_frame(&s->decoder, s->compressed + s->first,
                                          (int)s->pending, s->pcm, &info);
    if (info.frame_bytes < 0 || (size_t)info.frame_bytes > s->pending ||
        info.frame_offset < 0 || info.frame_offset > info.frame_bytes ||
        frames < 0 || frames > MUSIC_MP3_MAX_FRAMES)
        return terminal(s, MUSIC_MP3_INVALID_STREAM);
    if (!info.frame_bytes) {
        if (!s->eof || frames) return terminal(s, MUSIC_MP3_INVALID_STREAM);
        const int ok = track_skip(s, s->pending);
        return terminal(s, s->rate && ok ? MUSIC_MP3_END_WITH_SKIPS : MUSIC_MP3_INVALID_STREAM);
    }
    s->first += (size_t)info.frame_bytes;
    s->pending -= (size_t)info.frame_bytes;
    const size_t skipped = (size_t)(frames ? info.frame_offset : info.frame_bytes);
    if (!track_skip(s, skipped)) return terminal(s, MUSIC_MP3_INVALID_STREAM);
    if (!frames) return MUSIC_MP3_PROGRESS;
    if (info.layer != 3 || (info.channels != 1 && info.channels != 2) ||
        info.hz <= 0 || info.hz > 48000 || info.frame_bytes <= info.frame_offset)
        return terminal(s, MUSIC_MP3_INVALID_STREAM);
    if (s->rate && (s->rate != (unsigned)info.hz || s->channels != info.channels))
        return terminal(s, MUSIC_MP3_FORMAT_CHANGED);
    s->rate = (unsigned)info.hz;
    s->channels = info.channels;
    s->skipped_run = 0;
    if (info.channels == 1) {
        for (size_t i = (size_t)frames; i != 0; --i) {
            const size_t f = i - 1;
            const int16_t m = s->pcm[f];
            s->pcm[OUTPUT_CHANNELS * f] = m;
            s->pcm[OUTPUT_CHANNELS * f + 1] = m;
        }
    }
    out->pcm = s->pcm;
    out->frames = (size_t)frames;
    out->sample_rate = s->rate;
    return MUSIC_MP3_FRAME;
}
