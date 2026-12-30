/* save_files.c: the three saved games: writing, reading, checking and deleting them, and the new game that begins with
   an old one's things. */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "menu/menu_gear.h"
#include "menu/menu_saves.h"
#include "system/language.h"

/* A saved game is a file of its own: `game` as it stands, and in front of it what tells a good one. FILE_VERSION goes
   up when Game changes. Those of version 1 are read too (save_old.c); a file is only written when the player saves. */
enum { FILE_VERSION = 2, OLD_VERSION = 1, COMMON_VERSION = 1 };
typedef struct SavedGame {
    u32 version, size;                  /* FILE_VERSION, and that of Game */
    u32 check;                          /* of the bytes of `game` */
    Game game;
} SavedGame;

/* What is kept beside them. */
typedef struct SavedCommon {
    u32 version;
    u8 new_game_plus, rounds, last_place;
    u8 check;                           /* the three before it, xored, and turned over */
} SavedCommon;

static const char *const game_files[SAVED_PLACES] = { "game1.sav", "game2.sav", "game3.sav" };
static const char common_file[] = "common.sav";

bool saved_new_game_plus;
u8 saved_rounds;
u8 saved_last_place = NO_SAVED_PLACE;
static bool files_read;                 /* the files are read once in a run; from then on these are what they hold */
static SavedGame saved[SAVED_PLACES];
static u8 states[SAVED_PLACES];         /* SavedState */

/*
 * @routine FF:FBE7 MenuSaveSum
 * WHAT IT DOES: Makes one number of a saved game's bytes, that tells a good one from a bad one.
 */
static u32 MenuSaveSum(const void *of, size_t size)
{
    enum { PRIME = 16777619 };
    const u8 *bytes = (const u8 *)of;
    u32 sum = 2166136261u;

    for (size_t i = 0; i < size; i++) {
        sum = (sum ^ bytes[i]) * PRIME;
    }
    return sum;
}

/* A good one of version 1 becomes one of today's. */
static bool renewed(SavedGame *file, int bytes_read)
{
    enum { FRONT = offsetof(SavedGame, game) };
    static Game made;

    if (bytes_read != FRONT + OLD_GAME_BYTES || file->version != OLD_VERSION || file->size != OLD_GAME_BYTES
        || file->check != MenuSaveSum(&file->game, OLD_GAME_BYTES)) {
        return false;
    }
    saved_game_from_old(&made, &file->game);
    *file = (SavedGame){ FILE_VERSION, sizeof made, MenuSaveSum(&made, sizeof made), made };
    return true;
}

static SavedState state_of_file(SavedGame *file, int bytes_read)
{
    if (renewed(file, bytes_read)) {
        return SAVED_GOOD;
    }
    if (bytes_read <= 0) {
        return SAVED_NEVER;
    }
    if (bytes_read != (int)sizeof *file || file->version != FILE_VERSION || file->size != sizeof file->game
        || file->check != MenuSaveSum(&file->game, sizeof file->game)) {
        return SAVED_SPOILED;
    }
    file->game.extra[EXTRA_CHOSEN] = 1;
    return SAVED_GOOD;
}

static u8 common_check(const SavedCommon *common)
{
    return (u8)~(common->new_game_plus ^ common->rounds ^ common->last_place);
}

static void read_files(void)
{
    SavedCommon common;

    if (files_read) {
        return;
    }
    files_read = true;
    memset(saved, 0, sizeof saved);
    for (unsigned place = 0; place < SAVED_PLACES; place++) {
        int bytes_read = nshvc_save_read(game_files[place], &saved[place], sizeof saved[place]);

        states[place] = (u8)state_of_file(&saved[place], bytes_read);
    }
    saved_new_game_plus = false;
    saved_rounds = 0;
    saved_last_place = NO_SAVED_PLACE;
    if (nshvc_save_read(common_file, &common, sizeof common) == (int)sizeof common && common.version == COMMON_VERSION
        && common.check == common_check(&common)) {
        saved_new_game_plus = common.new_game_plus != 0;
        saved_rounds = common.rounds;
        saved_last_place = common.last_place < SAVED_PLACES ? common.last_place : NO_SAVED_PLACE;
    }
}

