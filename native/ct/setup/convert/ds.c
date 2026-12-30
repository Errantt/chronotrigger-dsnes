/* ds.c: the files with the texts out of the DS version's cartridge (ds.py). They have names there (NitroFS). */
#include <stdlib.h>
#include <string.h>

#include "ds.h"
#include "../files.h"

enum { HEAD = 0x50, GAME_AT = 12, FILE_NAMES_AT = 0x40 };       /* in the head: the names' place and size, then the files' own */
enum { FOLDER = 0x80, LENGTH = 0x7F, NUMBER = 0x0FFF };
enum { MOST_NAMES = 1 << 20, MOST_FILES = 0x2000, MOST_BYTES = 8 << 20 };

typedef struct Names { uint8_t *p; uint32_t bytes; } Names;

static uint32_t half(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8; }
static uint32_t word(const uint8_t *p) { return half(p) | half(p + 2) << 16; }

static int read_at(FILE *rom, uint32_t at, void *to, size_t bytes)
{
    return su_seek(rom, at) && fread(to, 1, bytes, rom) == bytes;
}

int ds_game(FILE *rom, char code[5])
{
    memset(code, 0, 5);
    return read_at(rom, GAME_AT, code, 4);
}

/* The names of a folder from `at` on, and the number of the first file of it. 0: it is not there. */
static int folder(const Names *names, uint32_t number, uint32_t *at, uint32_t *file)
{
    if (number * 8 + 8 > names->bytes) {
        return 0;
    }
    *at = word(names->p + number * 8);
    *file = half(names->p + number * 8 + 4);
    return *at < names->bytes;
}

/* The folder of a name in another one. */
static int folder_in(const Names *names, uint32_t in, const char *name, uint32_t *number)
{
    uint32_t at, file, size;

    if (!folder(names, in, &at, &file)) {
        return 0;
    }
    for (; at < names->bytes && names->p[at]; at += 1 + size + (names->p[at] & FOLDER ? 2 : 0)) {
        size = names->p[at] & LENGTH;
        if (at + 3 + size > names->bytes) {
            return 0;
        }
        if (names->p[at] & FOLDER && size == strlen(name) && memcmp(names->p + at + 1, name, size) == 0) {
            *number = half(names->p + at + 1 + size) & NUMBER;
            return 1;
        }
    }
    return 0;
}

static void put_word(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v, p[1] = (uint8_t)(v >> 8), p[2] = (uint8_t)(v >> 16), p[3] = (uint8_t)(v >> 24);
}

/* All the files of a folder. */
static uint8_t *taken(FILE *rom, const Names *names, uint32_t in, uint32_t places, uint32_t places_bytes, size_t *bytes)
{
    uint32_t at, file, first, count = 0, size, total;
    uint8_t *out = NULL, *wider;

    if (!folder(names, in, &at, &file)) {
        return NULL;
    }
    first = at;
    for (; at < names->bytes && names->p[at]; at += 1 + size) {
        size = names->p[at];
        if (size & FOLDER || size >= DS_NAME_BYTES || at + 1 + size >= names->bytes) {
            return NULL;                                        /* (none is in it) */
        }
        count++;
    }
    total = 4 + count * DS_ENTRY_BYTES;
    if (count == 0 || count > MOST_FILES || (out = calloc(1, total)) == NULL) {
        return NULL;
    }
    put_word(out, count);
    for (at = first, count = 0; names->p[at]; at += 1 + size, count++, file++) {
        uint8_t place[8], *entry;
        uint32_t from, long_;

        size = names->p[at];
        if ((file + 1) * 8 > places_bytes || !read_at(rom, places + file * 8, place, sizeof place)) {
            break;
        }
        from = word(place);
        long_ = word(place + 4) - from;
        if (word(place + 4) < from || long_ > MOST_BYTES || total + long_ > MOST_BYTES
            || (wider = realloc(out, total + long_)) == NULL) {
            break;
        }
        out = wider;
        entry = out + 4 + count * DS_ENTRY_BYTES;
        memcpy(entry, names->p + at + 1, size);
        put_word(entry + DS_NAME_BYTES, total);
        put_word(entry + DS_NAME_BYTES + 4, long_);
        if (!read_at(rom, from, out + total, long_)) {
            break;
        }
        total += long_;
    }
    if (names->p[at]) {
        free(out);
        return NULL;
    }
    *bytes = total;
    return out;
}

uint8_t *ds_texts(FILE *rom, size_t *bytes)
{
    uint8_t head[HEAD], *out = NULL;
    uint32_t msg, big;
    Names names;

    if (!read_at(rom, 0, head, sizeof head)) {
        return NULL;
    }
    names.bytes = word(head + FILE_NAMES_AT + 4);
    if (names.bytes < 8 || names.bytes > MOST_NAMES || (names.p = malloc(names.bytes)) == NULL) {
        return NULL;
    }
    if (read_at(rom, word(head + FILE_NAMES_AT), names.p, names.bytes) && folder_in(&names, 0, "msg", &msg)
        && folder_in(&names, msg, "big", &big)) {
        out = taken(rom, &names, big, word(head + FILE_NAMES_AT + 8), word(head + FILE_NAMES_AT + 12), bytes);
    }
    free(names.p);
    return out;
}

