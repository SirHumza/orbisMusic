#ifndef ORBISMUSIC_PROBE_TONE_H
#define ORBISMUSIC_PROBE_TONE_H

#include <stdint.h>

enum {
    PROBE_SAMPLE_RATE = 48000,
    PROBE_PERIOD = 96,
    PROBE_FRAMES = 256,
    PROBE_BUFFER_COUNT = 47,
    PROBE_TOTAL_FRAMES = PROBE_FRAMES * PROBE_BUFFER_COUNT,
    PROBE_PEAK = 1024,
};

static void render_probe_buffer(int16_t stereo[PROBE_FRAMES * 2], unsigned part)
{
    /* Original 500 Hz sine table generated as round(1024*sin(2*pi*i/96)). */
    static const int16_t sine[PROBE_PERIOD] = {
    0, 67, 134, 200, 265, 329, 392, 453, 512, 569, 623, 675,
    724, 770, 812, 851, 887, 918, 946, 970, 989, 1004, 1015, 1022,
    1024, 1022, 1015, 1004, 989, 970, 946, 918, 887, 851, 812, 770,
    724, 675, 623, 569, 512, 453, 392, 329, 265, 200, 134, 67,
    0, -67, -134, -200, -265, -329, -392, -453, -512, -569, -623, -675,
    -724, -770, -812, -851, -887, -918, -946, -970, -989, -1004, -1015, -1022,
    -1024, -1022, -1015, -1004, -989, -970, -946, -918, -887, -851, -812, -770,
    -724, -675, -623, -569, -512, -453, -392, -329, -265, -200, -134, -67,
    };
    for (unsigned i = 0; i < PROBE_FRAMES; ++i) {
        const unsigned f = part * PROBE_FRAMES + i;
        const unsigned tail = PROBE_TOTAL_FRAMES - 1 - f;
        const unsigned edge = f < tail ? f : tail;
        const unsigned gain = edge < PROBE_FRAMES ? edge : PROBE_FRAMES;
        const int16_t sample = (int16_t)(sine[f % PROBE_PERIOD] * (int)gain / PROBE_FRAMES);
        stereo[2 * i] = sample;
        stereo[2 * i + 1] = sample;
    }
}

#endif
