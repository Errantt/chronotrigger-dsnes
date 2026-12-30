/* setup.c: the player's files checked, and the game's data made of them (setup.h). */
#include "setup.h"

#include <stdlib.h>
#include <string.h>

#include "convert/convert.h"
#include "convert/ds.h"
#include "convert/movies.h"
#include "files.h"
#include "places.h"
#include "sums.h"               /* made with a release (release/dsnes): GAME_MD5, GAME_JAPANESE_MD5 with the picture of japanese.rom, and DS_EXTRA_MD5 */

enum { ROM_BYTES = CONVERT_ROM_BYTES, ROM_HEADER = 512, PART = 1 << 20 };

#define DISC_PROGRAM "SLUS_013.63"
#define DS_GAME "YQUE"
#define DS_TEXTS_MD5 "574b57a4793d2639ca0d19a250865b48"         /* ds_texts of the cartridge */
#define DS_PICTURE_MD5 "bddcb0fb600290b07b474a0fb0b87f76"       /* ds_end_picture */
#define JAPANESE_MD5 "9d56fb54af198d43dcd62550767999df"
#define MOVIES_MD5 "75b45b09e787623cda99259eeea8f614"           /* of all twelve, one behind the other */

/* The files of the data. */
#define GAME_DAT "game.dat"
#define STAMP "setup.txt"
#define WANTED "add-files.txt"          /* the player wants to add files */
static const char *const kept_name[SETUP_FILES] = { "american.rom", "ds.texts", NULL };
#define DS_PICTURE "ds.picture"         /* beside ds.texts */
#define DS_EXTRA "ds.extra"             /* as well, but not from versions up to 0.1.1 */
#define JAPANESE "japanese.rom"         /* of an older version (setup.h) */

/* ---- the player's files ---- */

static const struct { const char *name, *title, *adds, *md5; } k_file[SETUP_FILES] = {
    { "Chrono Trigger (USA)", "Chrono Trigger (USA): cartridge ROM",
      "Needed: the game itself.", "a2bc447961e52fd2227baed164f729dc" },
    { "Chrono Trigger (USA) (En,Fr) for the Nintendo DS", "Chrono Trigger DS (USA) (En,Fr): cartridge ROM",
      "Needed (.nds): the English script and the extra content.", "cb379392a800e236f80b55c84f123e99" },
    { "Final Fantasy Chronicles: Chrono Trigger (USA) (Rev 1)", "Final Fantasy Chronicles (USA, Rev 1): the Chrono Trigger disc",
      "If you have it (.bin): adds the movies of the PlayStation version, 290 MB.", "ea9a248a933657f72641eccb5b372413" },
};

const char *setup_file_title(int file) { return k_file[file].title; }
const char *setup_file_adds(int file) { return k_file[file].adds; }
const char *setup_file_md5(int file) { return k_file[file].md5; }
bool setup_file_needed(int file) { return file != SETUP_DISC; }

/* The MD5 of a whole file; false: it cannot be read, or this was cancelled. */
static bool md5_of_file(const char *path, char hex[33], void (*progress)(void *, double), void *ctx, volatile int *cancel)
{
    uint64_t size = su_file_size(path), at = 0;
    FILE *f = su_fopen(path, "rb");
    uint8_t *buf = malloc(PART), sum[16];
    su_md5 m;
    size_t n;
    bool ok = f != NULL && buf != NULL && size != 0;

    su_md5_init(&m);
    while (ok && (n = fread(buf, 1, PART, f)) > 0) {
        su_md5_update(&m, buf, n);
        at += n;
        if (progress != NULL) {
            progress(ctx, (double)at / (double)size);
        }
        ok = cancel == NULL || !*cancel;
    }
    ok = ok && at == size;
    if (f != NULL) {
        fclose(f);
    }
    free(buf);
    su_md5_final(&m, sum);
    su_md5_hex(sum, hex);
    return ok;
}

/* A cartridge's ROM without a copier's header: free() it. NULL: the file is none of this size. */
static uint8_t *read_rom(const char *path, bool *header)
{
    uint64_t size = su_file_size(path);
    size_t n = 0;
    uint8_t *p;

    *header = size == ROM_BYTES + ROM_HEADER;
    if ((size != ROM_BYTES && !*header) || (p = su_read_file(path, &n)) == NULL) {
        return NULL;
    }
    if (n != size) {
        free(p);
        return NULL;
    }
    if (*header) {
        memmove(p, p + ROM_HEADER, ROM_BYTES);
    }
    return p;
}

