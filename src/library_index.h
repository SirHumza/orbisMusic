#ifndef ORBISMUSIC_LIBRARY_INDEX_H
#define ORBISMUSIC_LIBRARY_INDEX_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

enum {
    MUSIC_NAME_BYTES = 256,
    MUSIC_TITLE_BYTES = 160,
    MUSIC_SCAN_MAX = 4096,
    MUSIC_RESULTS_MAX = 1000,
    MUSIC_TAG_BYTES_MAX = 65536,
};

enum music_title_origin { MUSIC_TITLE_UNAVAILABLE, MUSIC_TITLE_FILENAME, MUSIC_TITLE_ID3 };
struct music_entry {
    char filename[MUSIC_NAME_BYTES]; /* Raw POSIX filename, relative to root. */
    char title[MUSIC_TITLE_BYTES]; /* Printable UTF-8 only; output needs escaping. */
    enum music_title_origin title_origin;
    time_t modified;
    uint64_t file_bytes;
    /* Duration is deliberately unknown until a decoder measures it. */
};
struct music_index_result {
    size_t visited;
    size_t count;
    size_t tag_bytes_read;
    bool stopped_at_budget;
};

/* Scan a single already-open directory, not its children. The caller owns root
 * and items; no ownership of root is transferred. On error returns -1 and sets
 * errno; partial results must not be used. Returns 0 with a sorted subset on
 * success. If stopped_at_budget is true, the subset may omit eligible files.
 * No links are opened, but callers must open root from a trusted path. */
int music_index(int root, struct music_entry *items, size_t capacity,
                size_t visit_limit, struct music_index_result *result);

#endif
