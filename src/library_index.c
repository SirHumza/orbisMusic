#define _POSIX_C_SOURCE 200809L
#include "library_index.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static bool mp3_name(const char *s, size_t n)
{
    if (n <= 4) return false;
    s += n - 4;
    return s[0] == '.' && (s[1] == 'm' || s[1] == 'M') &&
        (s[2] == 'p' || s[2] == 'P') && s[3] == '3';
}

/* Printable UTF-8 without C0, DEL or C1 controls. Reject overlongs, surrogates
 * and code points beyond U+10FFFF. No malformed partial title is emitted. */
static bool usable_text(const unsigned char *s, size_t n, bool utf8)
{
    if (!n || n >= MUSIC_TITLE_BYTES) return false;
    for (size_t i = 0; i < n;) {
        const unsigned char a = s[i++];
        if (a >= 0x20 && a <= 0x7e) continue;
        if (!utf8) return false;
        uint32_t cp;
        size_t extra;
        if (a >= 0xc2 && a <= 0xdf) { cp = a & 0x1fU; extra = 1; }
        else if (a >= 0xe0 && a <= 0xef) { cp = a & 0x0fU; extra = 2; }
        else if (a >= 0xf0 && a <= 0xf4) { cp = a & 0x07U; extra = 3; }
        else return false;
        if (extra > n - i) return false;
        for (size_t j = 0; j < extra; ++j) {
            const unsigned char b = s[i++];
            if ((b & 0xc0U) != 0x80U) return false;
            cp = (cp << 6) | (b & 0x3fU);
        }
        if (cp < 0xa0 || (extra == 2 && cp < 0x800) ||
            (extra == 3 && cp < 0x10000) || cp > 0x10ffff ||
            (cp >= 0xd800 && cp <= 0xdfff)) return false;
    }
    return true;
}

/* No unbounded retries. Both offsets and bytes consumed stay in the prefix. */
static bool prefix_read(int fd, void *dst, size_t bytes, size_t at, size_t *used)
{
    if (at > MUSIC_TAG_BYTES_MAX || bytes > MUSIC_TAG_BYTES_MAX - at ||
        bytes > MUSIC_TAG_BYTES_MAX - *used) return false;
    ssize_t n = pread(fd, dst, bytes, (off_t)at);
    if (n > 0) *used += (size_t)n;
    return n >= 0 && (size_t)n == bytes;
}

static bool decode_size(const unsigned char *p, bool synchsafe, size_t *n)
{
    size_t value = 0;
    for (size_t i = 0; i < 4; ++i) {
        if (synchsafe && (p[i] & 0x80U)) return false;
        value = (value << (synchsafe ? 7 : 8)) | p[i];
    }
    *n = value;
    return true;
}

static bool frame_id(const unsigned char *p)
{
    for (size_t i = 0; i < 4; ++i) {
        if (!((p[i] >= 'A' && p[i] <= 'Z') || (p[i] >= '0' && p[i] <= '9')))
            return false;
    }
    return true;
}

/* Conservative ID3v2.3/2.4 subset: flags and transform layers are unsupported,
 * title only, ASCII for encoding 0 and validated UTF-8 for encoding 3. */
static bool title_id3(int fd, struct music_entry *entry, size_t *used)
{
    unsigned char h[10], text[MUSIC_TITLE_BYTES + 1];
    size_t len;
    if (!prefix_read(fd, h, sizeof h, 0, used) || memcmp(h, "ID3", 3) ||
        (h[3] != 3 && h[3] != 4) || h[5] != 0 ||
        !decode_size(h + 6, true, &len) ||
        len > MUSIC_TAG_BYTES_MAX - sizeof h ||
        len > entry->file_bytes - sizeof h) return false;
    const bool v4 = h[3] == 4;
    const size_t end = sizeof h + len;
    for (size_t at = sizeof h, checked = 0; end - at >= sizeof h && checked < 128; ++checked) {
        if (!prefix_read(fd, h, sizeof h, at, used) || !frame_id(h) ||
            !decode_size(h + 4, v4, &len)) return false;
        at += sizeof h;
        if (!len || len > end - at) return false;
        if (!memcmp(h, "TIT2", 4)) {
            if (h[8] || h[9] || len < 2 || len > sizeof text ||
                !prefix_read(fd, text, len, at, used)) return false;
            const size_t n = len - 1 - (text[len - 1] == 0);
            if ((text[0] != 0 && (!v4 || text[0] != 3)) ||
                !usable_text(text + 1, n, text[0] == 3)) return false;
            memcpy(entry->title, text + 1, n);
            entry->title[n] = '\0';
            return true;
        }
        at += len;
    }
    return false;
}

static int entry_cmp(const void *a, const void *b)
{
    return strcmp(((const struct music_entry *)a)->filename,
                  ((const struct music_entry *)b)->filename);
}

int music_index(int root, struct music_entry *items, size_t capacity,
                size_t visit_limit, struct music_index_result *result)
{
    if (!items || !result || !capacity || capacity > MUSIC_RESULTS_MAX ||
        !visit_limit || visit_limit > MUSIC_SCAN_MAX) { errno = EINVAL; return -1; }
    *result = (struct music_index_result){0};
    int cursor = openat(root, ".", O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (cursor < 0) return -1;
    DIR *dir = fdopendir(cursor);
    if (!dir) { int err = errno; close(cursor); errno = err; return -1; }
    int err = 0;
    while (result->visited < visit_limit && result->count < capacity) {
        errno = 0;
        struct dirent *next = readdir(dir);
        if (!next) { err = errno; break; }
        if (!strcmp(next->d_name, ".") || !strcmp(next->d_name, "..")) continue;
        ++result->visited;
        size_t n = strnlen(next->d_name, MUSIC_NAME_BYTES);
        if (n == MUSIC_NAME_BYTES || !mp3_name(next->d_name, n)) continue;
        struct stat sb;
        if (fstatat(root, next->d_name, &sb, AT_SYMLINK_NOFOLLOW) < 0 ||
            !S_ISREG(sb.st_mode)) continue;
        int fd = openat(root, next->d_name, O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) continue;
        struct stat opened;
        if (fstat(fd, &opened) < 0 || !S_ISREG(opened.st_mode) || opened.st_size < 0 ||
            sb.st_dev != opened.st_dev || sb.st_ino != opened.st_ino) {
            close(fd); continue;
        }
        struct music_entry *entry = &items[result->count++];
        *entry = (struct music_entry){0};
        memcpy(entry->filename, next->d_name, n + 1);
        entry->modified = opened.st_mtime;
        entry->file_bytes = (uint64_t)opened.st_size;
        size_t used = 0;
        if (entry->file_bytes >= 10 && title_id3(fd, entry, &used)) {
            entry->title_origin = MUSIC_TITLE_ID3;
        } else if (usable_text((const unsigned char *)entry->filename, n - 4, true)) {
            memcpy(entry->title, entry->filename, n - 4);
            entry->title_origin = MUSIC_TITLE_FILENAME;
        }
        result->tag_bytes_read += used;
        close(fd);
    }
    result->stopped_at_budget = result->visited == visit_limit || result->count == capacity;
    if (closedir(dir) < 0 && !err) err = errno;
    if (err) { errno = err; return -1; }
    qsort(items, result->count, sizeof *items, entry_cmp);
    return 0;
}
