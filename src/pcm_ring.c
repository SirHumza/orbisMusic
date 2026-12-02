#include "pcm_ring.h"

#include <string.h>

#define FRAME_BYTES (PCM_RING_CHANNELS * sizeof(int16_t))
#define MAX_FRAMES (SIZE_MAX / FRAME_BYTES)

static size_t min_size(size_t a, size_t b)
{
    return a < b ? a : b;
}

bool pcm_ring_init(struct pcm_ring *r, int16_t *backing, size_t capacity)
{
    if (!r) return false;
    *r = (struct pcm_ring){0};
    if (!backing || !capacity || capacity > MAX_FRAMES) return false;
    r->backing = backing;
    r->capacity = capacity;
    return true;
}

void pcm_ring_clear(struct pcm_ring *r)
{
    r->head = 0;
    r->tail = 0;
    r->count = 0;
}

size_t pcm_ring_available(const struct pcm_ring *r)
{
    return r->count;
}

size_t pcm_ring_space(const struct pcm_ring *r)
{
    return r->capacity - r->count;
}

size_t pcm_ring_push(struct pcm_ring *r, const int16_t *src, size_t frames)
{
    const size_t total = min_size(frames, pcm_ring_space(r));
    if (!src || !total) return 0;
    const size_t first = min_size(total, r->capacity - r->tail);
    const size_t second = total - first;
    memcpy(r->backing + r->tail * PCM_RING_CHANNELS, src, first * FRAME_BYTES);
    if (second) memcpy(r->backing, src + first * PCM_RING_CHANNELS, second * FRAME_BYTES);
    r->tail += first;
    if (r->tail == r->capacity) r->tail = second;
    r->count += total;
    return total;
}

size_t pcm_ring_pull(struct pcm_ring *r, int16_t *dst, size_t frames)
{
    if (!dst || !frames || frames > MAX_FRAMES) return 0;
    const size_t total = min_size(frames, pcm_ring_available(r));
    const size_t first = min_size(total, r->capacity - r->head);
    const size_t second = total - first;
    if (first) memcpy(dst, r->backing + r->head * PCM_RING_CHANNELS, first * FRAME_BYTES);
    if (second) memcpy(dst + first * PCM_RING_CHANNELS, r->backing, second * FRAME_BYTES);
    if (total < frames) memset(dst + total * PCM_RING_CHANNELS, 0, (frames - total) * FRAME_BYTES);
    r->head += first;
    if (r->head == r->capacity) r->head = second;
    r->count -= total;
    return total;
}