static bool rom_md5(const char *path, char hex[33], bool *header)
{
    uint8_t *rom = read_rom(path, header);

    if (rom != NULL) {
        su_md5_of(rom, ROM_BYTES, hex);
    }
    free(rom);
    return rom != NULL;
}

/* The PlayStation program on a disc's image; "": it is none. */
static void disc_program(const char *path, char out[64])
{
    FILE *f = su_fopen(path, "rb");

    if (f == NULL || !movies_disc_program(f, out, 64)) {
        out[0] = 0;
    }
    if (f != NULL) {
        fclose(f);
    }
}

static bool is_ds_game(const char *path)
{
    FILE *f = su_fopen(path, "rb");
    char code[5] = "";
    bool is = f != NULL && su_file_size(path) > (16 << 20) && ds_game(f, code) && strcmp(code, DS_GAME) == 0;

    if (f != NULL) {
        fclose(f);
    }
    return is;
}

int setup_file_of(const char *path)
{
    char is[64];
    bool header;

    if (rom_md5(path, is, &header)) {
        return strcmp(is, k_file[SETUP_US].md5) == 0 ? SETUP_US : -1;
    }
    disc_program(path, is);
    return strcmp(is, DISC_PROGRAM) == 0 ? SETUP_DISC : is_ds_game(path) ? SETUP_DS : -1;
}

/* The movies of a disc read through, a piece at a time, to files in `folder` ("<name>.new"), or to none if it is NULL; and
 * the sum of all. */
static bool read_movies(const char *path, const char *folder, char hex[33], void (*progress)(void *, double), void *ctx,
                        volatile int *cancel, char *error, size_t bytes)
{
    enum { SECTORS = 512 };
    FILE *disc = su_fopen(path, "rb"), *to = NULL;
    uint8_t *buf = malloc((size_t)SECTORS * MOVIE_SECTOR), sum[16];
    Movie movie[MOVIES];
    uint64_t total = 0, done = 0;
    bool ok = disc != NULL && buf != NULL && movies_find(disc, movie);
    su_md5 m;
    int i;

    su_md5_init(&m);
    if (ok) {
        total = movies_bytes(movie);
    } else {
        su_err(error, bytes, "The disc image has no movies that can be read.");
    }
    for (i = 0; ok && i < MOVIES; i++) {
        uint32_t left = movie[i].sectors;
        char name[SU_PATH], file[64];

        if (folder != NULL) {
            snprintf(file, sizeof file, "%s.new", movie[i].name);
            su_join(name, sizeof name, folder, file);
            to = su_fopen(name, "wb");
            if (to == NULL) {
                su_err(error, bytes, "%s cannot be written.", name);
                ok = false;
            }
        }
        ok = ok && su_seek(disc, (uint64_t)movie[i].first * MOVIE_SECTOR);
        while (ok && left != 0) {
            size_t n = (size_t)(left < SECTORS ? left : SECTORS) * MOVIE_SECTOR;

            if (cancel != NULL && *cancel) {
                ok = false;
            } else if (fread(buf, 1, n, disc) != n) {
                su_err(error, bytes, "The disc image ends too early, or cannot be read.");
                ok = false;
            } else if (to != NULL && fwrite(buf, 1, n, to) != n) {
                su_err(error, bytes, "%s cannot be written. Is there room left?", name);
                ok = false;
            } else {
                su_md5_update(&m, buf, n);
                left -= (uint32_t)(n / MOVIE_SECTOR);
                done += n;
                if (progress != NULL) {
                    progress(ctx, (double)done / (double)total);
                }
            }
        }
        if (to != NULL && fclose(to) != 0 && ok) {
            su_err(error, bytes, "%s cannot be written. Is there room left?", name);
            ok = false;
        }
        to = NULL;
    }
    if (disc != NULL) {
        fclose(disc);
    }
    free(buf);
    su_md5_final(&m, sum);
    su_md5_hex(sum, hex);
    return ok;
}

