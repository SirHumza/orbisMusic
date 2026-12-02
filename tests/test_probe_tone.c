#include "../m0/app_probe/tone.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    int16_t block[2 * PROBE_FRAMES];
    int16_t every_sample[PROBE_TOTAL_FRAMES];
    unsigned positive = 0, negative = 0;
    for (unsigned part = 0; part < PROBE_BUFFER_COUNT; ++part) {
        render_probe_buffer(block, part);
        for (unsigned i = 0; i < PROBE_FRAMES; ++i) {
            assert(block[2 * i] == block[2 * i + 1]);
            assert(block[2 * i] >= -PROBE_PEAK && block[2 * i] <= PROBE_PEAK);
            every_sample[part * PROBE_FRAMES + i] = block[2 * i];
            positive += block[2 * i] > 0;
            negative += block[2 * i] < 0;
        }
    }
    assert(every_sample[0] == 0 && every_sample[PROBE_TOTAL_FRAMES - 1] == 0);
    assert(every_sample[PROBE_PERIOD + PROBE_PERIOD / 4] > 0);
    assert(every_sample[PROBE_PERIOD + PROBE_PERIOD / 4] < PROBE_PEAK);
    assert(every_sample[4 * PROBE_PERIOD + PROBE_PERIOD / 4] == PROBE_PEAK);
    assert(every_sample[4 * PROBE_PERIOD + 3 * PROBE_PERIOD / 4] == -PROBE_PEAK);
    assert(positive > 5000 && negative > 5000);
    for (unsigned i = 2 * PROBE_FRAMES; i < 3 * PROBE_FRAMES; ++i)
        assert(every_sample[i] == every_sample[i + PROBE_PERIOD]);
    printf("App probe tone passed (%u PCM frames, stereo and gain envelope)\n",
           (unsigned)PROBE_TOTAL_FRAMES);
    return 0;
}