/* A quick save has the state of the time it was made; the files have what is true now. */
void saved_games_read_again(void)
{
    files_read = false;
    read_files();
}

static bool write_file(const char *name, const void *data, u32 size)
{
    if (nshvc_save_write(name, data, size) != 0) {
        fprintf(stderr, "saves: %s could not be written\n", name);
        return false;
    }
    return true;
}

void saved_common_write(void)
{
    SavedCommon common = {
        .version = COMMON_VERSION, .new_game_plus = saved_new_game_plus, .rounds = saved_rounds,
        .last_place = saved_last_place
    };

    files_read = true;
    common.check = common_check(&common);
    (void)write_file(common_file, &common, sizeof common);
}

/*
 * @routine FF:F9C4 MenuSaveCheck
 * WHAT IT DOES: Tells whether a place has a saved game, and whether that is whole.
 */
SavedState MenuSaveCheck(unsigned place)
{
    read_files();
    return (SavedState)states[place];
}

/*
 * @routine FF:F9FB MenuSaveWrite
 * WHAT IT DOES: Saves the game in a place, and notes that place as the last one used.
 * HOW: Counts how often it was saved, up to 65535. When the game has been finished as often as any one here, that count
 * goes up by 1. If the file cannot be written, the game and the place stay as they were.
 */
static bool write_game(unsigned place, const SavedGame *file)
{
    static struct { u32 version, size, check; u8 game[OLD_GAME_BYTES]; } plain;

    if (file->game.extra[EXTRA_CHOSEN] != 0) {
        return write_file(game_files[place], file, sizeof *file);
    }
    plain.version = OLD_VERSION;
    plain.size = OLD_GAME_BYTES;
    saved_game_to_old(plain.game, &file->game);
    plain.check = MenuSaveSum(plain.game, OLD_GAME_BYTES);
    return write_file(game_files[place], &plain, sizeof plain);
}

bool MenuSaveWrite(unsigned place)
{
    enum { MOST_SAVES = 0xFFFF };
    static SavedGame file;

    read_files();
    file = (SavedGame){ .version = FILE_VERSION, .size = sizeof game, .game = game };
    if (file.game.times_saved < MOST_SAVES) {
        file.game.times_saved++;
    }
    file.check = MenuSaveSum(&file.game, sizeof file.game);
    if (!write_game(place, &file)) {
        return false;
    }
    game.times_saved = file.game.times_saved;
    saved[place] = file;
    states[place] = SAVED_GOOD;
    last_saved_place = saved_last_place = (u8)place;
    if (saved_rounds == game.rounds_finished) {
        saved_rounds++;
    }
    saved_common_write();
    return true;
}

/*
 * WHAT IT DOES: Notes in a saved game that it was played to its end, as the DS version does: the vortexes are open in it
 *   from now on, and behind the Dream Devourer there is the Dreamseeker, unless it is there already.
 */
static bool completed;                  /* the save screen is open for that */
static bool with_dream;
static bool written;

bool MenuCompletionBegin(bool dream)
{
    read_files();
    for (unsigned place = 0; place < SAVED_PLACES; place++) {
        completed = completed || (states[place] == SAVED_GOOD && saved[place].game.extra[EXTRA_CHOSEN] != 0);
    }
    with_dream = dream;
    written = false;
    return completed;
}

void MenuCompletionEnd(void) { completed = false; }
bool MenuCompletionOpen(void) { return completed; }
bool MenuCompletionDone(void) { return written; }

static bool has_item(u16 item)
{
    for (unsigned n = 0; n < CHARACTERS; n++) {
        if (game.characters[n].weapon == item) {
            return true;
        }
    }
    return MenuCountItem(item) != 0;
}

bool MenuCompletionWrite(unsigned place)
{
    enum { STORY_VORTEXES = 0x1FB, VORTEXES = 0x01 | 0x04 | 0x40, DREAMSEEKER = 262 };

    if (saved[place].game.extra[EXTRA_CHOSEN] == 0) {     /* that game is without them */
        return false;
    }
    MenuSaveRead(place);
    game.story[STORY_VORTEXES] |= VORTEXES;
    if (with_dream && !has_item(DREAMSEEKER)) {
        MenuBagAdd(DREAMSEEKER, 1);
    }
    written = MenuSaveWrite(place);
    return written;
}

