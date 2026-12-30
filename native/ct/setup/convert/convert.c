/* convert.c: game.dat made of its parts (convert.py), and the file's form (pack.py: merged and write). */
#include <stdio.h>
#include <stdlib.h>

#include "base.h"
#include "convert.h"
#include "convert_int.h"
#include "restored.h"
#include "the_end.h"

enum { FORMAT = 2, ALIGNMENT = 16, HEADER_BYTES = 24, ENTRY_BYTES = NAME_BYTES + 20 };
enum { BOTH, ENGLISH, JAPANESE, RESTORED };               /* which language a section is for */
enum { NO_LETTER = 0xFF };                      /* behind the names of the language that has the shorter ones */

typedef struct Part { const char *name; void (*build)(const Rom *rom, Pack *pack); } Part;
#define PART(name) { #name, build_##name },
#define SOUND_PART(name) PART(name)
static const Part parts[] = {
#include "data/parts.h"
};
#undef PART
#undef SOUND_PART

/* ---- what the versions share ---- */
typedef struct Names { char (*p)[NAME_BYTES]; int n, room; } Names;
static Names shared, shared_japanese;

static bool named(const Names *names, const char *name)
{
    int i;

    for (i = 0; i < names->n; i++) {
        if (strcmp(names->p[i], name) == 0) {
            return true;
        }
    }
    return false;
}

static void name_it(Names *names, const char *name)
{
    if (named(names, name)) {
        return;
    }
    if (names->n == names->room) {              /* (not of the arena: they outlive it) */
        int room = names->room ? names->room * 2 : 256;
        char (*wider)[NAME_BYTES] = realloc(names->p, (size_t)room * sizeof *wider);

        if (wider == NULL) {
            fail("there is not enough memory");
        }
        names->p = wider;
        names->room = room;
    }
    snprintf(names->p[names->n++], NAME_BYTES, "%s", name);
}

void share(const char *name) { name_it(&shared, name); }
void share_japanese(const char *name) { name_it(&shared_japanese, name); }

/* ---- how far it is ---- */
static convert_progress told;
static void *told_ctx;
static double done;

void breathe(void)
{
    if (told != NULL && !told(told_ctx, done)) {
        fail("it was cancelled");
    }
}

/* ---- the file ---- */
static void put_section(Bytes *table, Bytes *body, size_t first, u32 language, const Section *s, u32 element)
{
    char name[NAME_BYTES] = "";
    u32 i;

    if (element < s->element || (element > s->element && !(strlen(s->name) > 6 && strcmp(s->name + strlen(s->name) - 6, "_names") == 0))) {
        fail("%s: %u and %u bytes for each", s->name, (unsigned)s->element, (unsigned)element);
    }
    memcpy(name, s->name, strlen(s->name));
    put_bytes(table, name, sizeof name);
    put_u32(table, language);
    put_u32(table, element);
    put_u32(table, s->count);
    put_u32(table, (s64)(first + body->n));
    put_u32(table, (s64)s->count * element);
    if (element == s->element) {
        put_bytes(body, s->data, s->bytes);
    } else {
        for (i = 0; i < s->count; i++) {        /* a list of names, with room in each for more letters */
            u32 k;

            put_bytes(body, s->data + (size_t)i * s->element, s->element);
            for (k = s->element; k < element; k++) {
                put_u8(body, NO_LETTER);
            }
        }
    }
    put_zeros(body, (ALIGNMENT - body->n % ALIGNMENT) % ALIGNMENT);
}

static const Section *other_of(const Pack *pack, const char *name)
{
    int i;

    for (i = 0; i < pack->n; i++) {
        if (strcmp(pack->at[i].name, name) == 0) {
            return &pack->at[i];
        }
    }
    return NULL;
}

/* Of a section that is there for one language alone, or that both share, one: for BOTH, so that nothing of the other
 * name is found instead. */
static bool one_for_both(const Section *s, const Section *other)
{
    return other == NULL || named(&shared_japanese, s->name) || named(&shared, s->name)
        || (s->element == other->element && s->bytes == other->bytes && memcmp(s->data, other->data, s->bytes) == 0);
}

