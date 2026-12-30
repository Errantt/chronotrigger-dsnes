/* quick_save.c: the quick save: its file, and bringing it back (quick_save.h). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "field/field.h"
#include "menu/menu.h"
#include "menu/menu_saves.h"
#include "movie/movie.h"
#include "nshvc/nshvc.h"
#include "sound/message.h"
#include "sound/sound_state.h"
#include "system/language.h"
#include "system/print.h"
#include "system/quick_save.h"
#include "system/state.h"
#include "system/system.h"
#include "video/picture.h"
#include "world/world.h"

/* What any build can read. FILE_VERSION goes up when anything in it changes; one with the Game from before the DS version's
   own places has the same number and another size. */
enum { FILE_VERSION = 1 };
typedef struct QuickSave {
    u32 version, size;                  /* FILE_VERSION, and that of this record */
    u32 check;                          /* of all the bytes behind it */
    bool has_place;                     /* the party stood free, and game.arrival is where */
    u8 last_saved_place;                /* the saved game that was last saved or loaded */
    Game game;
} QuickSave;

/* And behind it the state, which only the build that made it can: first its own bytes, then the sound's. */
typedef struct StateHead {
    u32 program, data;                  /* the prints of the build and of its data */
    u32 state_bytes, sound_bytes;       /* no bytes of sound: it was not known */
    u32 print;                          /* of all the bytes behind it */
} StateHead;
typedef struct FileHead { QuickSave quick; StateHead state; } FileHead;
enum { STATE_AT = (sizeof(FileHead) + 15) / 16 * 16 };

static const char quick_file[] = "quick.sav";

static FileHead head;                   /* of the file that is there */
static bool there;                      /* and it is good */
static bool same_build;                 /* it has a state, which this build can load */
static bool wanted;                     /* its place is to be loaded as the game starts */
static u32 program, game_data;          /* this run's prints */

static u32 sum_of(const void *save, size_t size)
{
    enum { PRIME = 16777619 };
    const u8 *bytes = (const u8 *)save;
    u32 sum = 2166136261u;

    for (size_t i = offsetof(QuickSave, check) + sizeof(u32); i < size; i++) {
        sum = (sum ^ bytes[i]) * PRIME;
    }
    return sum;
}

/* One made before the DS version's own places were there (menu/save_old.c) becomes one of today's. Its state is another
   build's, so the place is what is left. */
static void renew_old(int bytes_read)
{
    typedef struct OldQuick {
        u32 version, size, check;
        bool has_place;
        u8 last_saved_place;
        _Alignas(u32) u8 game[OLD_GAME_BYTES];
    } OldQuick;
    static OldQuick old;
    QuickSave *quick = &head.quick;

    memcpy(&old, &head, sizeof old);
    if (bytes_read < (int)sizeof old || old.version != FILE_VERSION || old.size != sizeof old
        || old.check != sum_of(&old, sizeof old)) {
        return;
    }
    memset(&head, 0, sizeof head);
    quick->version = FILE_VERSION;
    quick->size = sizeof *quick;
    quick->has_place = old.has_place;
    quick->last_saved_place = old.last_saved_place;
    saved_game_from_old(&quick->game, old.game);
    quick->check = sum_of(quick, sizeof *quick);
}

static void read_head(void)
{
    const QuickSave *quick = &head.quick;
    int bytes;

    memset(&head, 0, sizeof head);
    bytes = nshvc_save_read(quick_file, &head, sizeof head);
    renew_old(bytes);
    there = bytes == (int)sizeof head && quick->version == FILE_VERSION && quick->size == sizeof *quick
        && quick->check == sum_of(quick, sizeof *quick);
    same_build = there && head.state.state_bytes != 0 && head.state.program == program && head.state.data == game_data;
}

void quick_save_start(void)
{
    program = program_print();
    game_data = data_print();
    read_head();
}

const Game *quick_save_game(void)
{
    return there ? &head.quick.game : NULL;
}

/* ---- making it ---- */

/* The record, whose bytes are all 0 before. Whoever has the screen knows whether the party stands free, and where. */
static void note_game(QuickSave *quick)
{
    const FrameWork *work = system_frame_work_now();

    quick->version = FILE_VERSION;
    quick->size = sizeof *quick;
    quick->last_saved_place = last_saved_place;
    quick->game = game;
    if (work != NULL && work->run == FieldFrameWork && !movie_shows() && FieldMayQuickSave()) {
        quick->has_place = true;
        FieldQuickNote(&quick->game);
    } else if (work != NULL && work->run == WorldFrameWork && !movie_shows() && WorldMayQuickSave()) {
        quick->has_place = true;
        WorldQuickNote(&quick->game);
    }
    quick->check = sum_of(quick, sizeof *quick);
}

