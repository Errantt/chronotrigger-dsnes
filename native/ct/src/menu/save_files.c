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

/* Not the original's: a saved game is never written over without a whole copy of it in the folder.
 *   .bak  the game as it was at this run's start, or before its first saving here
 *   .new  the engine's: what it was writing when the program or the computer was stopped
 *   game1-kept1.sav and so on: a file that this version cannot read, damaged or a later version's, before its place is
 *         used again. Nothing here ever deletes one */
static const char *const game_backups[SAVED_PLACES] = { "game1.bak", "game2.bak", "game3.bak" };
static const char *const games_left[SAVED_PLACES] = { "game1.sav.new", "game2.sav.new", "game3.sav.new" };
static const char common_backup[] = "common.bak", common_left[] = "common.sav.new";

bool saved_new_game_plus;
u8 saved_rounds;
u8 saved_last_place = NO_SAVED_PLACE;
static bool files_read;                 /* the files are read once in a run; from then on these are what they hold */
static SavedGame saved[SAVED_PLACES];
static u8 states[SAVED_PLACES];         /* SavedState */
static bool unreadable[SAVED_PLACES];   /* game_files has something else than a good game, which is to be kept */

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
    file->check = MenuSaveSum(&file->game, sizeof file->game);
    return SAVED_GOOD;
}

/* A later version's: nothing older is taken in its place, as if that were all there is. */
static bool is_later(const SavedGame *file, int bytes_read)
{
    enum { VERSIONS = 1000 };           /* a damaged file's number is hardly ever among them */

    return bytes_read >= (int)offsetof(SavedGame, game) && file->version > FILE_VERSION && file->version < VERSIONS;
}

static SavedState read_game(const char *name, SavedGame *file)
{
    memset(file, 0, sizeof *file);
    return state_of_file(file, nshvc_save_read(name, file, sizeof *file));
}

static u8 common_check(const SavedCommon *common)
{
    return (u8)~(common->new_game_plus ^ common->rounds ^ common->last_place);
}

static bool read_common(const char *name, SavedCommon *common)
{
    return nshvc_save_read(name, common, sizeof *common) == (int)sizeof *common && common->version == COMMON_VERSION
        && common->check == common_check(common);
}

/* What stands in the file afterwards is looked at: the engine does not tell of a full disk, or of a file that another
   program holds. A step ahead for the picture writes nothing, and takes it as done. */
static bool write_file(const char *name, const void *data, u32 size)
{
    enum { MOST = 4096 };
    static u8 back[MOST];

    if (nshvc_save_write(name, data, size) == 0 && (!language_own_frame()
        || (size < MOST && nshvc_save_read(name, back, MOST) == (int)size && memcmp(back, data, size) == 0))) {
        return true;
    }
    fprintf(stderr, "saves: %s could not be written\n", name);
    return false;
}

/* A game's file or its copy: of version 1 without the DS version's own places, so that older versions can read it. */
static bool write_game(const char *name, const SavedGame *file)
{
    static struct { u32 version, size, check; u8 game[OLD_GAME_BYTES]; } plain;

    if (file->game.extra[EXTRA_CHOSEN] != 0) {
        return write_file(name, file, sizeof *file);
    }
    plain.version = OLD_VERSION;
    plain.size = OLD_GAME_BYTES;
    saved_game_to_old(plain.game, &file->game);
    plain.check = MenuSaveSum(plain.game, OLD_GAME_BYTES);
    return write_file(name, &plain, sizeof plain);
}

/* A place's game: where its file is not good, what was left of the writing, or the copy. */
static void read_place(unsigned place)
{
    SavedGame *file = &saved[place];
    static SavedGame copy;
    int bytes_read;

    memset(file, 0, sizeof *file);
    bytes_read = nshvc_save_read(game_files[place], file, sizeof *file);
    states[place] = (u8)state_of_file(file, bytes_read);
    unreadable[place] = states[place] == SAVED_SPOILED;
    if (states[place] == SAVED_GOOD) {
        if (read_game(game_backups[place], &copy) != SAVED_GOOD || memcmp(&copy, file, sizeof copy) != 0) {
            (void)write_game(game_backups[place], file);
        }
        return;
    }
    if (is_later(file, bytes_read)) {
        return;
    }
    if (read_game(games_left[place], &copy) == SAVED_GOOD || read_game(game_backups[place], &copy) == SAVED_GOOD) {
        fprintf(stderr, "saves: %s is not good: its copy is used\n", game_files[place]);
        *file = copy;
        states[place] = SAVED_GOOD;
    }
}