/*
 * @routine FF:FAA3 MenuSaveRead
 * WHAT IT DOES: Loads the saved game of a place. Its names are in the present language afterwards.
 */
void MenuSaveRead(unsigned place)
{
    read_files();
    game = saved[place].game;
    language_names_fit(&game);
    last_saved_place = (u8)place;
}

void MenuSaveDelete(unsigned place)
{
    read_files();
    nshvc_save_delete(game_files[place]);
    memset(&saved[place], 0, sizeof saved[place]);
    states[place] = SAVED_NEVER;
}

/* Everybody wears what they have at the beginning of the game, and the bag has what they wore. */
static void put_on_first_gear(void)
{
    static const u8 order[WORN_PLACES] = { CLASS_WEAPON, CLASS_ACCESSORY, CLASS_ARMOUR, CLASS_HELMET };

    for (u8 character = CHARACTERS; character-- > 0;) {
        Character first = start_characters[character];

        for (unsigned n = character == AYLA ? 1 : 0; n < WORN_PLACES; n++) {
            u16 item = *worn_item(&first, (ItemClass)order[n]);

            if (item != 0) {
                MenuEquipForField(item, character);
            }
        }
    }
}

/*
 * @routine FF:FAED MenuSaveReadNewGame
 * WHAT IT DOES: Takes a finished game's things for a new game that begins with them: the bag, the characters with all
 * they can and their names, the money, and who has been taught magic.
 * HOW: Everybody puts on the gear of the first beginning, and hit points and magic points are filled. The things that
 * belong to the story are taken out of the bag.
 */
void MenuSaveReadNewGame(unsigned place)
{
    enum { SONG_FLAGS = 0x10 };
    const Game *from = &saved[place].game;

    read_files();
    memcpy(game.bag_items, from->bag_items, sizeof game.bag_items);
    memcpy(game.bag_counts, from->bag_counts, sizeof game.bag_counts);
    memcpy(game.characters, from->characters, sizeof game.characters);
    memcpy(game.techniques_counted, from->techniques_counted, sizeof game.techniques_counted);
    memcpy(game.techniques, from->techniques, sizeof game.techniques);
    memcpy(game.accessories_worn, from->accessories_worn, sizeof game.accessories_worn);
    memcpy(game.names, from->names, sizeof game.names);
    memcpy(game.other_names, from->other_names, sizeof game.other_names);
    game.names_japanese = from->names_japanese;
    language_names_fit(&game);
    game.money = from->money;
    game.story[STORY_MAGIC_TAUGHT] = from->story[STORY_MAGIC_TAUGHT];

    put_on_first_gear();
    MenuFillHitPoints();
    MenuFillMagicPoints();
    for (unsigned n = 0; n < BAG_PLACES; n++) {
        if (game.bag_items[n] < ITEMS && (item_facts[game.bag_items[n]].flags & ITEM_OF_THE_STORY) != 0) {
            game.bag_items[n] = 0;
            game.bag_counts[n] = 0;
        }
    }
    game.story[STORY_SONG_FLAGS] = SONG_FLAGS;
}

/* Without the DS version's places nothing leads to them, and a finished game's things from there stay behind. */
void MenuExtraChoose(bool wanted)
{
    enum { STORY_VORTEX_SCENES = 0x1FA, STORY_VORTEXES = 0x1FB, DS_ITEMS = 256 };

    game.extra[EXTRA_CHOSEN] = wanted;
    if (wanted) {
        return;
    }
    game.story[STORY_VORTEX_SCENES] = 0;
    game.story[STORY_VORTEXES] = 0;
    for (unsigned n = 0; n < BAG_PLACES; n++) {
        if (game.bag_items[n] >= DS_ITEMS) {
            game.bag_items[n] = 0;
            game.bag_counts[n] = 0;
        }
    }
}

/* ---- for the pause screen ---- */

bool MenuSavedGameThere(unsigned place)
{
    return place < SAVED_PLACES && MenuSaveCheck(place) == SAVED_GOOD;
}

/* With the names in the present language. */
const Game *MenuSavedGame(unsigned place)
{
    if (!MenuSavedGameThere(place)) {
        return NULL;
    }
    language_names_fit(&saved[place].game);
    return &saved[place].game;
}