/* What a file that is neither a ROM nor a plain image of a disc is, when that can be told. */
static const char *other_kind(const char *path)
{
    static const struct { const char *is; size_t n; bool archive; } kind[] = {
        { "CISO", 4, false }, { "ZISO", 4, false }, { "MComprHD", 8, false }, { "ECM", 4, false }, { "\0PBP", 4, false },
        { "PK\3\4", 4, true }, { "7z\xbc\xaf", 4, true }, { "Rar!", 4, true }
    };
    uint8_t head[64] = { 0 };
    FILE *f = su_fopen(path, "rb");
    size_t n = f != NULL ? fread(head, 1, sizeof head - 1, f) : 0, i;

    if (f != NULL) {
        fclose(f);
    }
    for (i = 0; i < sizeof kind / sizeof kind[0]; i++) {
        if (n > 8 && memcmp(head, kind[i].is, kind[i].n) == 0) {
            return kind[i].archive ? "This is an archive. Unpack it and choose the file that is in it."
                                   : "This is a compressed disc image. Expand it to a .bin with the tool that made it, and choose that.";
        }
    }
    if (su_file_size(path) < 1 << 20 && strstr((char *)head, "FILE") != NULL && strstr((char *)head, "BINARY") != NULL) {
        return "This only says what is on the disc. Choose the .bin beside it.";
    }
    return NULL;
}

bool setup_check(const char *path, int file, SetupCheck *out, void (*progress)(void *, double), void *ctx, volatile int *cancel)
{
    char is[64] = "", why[256];
    const char *kind;
    bool header = false;
    int other;

    memset(out, 0, sizeof *out);
    if (!md5_of_file(path, out->md5, progress, ctx, cancel)) {
        out->md5[0] = 0;
        snprintf(out->note, sizeof out->note, "%s", cancel != NULL && *cancel ? "Not checked." : "The file could not be read.");
        return false;
    }
    if (strcmp(out->md5, k_file[file].md5) == 0) {
        return out->ok = true;
    }
    if (setup_file_needed(file) && rom_md5(path, is, &header) && strcmp(is, k_file[file].md5) == 0) {
        snprintf(out->note, sizeof out->note, "It has a copier's header, which is left out.");
        return out->ok = true;
    }
    if (strcmp(out->md5, JAPANESE_MD5) == 0 || strcmp(is, JAPANESE_MD5) == 0) {
        snprintf(out->note, sizeof out->note, "This is the Japanese version, which is not needed.");
        return false;
    }
    if ((kind = other_kind(path)) != NULL) {
        snprintf(out->note, sizeof out->note, "%s", kind);
        return false;
    }
    other = setup_file_of(path);
    if (file == SETUP_DISC && (other < 0 || other == SETUP_DISC)
        && read_movies(path, NULL, is, NULL, NULL, cancel, why, sizeof why) && strcmp(is, MOVIES_MD5) == 0) {
        snprintf(out->note, sizeof out->note, "It is another image of the disc, with the same movies on it.");
        return out->ok = true;
    }
    if (other >= 0 && other != file) {
        snprintf(out->note, sizeof out->note, "This is %s, which has a place of its own.", k_file[other].name);
    } else if (other == SETUP_DISC) {
        snprintf(out->note, sizeof out->note, "This is the right disc, but the image is damaged or was changed.");
    } else if (other == SETUP_DS) {
        snprintf(out->note, sizeof out->note, "This is the right game, but the copy is damaged or was changed.");
    } else {
        disc_program(path, is);
        if (is[0]) {
            snprintf(out->note, sizeof out->note, "This is another PlayStation disc (%s).", is);
        } else {
            snprintf(out->note, sizeof out->note, file == SETUP_DISC ? "This is not %s, or no raw image of it (.bin)."
                                                                     : "This is not %s, or it is a changed copy.", k_file[file].name);
        }
    }
    return false;
}

void setup_check_text(int file, const char *name, const SetupCheck *check, char *out, size_t bytes)
{
    snprintf(out, bytes, "Expected MD5     %s\nYour file's MD5  %s\n%s %s %s%s%s", k_file[file].md5,
             check->md5[0] ? check->md5 : "unknown", check->ok ? "\xE2\x9C\x93" : "\xE2\x9C\x97", name,
             check->ok ? "matches" : setup_file_needed(file) ? "does not match" : "does not match and is left out",
             check->note[0] ? ". " : "", check->note);
}

/* ---- what is there ---- */

