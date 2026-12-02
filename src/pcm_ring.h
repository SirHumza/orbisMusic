#ifndef ORBISMUSIC_PCM_RING_H
#define ORBISMUSIC_PCM_RING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { PCM_RING_CHANNELS = 2 };

/* Single-owner, interleaved stereo S16 PCM. Sizes are in frames, not samples.
 * backing must contain capacity frames' worth of sample slots (i.e.
 * 2 * capacity int16_t elements). Callers keep it alive and do not alias it
 * with push/pull buffers. State fields are private to the implementation. */
struct pcm_ring {
    int16_t *backing;
    size_t capacity;
    size_t head;
    size_t tail;
    size_t count;
};

bool pcm_ring_init(struct pcm_ring *r, int16_t *backing, size_t capacity);
void pcm_ring_clear(struct pcm_ring *r);
size_t pcm_ring_available(const struct pcm_ring *r);
size_t pcm_ring_space(const struct pcm_ring *r);

/* Pushes as many requested frames as fit, without overwriting queued data. */
size_t pcm_ring_push(struct pcm_ring *r, const int16_t *src, size_t frames);
/* Pops queued frames and fills the remainder of dst with silence. Returns
 * only the number of source frames consumed, never the number of pad frames.
 * Caller owns timing and must not count padding as source-track progress. */
size_t pcm_ring_pull(struct pcm_ring *r, int16_t *dst, size_t frames);

#endif