static uint8_t *written(const Pack *english, const Pack *japanese, const Pack *restored, size_t *bytes)
{
    Bytes table = { 0 }, body = { 0 }, head = { 0 };
    int count = restored->n, i;
    size_t first;
    uint8_t *file;

    for (i = 0; i < english->n; i++) {
        count += one_for_both(&english->at[i], other_of(japanese, english->at[i].name)) ? 1 : 2;
    }
    for (i = 0; i < japanese->n; i++) {
        count += other_of(english, japanese->at[i].name) == NULL;
    }
    first = (HEADER_BYTES + (size_t)count * ENTRY_BYTES + ALIGNMENT - 1) / ALIGNMENT * ALIGNMENT;
    for (i = 0; i < english->n; i++) {
        const Section *s = &english->at[i], *other = other_of(japanese, s->name);

        if (one_for_both(s, other)) {
            s = other != NULL && named(&shared_japanese, s->name) ? other : s;
            put_section(&table, &body, first, BOTH, s, s->element);
        } else {
            u32 element = MAX(s->element, other->element);

            put_section(&table, &body, first, ENGLISH, s, element);
            put_section(&table, &body, first, JAPANESE, other, element);
        }
    }
    for (i = 0; i < japanese->n; i++) {
        if (other_of(english, japanese->at[i].name) == NULL) {
            put_section(&table, &body, first, BOTH, &japanese->at[i], japanese->at[i].element);
        }
    }
    for (i = 0; i < restored->n; i++) {
        put_section(&table, &body, first, RESTORED, &restored->at[i], restored->at[i].element);
    }
    put_bytes(&head, "CTDATA\0", 8);
    put_u32(&head, FORMAT);
    put_u32(&head, 0);
    put_u32(&head, count);
    put_u32(&head, (s64)(first + body.n));
    put_bytes(&head, table.p, table.n);
    put_zeros(&head, first - head.n);
    *bytes = first + body.n;
    file = malloc(*bytes);
    if (file == NULL) {
        fail("there is not enough memory");
    }
    memcpy(file, head.p, first);
    memcpy(file + first, body.p, body.n);
    return file;
}

/* ---- */
static Pack packs[3];                           /* the American version's, the Japanese one's, the restored script's: here only the first */

uint8_t *convert_cartridges(const uint8_t *american, const uint8_t *japanese, const uint8_t *ds, size_t ds_bytes,
                            const uint8_t *ds_picture, const uint8_t *ds_extra, size_t ds_extra_bytes, size_t *bytes,
                            convert_progress progress, void *ctx, char *why, size_t why_bytes)
{
    const Rom roms[2] = { { american, false }, { japanese, true } };
    uint8_t *volatile file = NULL;
    volatile int i;

    told = progress;
    told_ctx = ctx;
    done = 0;
    if (setjmp(convert_failed) == 0) {
        for (i = 0; i < COUNT(parts); i++) {
            breathe();
            parts[i].build(&roms[0], &packs[0]);
            release(0);
            done = (i + 1) / (COUNT(parts) + 8.0);      /* (the last, the scenery beside the places, is the long one) */
        }
        breathe();
        if (japanese != NULL || ds_picture != NULL) {
            EndPicture picture = japanese != NULL ? the_end_of_japanese(&roms[1]) : the_end_of_ds(ds_picture);

            the_end_put(&packs[0], &picture);
            release(0);
        }
        file = written(&packs[0], &packs[1], &packs[2], bytes);
        if (ds != NULL) {                       /* the DS version's script takes the place of the American one's */
            Bytes texts = { 0 }, ours = official_build(file, *bytes, &packs[0], ds, ds_bytes, &texts);
            uint8_t *own;

            if (ds_extra != NULL) {             /* and its own places come behind the American one's */
                breathe();
                ours = extra_build(&ours, &texts, ds_extra, ds_extra_bytes);
            }
            own = malloc(ours.n);
            if (own == NULL) {
                fail("there is not enough memory");
            }
            memcpy(own, ours.p, ours.n);
            free(file);
            file = own;
            *bytes = ours.n;
            release(0);
        }
    } else {
        snprintf(why, why_bytes, "%s", convert_why);
        free(file);
        file = NULL;
    }
    pack_free(&packs[0]);
    pack_free(&packs[1]);
    pack_free(&packs[2]);
    free(shared.p);
    free(shared_japanese.p);
    memset(&shared, 0, sizeof shared);
    memset(&shared_japanese, 0, sizeof shared_japanese);
    convert_free_memory();
    return file;
}