/* The movies, as movies_find puts them (the game has the names in src/movie/movie_stream.c). */
static const struct { const char *name; uint32_t sectors; } k_movie[MOVIES] = {
    { "opening.str", 23480 }, { "robo.str", 3376 }, { "reptites.str", 5480 }, { "masamune.str", 9650 }, { "magus.str", 6976 },
    { "dactyls.str", 5300 }, { "epoch.str", 3500 }, { "ocean_palace.str", 7880 }, { "ending.str", 23928 },
    { "ending_last.str", 4700 }, { "ending_written.str", 23928 }, { "ending_last_written.str", 4700 }
};

typedef struct Found {
    bool ready;                         /* it is whole, and this version's */
    bool game;                          /* game.dat is this version's */
    const char *sum;                    /* and which: GAME_MD5 or GAME_JAPANESE_MD5 */
    bool japanese;                      /* japanese.rom, whole */
    bool older;                         /* another version made it, which did not take all of the DS version that this one needs */
    bool has[SETUP_FILES];              /* what each of the player's files gave, whole */
    bool had[SETUP_FILES];              /* it was there, whole or not */
} Found;

static Found own;                       /* setup_look's */
static char other_data[SU_PATH];        /* another copy's data that is to be taken, "" */
static bool other_failed;               /* that could not be copied: in this run the files are asked for instead */
static bool wanted;

static const char *stamp_text(const char *sum, bool movies, char out[256])
{
    snprintf(out, 256, SETUP_ID " 1\ngame.dat %s\nmovies %s\n", sum, movies ? "yes" : "no");
    return out;
}

static bool md5_is(const char *folder, const char *name, const char *md5)
{
    char path[SU_PATH], is[33];

    su_join(path, sizeof path, folder, name);
    return su_file_size(path) != 0 && md5_of_file(path, is, NULL, NULL, NULL) && strcmp(is, md5) == 0;
}

/* All twelve, one behind the other. */
static bool movies_are_right(const char *folder)
{
    uint8_t *buf = malloc(PART), sum[16];
    char path[SU_PATH], hex[33];
    bool ok = buf != NULL;
    su_md5 m;
    int i;

    su_md5_init(&m);
    for (i = 0; ok && i < MOVIES; i++) {
        FILE *f;
        size_t n;

        su_join(path, sizeof path, folder, k_movie[i].name);
        f = su_fopen(path, "rb");
        while (f != NULL && (n = fread(buf, 1, PART, f)) > 0) {
            su_md5_update(&m, buf, n);
        }
        ok = f != NULL && fclose(f) == 0;
    }
    free(buf);
    su_md5_final(&m, sum);
    su_md5_hex(sum, hex);
    return ok && strcmp(hex, MOVIES_MD5) == 0;
}

static Found examine(const char *folder)
{
    char path[SU_PATH], said[256] = "", text[256], *stamp;
    Found f = { 0 };
    const char *id;                     /* whose stamp it is: this version's, or from before the new name */
    bool stamped;
    size_t n = 0;
    int i, there = 0, right = 0;

    if (!su_is_dir(folder)) {
        return f;
    }
    su_join(path, sizeof path, folder, STAMP);
    stamp = su_file_size(path) < sizeof said ? su_read_file(path, &n) : NULL;
    if (stamp != NULL) {
        memcpy(said, stamp, n);
        said[n] = 0;
        free(stamp);
    }
    id = strncmp(said, SETUP_OLD_ID " ", sizeof SETUP_OLD_ID) == 0 ? SETUP_OLD_ID : SETUP_ID;
    stamped = strncmp(said, id, strlen(id)) == 0 && said[strlen(id)] == ' ';

    for (i = 0; i < SETUP_FILES; i++) {
        if (kept_name[i] != NULL) {
            su_join(path, sizeof path, folder, kept_name[i]);
            f.had[i] = su_exists(path);
            f.has[i] = f.had[i] && md5_is(folder, kept_name[i], i == SETUP_DS ? DS_TEXTS_MD5 : k_file[i].md5);
        }
    }
    f.japanese = md5_is(folder, JAPANESE, JAPANESE_MD5);
    su_join(path, sizeof path, folder, DS_EXTRA);
    f.older = stamped && f.has[SETUP_DS] && !su_exists(path) && strstr(said, GAME_MD5) == NULL && strstr(said, GAME_JAPANESE_MD5) == NULL;
    f.has[SETUP_DS] = f.has[SETUP_DS] && md5_is(folder, DS_EXTRA, DS_EXTRA_MD5)
        && (f.japanese || md5_is(folder, DS_PICTURE, DS_PICTURE_MD5));
    for (i = 0; i < MOVIES; i++) {
        su_join(path, sizeof path, folder, k_movie[i].name);
        there += su_exists(path);
        right += su_file_size(path) == (uint64_t)k_movie[i].sectors * MOVIE_SECTOR;
    }
    f.had[SETUP_DISC] = there != 0 || strstr(said, "movies yes") != NULL;
    f.has[SETUP_DISC] = right == MOVIES && (strstr(said, "movies yes") != NULL || movies_are_right(folder));

    f.sum = md5_is(folder, GAME_DAT, GAME_MD5) ? GAME_MD5 : md5_is(folder, GAME_DAT, GAME_JAPANESE_MD5) ? GAME_JAPANESE_MD5 : NULL;
    f.game = f.sum != NULL;
    f.ready = stamped && f.game && strcmp(said + strlen(id), stamp_text(f.sum, f.has[SETUP_DISC], text) + strlen(SETUP_ID)) == 0;
    return f;
}

