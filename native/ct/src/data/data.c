/* data.c: game.dat read and its sections handed out (data.h). The file's form is written by tools/convert/pack.py. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "data/own_files.h"
#include "data/touch_texts.h"
#include "system/print.h"

enum { NAME_BYTES = 40, FORMAT = 2 };

/* Which language a section is for. */
enum { FOR_BOTH, FOR_ENGLISH, FOR_JAPANESE, FOR_RESTORED };

/* The sections begin at multiples of 16 bytes, and so does malloc's memory on every 64-bit system. */
_Static_assert(sizeof(void *) == 8, "a 64-bit system");

typedef struct FileHeader { char magic[8]; u32 format, none, sections, bytes; } FileHeader;
typedef struct SectionHeader { char name[NAME_BYTES]; u32 language, element, count, at, bytes; } SectionHeader;

static u8 *file;
static u32 file_bytes;
static const FileHeader *header;
static const SectionHeader *sections;
static u32 looked_at;                  /* the section found last: the next one that is asked for is mostly the next */
static u32 language;                   /* FOR_ENGLISH or FOR_JAPANESE: whose sections are found */
static u32 *restored;                  /* by section: the restored script's of the same name, or the section itself */
static bool japanese_there, restored_there, in_restored;

static _Noreturn void give_up(const char *what, const char *name)
{
    fprintf(stderr, "game.dat: %s%s%s\nMake it from your own cartridges with tools/convert.py.\n", what,
            name[0] ? ": " : "", name);
    exit(1);
}

static void read_file(void)
{
    static const char magic[8] = "CTDATA";
    OwnFile *from = own_file_open("game.dat");
    FileHeader first;

    if (from == NULL || own_file_read(from, &first, sizeof first) != sizeof first || memcmp(first.magic, magic, sizeof magic) != 0) {
        give_up("missing, or not this game's", "");
    }
    if (first.format != FORMAT) {
        give_up("made for another version of the game", "");
    }
    file = malloc(first.bytes);
    if (file == NULL) {
        give_up("no memory", "");
    }
    file_bytes = first.bytes;
    memcpy(file, &first, sizeof first);
    if (own_file_read(from, file + sizeof first, file_bytes - (u32)sizeof first) != file_bytes - sizeof first) {
        give_up("cut short", "");
    }
    own_file_close(from);
    header = (const FileHeader *)file;
    sections = (const SectionHeader *)(file + sizeof *header);
}

static void find_japanese(void)
{
    for (u32 n = 0; n < header->sections; n++) {
        japanese_there |= sections[n].language == FOR_JAPANESE;
    }
}

/* Each of the restored script's sections stands for the one that is found in English. */
static void find_restored(void)
{
    restored = malloc(header->sections * sizeof *restored);
    if (restored == NULL) {
        give_up("no memory", "");
    }
    for (u32 n = 0; n < header->sections; n++) {
        restored[n] = n;
        for (u32 own = 0; own < header->sections; own++) {
            if (sections[own].language == FOR_RESTORED && sections[n].language != FOR_JAPANESE
                && strncmp(sections[own].name, sections[n].name, NAME_BYTES) == 0) {
                restored[n] = own;
                restored_there = true;
            }
        }
    }
}

static const SectionHeader *find(const char *name)
{
    for (u32 i = 0; i < header->sections; i++) {
        u32 n = (looked_at + i) % header->sections;

        if ((sections[n].language == FOR_BOTH || sections[n].language == language)
            && strncmp(sections[n].name, name, NAME_BYTES) == 0) {
            looked_at = n;
            return &sections[in_restored ? restored[n] : n];
        }
    }
    give_up("a section is missing", name);
}

bool data_there(const char *name)
{
    for (u32 n = 0; n < header->sections; n++) {
        if ((sections[n].language == FOR_BOTH || sections[n].language == language)
            && strncmp(sections[n].name, name, NAME_BYTES) == 0) {
            return true;
        }
    }
    return false;
}

const void *data_section(const char *name, size_t size, u32 count, u32 *found)
{
    const SectionHeader *section = find(name);

    if (section->element != size || (count != 0 && section->count != count)
        || (uint64_t)section->element * section->count != section->bytes) {
        give_up("a section is not of the form the game expects", name);
    }
    if (found != NULL) {
        *found = section->count;
    }
    return file + section->at;
}

const void *data_section_of(bool japanese, const char *name, size_t size, u32 count)
{
    u32 present = language;
    bool present_restored = in_restored;
    const void *section;

    language = japanese ? FOR_JAPANESE : FOR_ENGLISH;
    in_restored = false;
    section = data_section(name, size, count, NULL);
    language = present;
    in_restored = present_restored;
    return section;
}

BlockSet data_blocks(const char *name, u32 count)
{
    char starts_name[NAME_BYTES + 8];
    BlockSet set;
    u32 starts;

    snprintf(starts_name, sizeof starts_name, "%s.starts", name);
    set.starts = data_section(starts_name, sizeof(u32), count == 0 ? 0 : count + 1, &starts);
    set.bytes = data_section(name, 1, 0, NULL);
    set.count = starts - 1;
    return set;
}

/* Every table that is not the same in both languages has its pointer set here; the others get the one they have. */
static void bind(void)
{
#define PART(name) data_bind_##name();
#define SOUND_PART(name)
#include "data/parts.h"
#undef PART
#undef SOUND_PART
    touch_texts_make();
}

/* The Japanese cartridge is not asked for any more, so only an older game.dat has that language. The DS version's own places come
   from its English release: with them there is nothing in Japanese for what they add. */
bool data_has(Language of)
{
    if (of == LANGUAGE_JAPANESE) {
        return japanese_there && !data_there("event_colours");
    }
    return of == LANGUAGE_RESTORED ? restored_there : of < LANGUAGES;
}

void data_language(Language of)
{
    language = of == LANGUAGE_JAPANESE ? FOR_JAPANESE : FOR_ENGLISH;
    in_restored = of == LANGUAGE_RESTORED && restored_there;
    bind();
}

/* The sound's tables are bound once, as they are read on the audio thread. They are the same in every language. */
void data_load(void)
{
    read_file();
    find_japanese();
    find_restored();
    language = FOR_ENGLISH;
#define PART(name)
#define SOUND_PART(name) data_bind_##name();
#include "data/parts.h"
#undef PART
#undef SOUND_PART
}

u32 data_size(void)
{
    return file_bytes;
}

const u8 *data_at(u32 place)
{
    return file + place;
}

bool data_holds(const u8 *at, u32 *place)
{
    uintptr_t from_start = (uintptr_t)at - (uintptr_t)file;

    *place = (u32)from_start;
    return from_start <= file_bytes;
}

u32 data_print(void)
{
    return print_of(file, file_bytes);
}
