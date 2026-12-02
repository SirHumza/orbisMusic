#ifndef ORBISMUSIC_WAV_RENDER_H
#define ORBISMUSIC_WAV_RENDER_H

#include <stdint.h>

enum music_render_status {
    MUSIC_RENDER_OK,
    MUSIC_RENDER_WITH_SKIPS,
    MUSIC_RENDER_INVALID_INPUT,
    MUSIC_RENDER_READ_FAILED,
    MUSIC_RENDER_FORMAT_CHANGED,
    MUSIC_RENDER_TOO_LONG,
    MUSIC_RENDER_WRITE_FAILED,
};
struct music_render_result {
    unsigned rate;
    uint64_t frames;
};

/* Operates on separate caller-owned FDs. The output must be an empty,
 * seekable file, positioned at zero. Publish it only for OK/WITH_SKIPS.
 * Gain is an integer percent from 0 to 100. */
enum music_render_status music_render_wav(int input, int output, unsigned gain,
                                          struct music_render_result *result);
#endif