/* Data can be made of it, with all that it had. */
static bool makes_all(const Found *f)
{
    return f->has[SETUP_US] && f->has[SETUP_DS] && (f->has[SETUP_DISC] || !f->had[SETUP_DISC]);
}

static bool nothing_of(const Found *f)
{
    int i;

    for (i = 0; i < SETUP_FILES; i++) {
        if (f->had[i]) {
            return false;
        }
    }
    return true;
}

int setup_look(void)
{
    char path[SU_PATH];
    const char *other;
    int i;

    if (setup_trouble() != NULL) {
        return SETUP_STUCK;
    }
    places_tidy_data();
    other_data[0] = 0;
    own = examine(setup_data());
    setup_data_path(WANTED, path, sizeof path);
    wanted = su_exists(path);
    if (own.ready) {
        return wanted ? SETUP_ASK : SETUP_READY;
    }
    if (makes_all(&own)) {
        return SETUP_RENEW;
    }
    for (i = 0; !other_failed && (other = places_other(i)) != NULL; i++) {
        Found f;

        su_join(path, sizeof path, other, "data");
        f = examine(path);
        if (f.ready || makes_all(&f)) {
            snprintf(other_data, sizeof other_data, "%s", path);
            return SETUP_RENEW;
        }
        /* An older version's in another folder: it is asked only for what that one has not. */
        if (nothing_of(&own) && f.older && f.has[SETUP_US]) {
            snprintf(other_data, sizeof other_data, "%s", path);
            own = f;
            return SETUP_ASK;
        }
    }
    return SETUP_ASK;
}

bool setup_has(int file) { return own.has[file]; }
bool setup_lost(int file) { return own.had[file] && !own.has[file]; }
bool setup_asked_for(void) { return wanted && own.ready; }

bool setup_can_go(const SetupChoice *choice)
{
    bool enough = true, any = false;
    int file;

    for (file = 0; file < SETUP_FILES; file++) {
        bool good = choice->chosen[file] && choice->check[file].ok;

        if (choice->checking[file]) {
            return false;
        }
        any |= good;
        enough &= good || own.has[file] || !setup_file_needed(file);
    }
    return enough && (any || !setup_asked_for());
}

bool setup_want_files(void)
{
    char path[SU_PATH];

    setup_data_path(WANTED, path, sizeof path);
    return su_write_file(path, "The next start asks for more files.\n", 36);
}

void setup_want_no_files(void)
{
    char path[SU_PATH];

    setup_data_path(WANTED, path, sizeof path);
    su_rmtree(path);
    wanted = false;
}

/* ---- the work ---- */
typedef struct Job {
    SetupProgress progress;
    void *ctx;
    volatile int *cancel;
    char *error;
    size_t bytes;
    double from, to;                    /* the part of the whole that is under way */
    const char *sum;                    /* of the game.dat that is there in the end */
} Job;

static void say(Job *job, double from, double to, const char *what)
{
    job->from = from;
    job->to = to;
    if (job->progress != NULL) {
        job->progress(job->ctx, from, what);
    }
}

