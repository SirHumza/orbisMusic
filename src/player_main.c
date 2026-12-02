#define _POSIX_C_SOURCE 200809L
#include "wav_render.h"
#include "library_index.h"

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int usage(void)
{
    fputs("usage: orbismusic render [--gain PERCENT] INPUT.mp3 OUTPUT.wav\n"
          "       orbismusic list DIRECTORY\n", stderr);
    return 2;
}

static int gain_arg(const char *arg, unsigned *out)
{
    unsigned val = 0;
    if (!*arg) return 0;
    while (*arg) {
        if (*arg < '0' || *arg > '9') return 0;
        val = val * 10 + (unsigned)(*arg++ - '0');
        if (val > 100) return 0;
    }
    *out = val;
    return 1;
}

static const char *render_error(enum music_render_status code)
{
    switch (code) {
        case MUSIC_RENDER_INVALID_INPUT: return "invalid_mp3";
        case MUSIC_RENDER_READ_FAILED: return "input_read_failed";
        case MUSIC_RENDER_FORMAT_CHANGED: return "format_changed";
        case MUSIC_RENDER_TOO_LONG: return "wav_size_limit";
        default: return "output_write_failed";
    }
}

static int render(const char *path, const char *target, unsigned gain)
{
    struct stat attr;
    int in = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    if (in < 0 || fstat(in, &attr) || !S_ISREG(attr.st_mode)) {
        if (in >= 0) close(in);
        fputs("error: input_not_readable_regular_file\n", stderr);
        return 1;
    }
    enum { PATH_CAP = 4096 };
    char temporary[PATH_CAP];
    const int chars = snprintf(temporary, sizeof temporary, "%s.orbismusic.XXXXXX", target);
    if (chars < 0 || (size_t)chars >= sizeof temporary) {
        close(in);
        fputs("error: output_path_too_long\n", stderr);
        return 1;
    }
    struct stat existing;
    if (lstat(target, &existing) == 0) {
        close(in);
        fputs("error: output_exists (nothing overwritten)\n", stderr);
        return 1;
    }
    int out = mkstemp(temporary);
    if (out < 0) {
        close(in);
        fputs("error: cannot_create_temporary_output\n", stderr);
        return 1;
    }
    struct music_render_result data;
    const enum music_render_status rc = music_render_wav(in, out, gain, &data);
    close(in);
    int ok = rc == MUSIC_RENDER_OK || rc == MUSIC_RENDER_WITH_SKIPS;
    const char *error = NULL;
    if (!ok) error = render_error(rc);
    if (ok && fsync(out) < 0) { ok = 0; error = "output_sync_failed"; }
    if (close(out) < 0 && ok) { ok = 0; error = "output_close_failed"; }
    if (ok && link(temporary, target) < 0) {
        ok = 0;
        error = errno == EEXIST ? "output_exists (nothing overwritten)" : "publish_failed";
    }
    if (unlink(temporary) < 0) fputs("warning: temporary_output_cleanup_failed\n", stderr);
    if (!ok) { fprintf(stderr, "error: %s\n", error); return 1; }
    printf("rendered frames=%" PRIu64 " sample_rate=%u channels=2 gain=%u%%\n", data.frames, data.rate, gain);
    if (rc == MUSIC_RENDER_WITH_SKIPS)
        fputs("warning: decoder skipped metadata or invalid bytes\n", stderr);
    return 0;
}

static void text_field(const unsigned char *p)
{
    while (*p) {
        if (*p >= 0x20 && *p <= 0x7e && *p != '\\') putchar(*p);
        else printf("\\x%02x", (unsigned)*p);
        ++p;
    }
}

static int list(const char *path)
{
    const int fd = open(path, O_RDONLY | O_CLOEXEC | O_DIRECTORY | O_NOFOLLOW);
    if (fd < 0) { fputs("error: cannot_open_library\n", stderr); return 1; }
    struct music_entry *items = calloc(MUSIC_RESULTS_MAX, sizeof *items);
    struct music_index_result v;
    const int ok = items && music_index(fd, items, MUSIC_RESULTS_MAX, MUSIC_SCAN_MAX, &v) == 0;
    close(fd);
    if (!ok) { free(items); fputs("error: library_index_failed\n", stderr); return 1; }
    puts("filename\ttitle\tsize_bytes");
    for (size_t i = 0; i < v.count; ++i) {
        text_field((const unsigned char *)items[i].filename);
        putchar('\t');
        text_field((const unsigned char *)items[i].title);
        printf("\t%" PRIu64 "\n", items[i].file_bytes);
    }
    free(items);
    if (v.stopped_at_budget) fputs("warning: library_budget_reached\n", stderr);
    return ferror(stdout) ? 1 : 0;
}

int main(int argc, char **argv)
{
    if (argc == 3 && !strcmp(argv[1], "list")) return list(argv[2]);
    if (argc < 2 || strcmp(argv[1], "render")) return usage();
    if (argc == 4) return render(argv[2], argv[3], 100);
    unsigned gain;
    if (argc == 6 && !strcmp(argv[2], "--gain") && gain_arg(argv[3], &gain))
        return render(argv[4], argv[5], gain);
    return usage();
}