/* ---- the picture ---- */

/* A whole file by its two folders and its name. */
static uint8_t *file_of(FILE *rom, const Names *names, const uint8_t *head, const char *const path[3], size_t *bytes)
{
    uint32_t in, at, file, size, from;
    uint8_t place[8], *out;

    if (!folder_in(names, 0, path[0], &in) || !folder_in(names, in, path[1], &in) || !folder(names, in, &at, &file)) {
        return NULL;
    }
    for (;; at += 1 + size, file++) {
        if (at >= names->bytes || (size = names->p[at]) == 0 || size & FOLDER || at + 1 + size >= names->bytes) {
            return NULL;                                        /* (no folder is in either) */
        }
        if (size == strlen(path[2]) && memcmp(names->p + at + 1, path[2], size) == 0) {
            break;
        }
    }
    if ((file + 1) * 8 > word(head + FILE_NAMES_AT + 12) || !read_at(rom, word(head + FILE_NAMES_AT + 8) + file * 8, place, sizeof place)) {
        return NULL;
    }
    from = word(place);
    if (word(place + 4) <= from || word(place + 4) - from > MOST_BYTES || (out = malloc(word(place + 4) - from)) == NULL) {
        return NULL;
    }
    *bytes = word(place + 4) - from;
    if (!read_at(rom, from, out, *bytes)) {
        free(out);
        return NULL;
    }
    return out;
}

enum { PACKED = 0x10 };                         /* the first byte of a file that is */

/* A packed file: groups of a byte of flags and eight items, highest bit first: 0 a byte as it is, 1 a
 * copy, two bytes: the length less 3, and how far back less 1. */
static uint8_t *unpacked(const uint8_t *p, size_t n, size_t *bytes)
{
    size_t at = 4, made = 0, wanted = n > 4 ? word(p) >> 8 : 0;
    uint8_t *out = wanted != 0 && wanted <= MOST_BYTES && p[0] == PACKED ? malloc(wanted) : NULL;
    int flags = 0, left = 0;

    while (out != NULL && made < wanted) {
        if (left-- == 0) {
            left = 7;
            flags = at < n ? p[at] : 0;
            at++;
        }
        if (at + (flags & 0x80 ? 1 : 0) >= n) {
            free(out);
            return NULL;
        }
        if (flags & 0x80) {
            size_t count = (p[at] >> 4) + 3, back = ((p[at] & 15u) << 8 | p[at + 1]) + 1u;

            at += 2;
            if (back > made) {
                free(out);
                return NULL;
            }
            for (; count != 0 && made < wanted; count--, made++) {
                out[made] = out[made - back];
            }
        } else {
            out[made++] = p[at++];
        }
        flags <<= 1;
    }
    *bytes = wanted;
    return out;
}

uint8_t *ds_end_picture(FILE *rom)
{
    enum { ART_HEAD = 8 };                      /* before the dots and the colours */
    static const struct { const char *path[3]; int art; size_t bytes; } part[] = {
        { { "Map", "Bg", "Bg_0211_ncg.bin" }, 1, DS_SHEET_BYTES }, { { "Map", "Bg", "Bg_0204_ncg.bin" }, 1, DS_SHEET_BYTES },
        { { "Map", "Bg", "Bg_0212_ncg.bin" }, 1, DS_SHEET_BYTES }, { { "PS_BIN", "ChipTable", "ChipTable_0054.dat" }, 0, DS_CELLS_BYTES },
        { { "Map", "Bg", "BgPlt_0088_ncl.bin" }, 1, DS_COLOURS_BYTES }
    };
    uint8_t head[HEAD], *out = calloc(1, DS_PICTURE_BYTES);
    size_t at = 0, i, n;
    Names names = { 0 };
    int ok = out != NULL && read_at(rom, 0, head, sizeof head);

    if (ok) {
        names.bytes = word(head + FILE_NAMES_AT + 4);
        ok = names.bytes >= 8 && names.bytes <= MOST_NAMES && (names.p = malloc(names.bytes)) != NULL
            && read_at(rom, word(head + FILE_NAMES_AT), names.p, names.bytes);
    }
    for (i = 0; ok && i < sizeof part / sizeof part[0]; at += part[i++].bytes) {
        uint8_t *file = file_of(rom, &names, head, part[i].path, &n), *whole = file;
        size_t skip = part[i].art ? ART_HEAD : 0;

        if (file != NULL && part[i].art && file[0] == PACKED) {
            whole = unpacked(file, n, &n);
            free(file);
        }
        ok = whole != NULL && n > skip;
        if (ok) {                               /* (a sheet that is not full has empty tiles behind it) */
            memcpy(out + at, whole + skip, n - skip < part[i].bytes ? n - skip : part[i].bytes);
        }
        free(whole);
    }
    free(names.p);
    if (!ok) {
        free(out);
        return NULL;
    }
    return out;
}
