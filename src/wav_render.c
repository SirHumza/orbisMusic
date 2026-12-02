#define _POSIX_C_SOURCE 200809L
#include "wav_render.h"

#include "mp3_stream.h"
#include "pcm_ring.h"

#include <errno.h>
#include <string.h>
#include <unistd.h>

enum { WAV_HEADER = 44, CHUNK_FRAMES = 256, RING_FRAMES = 2048, FRAME_BYTES = 4 };

static int fd_reader(void *ctx, uint8_t *dst, size_t cap)
{
    const int fd = *(const int *)ctx;
    ssize_t n;
    do n = read(fd, dst, cap); while (n < 0 && errno == EINTR);
    return n >= 0 ? (int)n : -1;
}

static int write_all(int fd, const uint8_t *src, size_t n)
{
    while (n) {
        ssize_t step = write(fd, src, n);
        if (step < 0 && errno == EINTR) continue;
        if (step <= 0) return 0;
        src += step;
        n -= (size_t)step;
    }
    return 1;
}

static void le16(uint8_t *dst, uint16_t n)
{
    dst[0] = (uint8_t)n;
    dst[1] = (uint8_t)(n >> 8);
}

static void le32(uint8_t *dst, uint32_t n)
{
    le16(dst, (uint16_t)n);
    le16(dst + 2, (uint16_t)(n >> 16));
}

static int finish_header(int fd, unsigned rate, uint32_t payload)
{
    uint8_t h[WAV_HEADER] = {0};
    memcpy(h, "RIFF", 4);
    le32(h + 4, payload + 36);
    memcpy(h + 8, "WAVEfmt ", 8);
    le32(h + 16, 16);
    le16(h + 20, 1);  /* PCM */
    le16(h + 22, PCM_RING_CHANNELS);
    le32(h + 24, rate);
    le32(h + 28, rate * FRAME_BYTES);
    le16(h + 32, FRAME_BYTES);
    le16(h + 34, 16);
    memcpy(h + 36, "data", 4);
    le32(h + 40, payload);
    return lseek(fd, 0, SEEK_SET) == 0 && write_all(fd, h, sizeof h);
}

static enum music_render_status write_pcm(struct pcm_ring *r, int fd, size_t frames,
                                          unsigned gain, uint32_t *payload)
{
    uint8_t bytes[CHUNK_FRAMES * FRAME_BYTES];
    int16_t pcm[CHUNK_FRAMES * PCM_RING_CHANNELS];
    if (frames > CHUNK_FRAMES || frames > (UINT32_MAX - 36 - *payload) / FRAME_BYTES)
        return MUSIC_RENDER_TOO_LONG;
    if (pcm_ring_pull(r, pcm, frames) != frames) return MUSIC_RENDER_WRITE_FAILED;
    for (size_t i = 0; i < frames * PCM_RING_CHANNELS; ++i) {
        const int32_t sample = (int32_t)pcm[i] * (int32_t)gain / 100;
        le16(bytes + 2 * i, (uint16_t)sample);
    }
    if (!write_all(fd, bytes, frames * FRAME_BYTES)) return MUSIC_RENDER_WRITE_FAILED;
    *payload += (uint32_t)(frames * FRAME_BYTES);
    return MUSIC_RENDER_OK;
}

enum music_render_status music_render_wav(int input, int output, unsigned gain,
                                          struct music_render_result *result)
{
    struct music_mp3_stream decoder;
    struct pcm_ring queue;
    int16_t backing[RING_FRAMES * PCM_RING_CHANNELS];
    uint8_t placeholder[WAV_HEADER] = {0};
    uint32_t payload = 0;
    unsigned rate = 0;
    *result = (struct music_render_result){0};
    if (gain > 100) return MUSIC_RENDER_INVALID_INPUT;
    music_mp3_init(&decoder);
    if (!pcm_ring_init(&queue, backing, RING_FRAMES) ||
        !write_all(output, placeholder, sizeof placeholder)) return MUSIC_RENDER_WRITE_FAILED;
    for (;;) {
        struct music_mp3_frame f;
        const enum music_mp3_state state = music_mp3_step(&decoder, fd_reader, &input, &f);
        if (state == MUSIC_MP3_PROGRESS) continue;
        if (state == MUSIC_MP3_FRAME) {
            rate = f.sample_rate;
            if (pcm_ring_push(&queue, f.pcm, f.frames) != f.frames) return MUSIC_RENDER_WRITE_FAILED;
            while (pcm_ring_available(&queue) >= CHUNK_FRAMES) {
                const enum music_render_status rc =
                    write_pcm(&queue, output, CHUNK_FRAMES, gain, &payload);
                if (rc != MUSIC_RENDER_OK) return rc;
            }
            continue;
        }
        if (state == MUSIC_MP3_READ_ERROR) return MUSIC_RENDER_READ_FAILED;
        if (state == MUSIC_MP3_FORMAT_CHANGED) return MUSIC_RENDER_FORMAT_CHANGED;
        if (state != MUSIC_MP3_END && state != MUSIC_MP3_END_WITH_SKIPS)
            return MUSIC_RENDER_INVALID_INPUT;
        const size_t tail = pcm_ring_available(&queue);
        if (tail) {
            const enum music_render_status rc = write_pcm(&queue, output, tail, gain, &payload);
            if (rc != MUSIC_RENDER_OK) return rc;
        }
        if (!rate || !payload || !finish_header(output, rate, payload))
            return MUSIC_RENDER_WRITE_FAILED;
        result->rate = rate;
        result->frames = payload / FRAME_BYTES;
        return state == MUSIC_MP3_END ? MUSIC_RENDER_OK : MUSIC_RENDER_WITH_SKIPS;
    }
}
