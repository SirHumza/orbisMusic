/* Standalone ordinary OpenOrbis application probe. No daemon or process hooks. */
#include <orbis/AudioOut.h>
#include <orbis/UserService.h>

#include "tone.h"

/* C standard library declaration; the source-only OpenOrbis tree lacks its
 * generated libc headers. A full app build must link the PS4 libc. */
int printf(const char *, ...);

int main(void)
{
    OrbisUserServiceInitializeParams params = { .priority = ORBIS_KERNEL_PRIO_FIFO_NORMAL };
    const int32_t init_user = sceUserServiceInitialize(&params);
    const int own_user = init_user == 0;
    int32_t user = ORBIS_USER_SERVICE_USER_ID_INVALID;
    int32_t port = -1;
    unsigned submitted = 0;
    int result = 1;
    printf("orbismusic-app-probe user_init=%d\n", (int)init_user);
    if (init_user < 0 && (uint32_t)init_user != ORBIS_USER_SERVICE_ERROR_ALREADY_INITIALIZED)
        goto done;

    const int32_t find_user = sceUserServiceGetInitialUser(&user);
    printf("orbismusic-app-probe user_lookup=%d\n", (int)find_user);
    if (find_user < 0 || user == ORBIS_USER_SERVICE_USER_ID_INVALID)
        goto done;

    const int32_t init_audio = sceAudioOutInit();
    printf("orbismusic-app-probe audio_init=%d\n", (int)init_audio);
    if (init_audio < 0) goto done;

    port = sceAudioOutOpen(user, ORBIS_AUDIO_OUT_PORT_TYPE_MAIN, 0,
                           PROBE_FRAMES, PROBE_SAMPLE_RATE, ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);
    printf("orbismusic-app-probe open=%d requested_hz=%d requested_channels=2 requested_format=s16\n",
           (int)port, PROBE_SAMPLE_RATE);
    if (port < 0) goto done;

    int16_t pcm[PROBE_FRAMES * 2];
    for (unsigned i = 0; i < PROBE_BUFFER_COUNT; ++i) {
        render_probe_buffer(pcm, i);
        const int32_t output = sceAudioOutOutput(port, pcm);
        if (output < 0) {
            printf("orbismusic-app-probe output_error=%d block=%u\n", (int)output, i);
            goto done;
        }
        submitted += PROBE_FRAMES;
    }
    result = 0;

done:
    if (port >= 0) {
        const int32_t closed = sceAudioOutClose(port);
        printf("orbismusic-app-probe close=%d\n", (int)closed);
        if (closed < 0) result = 1;
    }
    if (own_user) {
        const int32_t terminated = sceUserServiceTerminate();
        printf("orbismusic-app-probe user_terminate=%d\n", (int)terminated);
        if (terminated < 0) result = 1;
    }
    printf("orbismusic-app-probe submitted_frames=%u outcome=%d\n", submitted, result);
    return result;
}
