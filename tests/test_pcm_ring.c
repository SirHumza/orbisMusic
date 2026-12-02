#include "../src/pcm_ring.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void edges(void)
{
    struct pcm_ring r;
    int16_t backing[2] = {0, 0};
    const int16_t src[4] = {1, -2, 3, -4};
    int16_t dst[6] = {99, 99, 99, 99, 99, 99};
    assert(!pcm_ring_init(NULL, backing, 1));
    assert(!pcm_ring_init(&r, backing, 0));
    assert(!pcm_ring_init(&r, NULL, 1));
    assert(!pcm_ring_init(&r, backing, SIZE_MAX));
    assert(pcm_ring_init(&r, backing, 1));
    assert(pcm_ring_push(&r, src, 2) == 1);
    assert(pcm_ring_push(&r, src, 1) == 0);
    assert(pcm_ring_available(&r) == 1 && pcm_ring_space(&r) == 0);
    assert(pcm_ring_pull(&r, dst + 1, SIZE_MAX) == 0);
    assert(pcm_ring_pull(&r, dst + 1, 2) == 1);
    assert(dst[0] == 99 && dst[5] == 99);
    assert(dst[1] == 1 && dst[2] == -2 && dst[3] == 0 && dst[4] == 0);
    assert(pcm_ring_pull(&r, dst + 1, 2) == 0);
    assert(dst[1] == 0 && dst[2] == 0 && dst[3] == 0 && dst[4] == 0);
    assert(pcm_ring_push(&r, src, 1) == 1);
    pcm_ring_clear(&r);
    assert(pcm_ring_available(&r) == 0 && pcm_ring_space(&r) == 1);
    assert(pcm_ring_pull(&r, dst, 1) == 0);
}

static uint32_t random_value(uint32_t *state)
{
    /* Deterministic host sequence, separate from FIFO implementation. */
    *state ^= *state << 13;
    *state ^= *state >> 17;
    *state ^= *state << 5;
    return *state;
}

static void model(void)
{
    enum { CAP = 13, MAX_REQUEST = 19, STEPS = 100000 };
    struct pcm_ring r;
    int16_t backing[CAP * 2], linear[CAP * 2];
    size_t count = 0;
    uint32_t rng = UINT32_C(0xf53ca4de);
    assert(pcm_ring_init(&r, backing, CAP));
    for (size_t step = 0; step < STEPS; ++step) {
        size_t req = random_value(&rng) % (MAX_REQUEST + 1);
        int16_t tmp[MAX_REQUEST * 2 + 2];
        const uint32_t op = random_value(&rng) % 17;
        if (op == 0) {
            pcm_ring_clear(&r);
            count = 0;
        } else if (op % 2 == 0) {
            const size_t accepted = req < CAP - count ? req : CAP - count;
            for (size_t i = 0; i < req * 2; ++i)
                tmp[i] = (int16_t)((int)(random_value(&rng) % 30001) - 15000);
            memcpy(linear + count * 2, tmp, accepted * 2 * sizeof(*tmp));
            assert(pcm_ring_push(&r, tmp, req) == accepted);
            count += accepted;
        } else {
            const size_t consumed = req < count ? req : count;
            tmp[0] = 12345;
            tmp[req * 2 + 1] = -12345;
            assert(pcm_ring_pull(&r, tmp + 1, req) == consumed);
            assert(tmp[0] == 12345 && tmp[req * 2 + 1] == -12345);
            assert(memcmp(tmp + 1, linear, consumed * 2 * sizeof(*tmp)) == 0);
            for (size_t i = consumed * 2; i < req * 2; ++i) assert(tmp[i + 1] == 0);
            count -= consumed;
            memmove(linear, linear + consumed * 2, count * 2 * sizeof(*tmp));
        }
        assert(pcm_ring_available(&r) == count);
        assert(pcm_ring_space(&r) == CAP - count);
    }
}

int main(void)
{
    edges();
    model();
    puts("PCM ring passed (edges and 100000 FIFO-model transitions)");
    return 0;
}