static void further(void *ctx, double f)
{
    Job *job = ctx;

    if (job->progress != NULL) {
        job->progress(job->ctx, job->from + (job->to - job->from) * f, NULL);
    }
}

static bool cancelled(const Job *job) { return job->cancel != NULL && *job->cancel; }

static int converting(void *ctx, double f)
{
    further(ctx, f);
    return !cancelled(ctx);
}

/* "<name>.new" in the data's folder. */
static bool write_new(Job *job, const char *name, const void *p, size_t n)
{
    char path[SU_PATH], file[64];

    snprintf(file, sizeof file, "%s.new", name);
    setup_data_path(file, path, sizeof path);
    if (su_write_file(path, p, n) && su_file_size(path) == n) {
        return true;
    }
    su_err(job->error, job->bytes, "%s cannot be written. Is there room left?", path);
    return false;
}

/* What was written takes its place; one that was not written stays as it is. */
static bool put_in_place(Job *job, const char *name)
{
    char path[SU_PATH], made[SU_PATH], file[64];

    snprintf(file, sizeof file, "%s.new", name);
    setup_data_path(file, made, sizeof made);
    setup_data_path(name, path, sizeof path);
    if (!su_exists(made) || su_rename(made, path)) {
        return true;
    }
    su_err(job->error, job->bytes, "%s cannot be put in place.", path);
    return false;
}

static int drop_new(void *ctx, const char *path, const char *name)
{
    size_t n = strlen(name);

    (void)ctx;
    if (n > 4 && strcmp(name + n - 4, ".new") == 0) {
        su_rmtree(path);
    }
    return 1;
}

static bool finish(Job *job, bool movies)
{
    char path[SU_PATH], text[256];
    int i;

    setup_data_path(STAMP, path, sizeof path);
    su_rmtree(path);
    for (i = 0; i < SETUP_FILES; i++) {
        if (kept_name[i] != NULL && !put_in_place(job, kept_name[i])) {
            return false;
        }
    }
    if (!put_in_place(job, DS_PICTURE) || !put_in_place(job, DS_EXTRA)) {
        return false;
    }
    for (i = 0; i < MOVIES; i++) {
        if (!put_in_place(job, k_movie[i].name)) {
            return false;
        }
    }
    if (!put_in_place(job, GAME_DAT)) {
        return false;
    }
    /* What is not whole and was not given again goes: the stamp says no more of it. */
    for (i = 0; !movies && i < MOVIES; i++) {
        setup_data_path(k_movie[i].name, path, sizeof path);
        su_rmtree(path);
    }
    setup_want_no_files();
    stamp_text(job->sum, movies, text);
    return write_new(job, STAMP, text, strlen(text)) && put_in_place(job, STAMP);
}

static uint8_t *read_picture(FILE *f, size_t *n) { *n = DS_PICTURE_BYTES; return ds_end_picture(f); }
static uint8_t *read_extra(FILE *f, size_t *n) { return ds_extra(f, ds_extra_parts, ds_extra_count, n); }

/* What else is kept of the DS version, from the file that was chosen or from what is here; NULL: neither has it. */
static uint8_t *ds_part(Job *job, const char *const *files, const char *name, const char *md5, uint8_t *(*read)(FILE *, size_t *), size_t *n)
{
    const char *chosen = files != NULL && files[SETUP_DS] != NULL && files[SETUP_DS][0] ? files[SETUP_DS] : NULL;
    char path[SU_PATH], is[33];
    uint8_t *p = NULL;

    if (chosen != NULL) {
        FILE *f = su_fopen(chosen, "rb");

        p = f != NULL ? read(f, n) : NULL;
        if (f != NULL) {
            fclose(f);
        }
    } else {
        setup_data_path(name, path, sizeof path);
        p = su_read_file(path, n);
    }
    if (p != NULL) {
        su_md5_of(p, *n, is);
    }
    if (p == NULL || strcmp(is, md5) != 0 || (chosen != NULL && !write_new(job, name, p, *n))) {
        free(p);
        return NULL;
    }
    return p;
}

