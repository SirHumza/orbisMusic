#define _POSIX_C_SOURCE 200809L
#include "../src/library_index.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void file(int root, const char *path, const void *buf, size_t n)
{
    const int fd = openat(root, path, O_WRONLY | O_CREAT | O_EXCL, 0600);
    assert(fd >= 0);
    if (n) assert(write(fd, buf, n) == (ssize_t)n);
    assert(close(fd) == 0);
}

static struct music_entry mass[MUSIC_RESULTS_MAX];

static void scale(int root)
{
    char path[40];
    assert(mkdirat(root, "large", 0700) == 0);
    const int sub = openat(root, "large", O_RDONLY | O_DIRECTORY);
    assert(sub >= 0);
    for (size_t i = 0; i < MUSIC_RESULTS_MAX; ++i) {
        assert(snprintf(path, sizeof path, "track%04zu.mp3", i) > 0);
        file(sub, path, NULL, 0);
    }
    struct music_index_result v;
    assert(music_index(sub, mass, MUSIC_RESULTS_MAX, MUSIC_SCAN_MAX, &v) == 0);
    assert(v.visited == MUSIC_RESULTS_MAX && v.count == MUSIC_RESULTS_MAX);
    assert(v.stopped_at_budget && v.tag_bytes_read == 0);
    for (size_t i = 0; i < v.count; ++i) {
        assert(snprintf(path, sizeof path, "track%04zu.mp3", i) > 0);
        assert(!strcmp(mass[i].filename, path));
        assert(unlinkat(sub, path, 0) == 0);
    }
    assert(close(sub) == 0);
    assert(unlinkat(root, "large", AT_REMOVEDIR) == 0);
}

int main(void)
{
    char tmp[] = "/tmp/music-index.XXXXXX";
    assert(mkdtemp(tmp));
    const int root = open(tmp, O_RDONLY | O_DIRECTORY);
    assert(root >= 0);
    const unsigned char valid[] = {
        'I','D','3',4,0,0,0,0,0,15, 'T','I','T','2',0,0,0,5,0,0, 3,'H',0xc3,0xa9,0
    };
    unsigned char bad[sizeof valid];
    memcpy(bad, valid, sizeof bad);
    bad[23] = 0x7f;
    const unsigned char huge[] = {'I','D','3',3,0,0,0,4,0,0};
    file(root, "a.MP3", valid, sizeof valid);
    file(root, "b.mp3", bad, sizeof bad);
    file(root, "c.mp3", huge, sizeof huge);
    file(root, "d.mp3", valid, sizeof valid - 1);
    file(root, "not-music.png", valid, sizeof valid);
    file(root, "x\xff.mp3", NULL, 0);
    assert(symlinkat("a.MP3", root, "link.mp3") == 0);
    assert(mkfifoat(root, "pipe.mp3", 0600) == 0);
    assert(mkdirat(root, "nested.mp3", 0700) == 0);
    const int child = openat(root, "nested.mp3", O_RDONLY | O_DIRECTORY);
    assert(child >= 0);
    file(child, "hidden.mp3", valid, sizeof valid);

    struct music_entry entries[8];
    struct music_index_result v;
    assert(music_index(root, entries, 8, 40, &v) == 0);
    assert(v.visited == 9 && v.count == 5 && !v.stopped_at_budget);
    assert(v.tag_bytes_read == 70);
    assert(!strcmp(entries[0].filename, "a.MP3"));
    assert(entries[0].title_origin == MUSIC_TITLE_ID3);
    assert(!strcmp(entries[0].title, "H\xc3\xa9"));
    assert(entries[0].file_bytes == sizeof valid);
    assert(entries[1].title_origin == MUSIC_TITLE_FILENAME);
    assert(!strcmp(entries[1].title, "b"));
    assert(entries[2].title_origin == MUSIC_TITLE_FILENAME);
    assert(entries[3].title_origin == MUSIC_TITLE_FILENAME);
    assert(entries[4].title_origin == MUSIC_TITLE_UNAVAILABLE);
    assert(entries[4].title[0] == '\0');
    assert(music_index(root, entries, 8, 2, &v) == 0);
    assert(v.visited == 2 && v.count <= 2 && v.stopped_at_budget);
    assert(music_index(root, entries, 1, 40, &v) == 0);
    assert(v.count == 1 && v.stopped_at_budget);
    assert(music_index(root, entries, 0, 1, &v) == -1 && errno == EINVAL);
    assert(music_index(-1, entries, 1, 1, &v) == -1 && errno == EBADF);

    assert(unlinkat(child, "hidden.mp3", 0) == 0);
    assert(close(child) == 0);
    assert(unlinkat(root, "nested.mp3", AT_REMOVEDIR) == 0);
    const char *names[] = {"a.MP3", "b.mp3", "c.mp3", "d.mp3", "not-music.png",
                           "x\xff.mp3", "link.mp3", "pipe.mp3"};
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
        assert(unlinkat(root, names[i], 0) == 0);
    scale(root);
    assert(close(root) == 0);
    assert(rmdir(tmp) == 0);
    puts("Library index passed (bounded tags, limits, links/FIFO, 1000-file scan)");
    return 0;
}