static void read_files(void)
{
    SavedCommon common, copy;
    bool good;

    if (files_read) {
        return;
    }
    files_read = true;
    for (unsigned place = 0; place < SAVED_PLACES; place++) {
        read_place(place);
    }
    saved_new_game_plus = false;
    saved_rounds = 0;
    saved_last_place = NO_SAVED_PLACE;
    good = read_common(common_file, &common);
    if (good && (!read_common(common_backup, &copy) || memcmp(&copy, &common, sizeof copy) != 0)) {
        (void)nshvc_save_write(common_backup, &common, sizeof common);
    }
    if (good || read_common(common_left, &common) || read_common(common_backup, &common)) {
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

/* The file that cannot be read, under a name of its own. */
static bool keep_unreadable(unsigned place)
{
    enum { MOST = 1 << 16, KEPT = 99 };
    static u8 bytes[MOST], back[MOST];
    int size = nshvc_save_read(game_files[place], bytes, MOST);
    char name[32];

    if (size <= 0) {
        return true;
    }
    for (int n = 1; size < MOST && n <= KEPT; n++) {
        snprintf(name, sizeof name, "game%u-kept%d.sav", place + 1, n);
        if (nshvc_save_read(name, back, MOST) >= 0) {
            continue;
        }
        if (nshvc_save_write(name, bytes, (u32)size) == 0 && (!language_own_frame()
            || (nshvc_save_read(name, back, MOST) == size && memcmp(back, bytes, (size_t)size) == 0))) {
            return true;
        }
        break;
    }
    fprintf(stderr, "saves: %s cannot be read, and could not be kept\n", game_files[place]);
    return false;
}

/* Before a place's file is written over or deleted: what is in it is somewhere else too. */
static bool make_safe(unsigned place)
{
    static SavedGame copy;

    if (unreadable[place]) {
        if (!keep_unreadable(place)) {
            return false;
        }
        unreadable[place] = false;
    }
    return states[place] != SAVED_GOOD || read_game(game_backups[place], &copy) == SAVED_GOOD
        || write_game(game_backups[place], &saved[place]);
}

void saved_common_write(void)
{
    SavedCommon common = {
        .version = COMMON_VERSION, .new_game_plus = saved_new_game_plus, .rounds = saved_rounds,
        .last_place = saved_last_place
    }, copy;

    files_read = true;
    common.check = common_check(&common);
    if (!read_common(common_backup, &copy)) {
        (void)write_file(common_backup, &common, sizeof common);
    }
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
 * goes up by 1. If the file cannot be written, the game and the place stay as they were, and the file has the old game
 * again if that can be written.
 */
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
    if (!make_safe(place)) {
        return false;
    }
    if (!write_game(game_files[place], &file)) {
        if (states[place] == SAVED_GOOD) {
            (void)write_game(game_files[place], &saved[place]);
        } else {
            nshvc_save_delete(game_files[place]);
        }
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
static bool completed;                  /* the menus that were opened last are the save screen for that */
static bool with_dream;
static bool written;

bool MenuCompletionPossible(bool dream)
{
    bool possible = false;

    read_files();
    for (unsigned place = 0; place < SAVED_PLACES; place++) {
        possible = possible || (states[place] == SAVED_GOOD && saved[place].game.extra[EXTRA_CHOSEN] != 0);
    }
    with_dream = dream;
    return possible;
}

/* The player can leave that screen by the title or a quick save too, and then nobody comes by who could say that it is
   over. So it is said anew whenever the menus open: any other save screen saves the game that is played. */
void MenuCompletionOpens(bool for_that)
{
    completed = for_that;
    written = false;
}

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
    nshvc_save_delete(games_left[place]);
    nshvc_save_delete(game_backups[place]);
    if (!unreadable[place] || keep_unreadable(place)) {
        nshvc_save_delete(game_files[place]);
        unreadable[place] = false;
    }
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