/* What is kept of one of the cartridges, from the file that was chosen or from what is here. */
static uint8_t *source(Job *job, const char *const *files, int file, size_t *n)
{
    const char *chosen = files != NULL && files[file] != NULL && files[file][0] ? files[file] : NULL;
    char path[SU_PATH], is[33];
    uint8_t *p = NULL;
    bool header;

    *n = ROM_BYTES;
    if (chosen == NULL) {
        setup_data_path(kept_name[file], path, sizeof path);
        p = own.has[file] ? su_read_file(path, n) : NULL;
        if (p == NULL && (setup_file_needed(file) || own.has[file])) {
            su_err(job->error, job->bytes, "%s has to be chosen.", k_file[file].name);
        }
        return p;
    }
    if (file == SETUP_DS) {
        FILE *f = su_fopen(chosen, "rb");

        p = f != NULL ? ds_texts(f, n) : NULL;
        if (f != NULL) {
            fclose(f);
        }
    } else {
        p = read_rom(chosen, &header);
    }
    if (p != NULL) {
        su_md5_of(p, *n, is);
    }
    if (p == NULL || strcmp(is, file == SETUP_DS ? DS_TEXTS_MD5 : k_file[file].md5) != 0) {
        su_err(job->error, job->bytes, "The file chosen for %s is not the right one any more, or cannot be read.", k_file[file].name);
        free(p);
        return NULL;
    }
    if (!write_new(job, kept_name[file], p, *n)) {
        free(p);
        return NULL;
    }
    return p;
}

static bool make_game(Job *job, const uint8_t *us, const uint8_t *jp, const uint8_t *ds, size_t ds_bytes, const uint8_t *picture,
                      const uint8_t *extra, size_t extra_bytes)
{
    size_t n = 0;
    uint8_t *data = convert_cartridges(us, jp, ds, ds_bytes, picture, extra, extra_bytes, &n, converting, job, job->error, job->bytes);
    char is[33];
    bool ok = false;

    if (data == NULL) {
        return false;
    }
    su_md5_of(data, n, is);
    job->sum = jp != NULL ? GAME_JAPANESE_MD5 : GAME_MD5;
    if (strcmp(is, job->sum) != 0) {
        su_err(job->error, job->bytes, "The data came out wrong (%s). Please report this.", is);
    } else {
        ok = write_new(job, GAME_DAT, data, n);
    }
    free(data);
    return ok;
}

static bool room_for(Job *job, uint64_t bytes)
{
    uint64_t there = su_free_space(setup_data());

    if (there == 0 || there >= bytes) {
        return true;
    }
    su_err(job->error, job->bytes, "There is not enough room: %lu MB are needed, and %lu MB are free.",
           (unsigned long)(bytes >> 20), (unsigned long)(there >> 20));
    return false;
}

static bool make(Job *job, const char *const *files, double from)
{
    const char *disc = files != NULL && files[SETUP_DISC] != NULL && files[SETUP_DISC][0] ? files[SETUP_DISC] : NULL;
    double most = disc != NULL ? from + (1 - from) * 0.4 : 1;
    size_t n = 0, ds_bytes = 0, picture_bytes = 0, extra_bytes = 0;
    uint8_t *us, *jp = NULL, *ds = NULL, *picture = NULL, *extra = NULL;
    char is[33], path[SU_PATH];
    bool ok;

    if (!su_mkdirs(setup_data())) {
        su_err(job->error, job->bytes, "The folder %s cannot be made.", setup_data());
        return false;
    }
    su_each_file(setup_data(), "", drop_new, NULL);
    if (!room_for(job, (disc != NULL ? (uint64_t)380 : 90) << 20)) {
        return false;
    }
    say(job, from, most, "Making the game's data from the ROMs");
    us = source(job, files, SETUP_US, &n);
    ok = us != NULL;
    if (ok) {
        ds = source(job, files, SETUP_DS, &ds_bytes);
        ok = ds != NULL;
    }
    if (ok) {
        picture = ds_part(job, files, DS_PICTURE, DS_PICTURE_MD5, read_picture, &picture_bytes);
        extra = ds_part(job, files, DS_EXTRA, DS_EXTRA_MD5, read_extra, &extra_bytes);
        if (own.japanese) {
            setup_data_path(JAPANESE, path, sizeof path);
            jp = su_read_file(path, &n);
        }
        ok = extra != NULL && (jp != NULL || picture != NULL);
        if (!ok) {
            su_err(job->error, job->bytes, "%s has to be chosen again, or there is no room left.", k_file[SETUP_DS].name);
        }
    }
    job->sum = own.sum;
    if (ok && !own.game) {
        ok = make_game(job, us, jp, ds, ds_bytes, picture, extra, extra_bytes);
    }
    free(us);
    free(jp);
    free(picture);
    free(extra);
    if (ok && disc != NULL) {
        say(job, most, 1, "Copying the movies from the disc");
        ok = read_movies(disc, setup_data(), is, further, job, job->cancel, job->error, job->bytes);
        if (ok && strcmp(is, MOVIES_MD5) != 0) {
            su_err(job->error, job->bytes, "The movies on the disc image are not as they should be.");
            ok = false;
        }
    }
    ok = ok && !cancelled(job) && finish(job, disc != NULL || own.has[SETUP_DISC]);
    free(ds);
    return ok;
}