/* All of a new file; gives back how many bytes it has, 0 if it cannot be made. */
static size_t make_file(u8 *file)
{
    FileHead made;
    size_t state = state_copy_size(), sound = sound_state_size();
    u8 *at = file + STATE_AT;

    memset(&made, 0, sizeof made);
    if (!state_copy(at)) {
        return 0;
    }
    if (!sound_state_copy(at + state)) {
        fprintf(stderr, "quick save: made without the sound\n");
        sound = 0;
    }
    note_game(&made.quick);
    made.state = (StateHead){
        .program = program, .data = game_data, .state_bytes = (u32)state, .sound_bytes = (u32)sound,
        .print = print_of(at, state + sound)
    };
    memcpy(file, &made, sizeof made);
    return STATE_AT + state + sound;
}

/* A file that this version cannot read, damaged or a later version's, gets a name of its own (quick-kept1.sav and so on):
   the pause screen shows none and does not ask. Nothing here ever deletes one. */
static bool keep_unreadable(void)
{
    enum { MOST = 1 << 26, KEPT = 99 };
    u8 first, *bytes, *back;
    int size;
    char name[32];
    bool kept = false;

    if (there || nshvc_save_read(quick_file, &first, 1) <= 0) {
        return true;
    }
    bytes = malloc(MOST);
    size = bytes != NULL ? nshvc_save_read(quick_file, bytes, MOST) : 0;
    back = size > 0 && size < MOST ? malloc((size_t)size + 1) : NULL;
    for (int n = 1; back != NULL && n <= KEPT; n++) {
        snprintf(name, sizeof name, "quick-kept%d.sav", n);
        if (nshvc_save_read(name, back, 1) < 0) {
            kept = nshvc_save_write(name, bytes, (u32)size) == 0 && nshvc_save_read(name, back, (u32)size + 1) == size
                && memcmp(back, bytes, (size_t)size) == 0;
            break;
        }
    }
    free(back);
    free(bytes);
    return kept;
}

/* What stands in the file afterwards is looked at, as that is what will be loaded. One that could not be written leaves
   the older one as it was. */
bool quick_save_make(void)
{
    if (!keep_unreadable()) {
        fprintf(stderr, "quick save: %s cannot be read, and could not be kept\n", quick_file);
        return false;
    }

    u8 *file = calloc(1, STATE_AT + state_copy_size() + sound_state_size());
    size_t bytes = file != NULL ? make_file(file) : 0;
    bool written = bytes != 0 && nshvc_save_write(quick_file, file, (u32)bytes) == 0;

    if (written) {
        read_head();
        written = there && memcmp(&head, file, sizeof head) == 0;
    }
    if (!written) {
        fprintf(stderr, "quick save: %s could not be written\n", quick_file);
    }
    free(file);
    return written;
}

/* ---- loading it ---- */

bool quick_save_can_load(void)
{
    return there && (same_build || head.quick.has_place);
}

/* The state in the place of the one there is. The saved games are not of it: they stay as they are now. The game is in
   the language it was in when the state was made, until it changes (language.h). */
static bool take_state(u8 *state, u8 *sound)
{
    if (sound != NULL && !sound_state_unpack(sound)) {
        return false;
    }
    if (!state_take(state, head.state.state_bytes)) {
        return false;
    }
    data_language(language_now);
    picture_came_back();
    saved_games_read_again();
    sound_state_take(sound);
    return true;
}

static bool load_state(void)
{
    size_t state = head.state.state_bytes, sound = head.state.sound_bytes, bytes = STATE_AT + state + sound;
    u8 *file;
    bool taken;

    if (sound != 0 && sound != sound_state_size()) {
        return false;
    }
    file = malloc(bytes);
    taken = file != NULL && nshvc_save_read(quick_file, file, (u32)bytes) == (int)bytes
        && memcmp(file, &head, sizeof head) == 0 && print_of(file + STATE_AT, state + sound) == head.state.print
        && take_state(file + STATE_AT, sound != 0 ? file + STATE_AT + state : NULL);
    free(file);
    return taken;
}

/* When the state is not good after all, the place still is. */
bool quick_save_load(void)
{
    if (same_build && load_state()) {
        return true;
    }
    if (!there || !head.quick.has_place) {
        return false;
    }
    wanted = true;
    system_restart();
    return true;
}

bool quick_save_return(void)
{
    if (!wanted) {
        return false;
    }
    wanted = false;
    game = head.quick.game;
    language_names_fit(&game);
    last_saved_place = head.quick.last_saved_place;
    play_time_stopped = false;
    SoundRequest(SOUND_MONO, game.settings.mono, 0, 0);
    return true;
}