/* All that the game needs is among the files that were chosen. */
static bool all_chosen(const char *const *files)
{
    int i;

    for (i = 0; files != NULL && i < SETUP_FILES; i++) {
        if (setup_file_needed(i) && (files[i] == NULL || files[i][0] == 0)) {
            return false;
        }
    }
    return files != NULL;
}

bool setup_work(const char *const files[SETUP_FILES], SetupProgress progress, void *ctx, volatile int *cancel, char *error,
                size_t bytes)
{
    Job job = { progress, ctx, cancel, error, bytes, 0, 1, NULL };
    bool there = su_is_dir(setup_data());
    double from = 0;
    bool ok = true;

    error[0] = 0;
    if (other_data[0]) {
        say(&job, 0, 0.9, "Copying the game's data from the version played last");
        ok = places_take_data(other_data, further, &job, cancel, error, bytes);
        if (ok) {
            own = examine(setup_data());
            from = 0.9;
            other_data[0] = 0;
        } else if (!cancelled(&job)) {
            other_failed = true;
            other_data[0] = 0;
            if (all_chosen(files)) {            /* it goes without */
                places_tidy_data();
                own = examine(setup_data());
                error[0] = 0;
                ok = true;
            }
        }
    }
    if (ok && (files != NULL || !own.ready)) {
        ok = make(&job, files, from);
    }
    if (ok) {
        own = examine(setup_data());
        ok = own.ready;
        if (!ok) {
            su_err(error, bytes, "The data in %s is not as it was written. Is the disk in order?", setup_data());
        }
    }
    if (!ok) {
        su_each_file(setup_data(), "", drop_new, NULL);
        if (!there) {
            su_rmtree(setup_data());
        }
        if (cancelled(&job)) {
            error[0] = 0;
        } else if (error[0] == 0) {
            su_err(error, bytes, "It could not be done.");
        }
        (void)setup_look();                     /* what is there now, for who tries again */
    } else if (progress != NULL) {
        progress(ctx, 1, NULL);
    }
    return ok;
}

/* ---- what the screens say ---- */
static bool only_older(void) { return own.older && own.has[SETUP_US] && !setup_lost(SETUP_DISC); }

const char *setup_ask_title(void) { return setup_asked_for() ? SETUP_ADD_TITLE : only_older() ? SETUP_OLDER_TITLE : SETUP_ASK_TITLE; }

const char *setup_ask_text(void)
{
    int file;

    if (setup_asked_for()) {
        return SETUP_ADD_TEXT;
    }
    if (only_older()) {
        return SETUP_OLDER_TEXT;
    }
    for (file = 0; file < SETUP_FILES; file++) {
        if (setup_lost(file)) {
            return SETUP_LOST_TEXT;
        }
    }
    return SETUP_ASK_TEXT;
}

void setup_saves_text(char *out, size_t bytes)
{
    if (setup_folder()[0] == 0) {
        snprintf(out, bytes, "Your saved games and the game's data are inside the app: deleting the app deletes them. Updates keep them.");
    } else if (setup_is_beside()) {
        snprintf(out, bytes, "Your saved games are in %s. Deleting the game's folder deletes them and the game's data, so keep a copy "
#ifdef __APPLE__
                 "of \"" SETUP_GAME " Data\" if you do.", setup_saves());
#else
                 "of \"saves\" if you do.", setup_saves());
#endif
    } else {
        snprintf(out, bytes, "The game's own folder cannot be written, so your saved games are in %s. Once the game is in a folder that can "
                 "be, they are copied there.", setup_saves());
    }
}
