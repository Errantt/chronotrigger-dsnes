/* setup.h: a release's first launch: the game's data made from the player's own copies of the game.
 *
 * A release is the finished game with none of the cartridges' data in it. The first time it is started it asks for the
 * player's files, checks each by MD5, and makes its data folder of them, in its own process:
 *
 *   game.dat                  what the game loads, the same bytes on every system (convert/)
 *   opening.str ...           the PlayStation version's movies, if its disc was given
 *   american.rom              the cartridge, and
 *   ds.texts ds.picture       of the DS version's its texts, one picture,
 *   ds.extra                  and what its own places are made of: with the cartridge all that game.dat is made of
 *   japanese.rom              only from versions up to 0.1.1, which asked for that cartridge too. It stays, and that picture is
 *                             taken from it instead
 *   setup.txt                 which game.dat it is and what else is there: written last, so a folder without it is not whole
 *
 * The player's files are not needed after that. A later version of the game that wants another game.dat makes it from
 * what is kept, with nothing asked, and so does one whose game.dat was damaged. Versions up to 0.1.1 kept no ds.extra: who has set
 * up one of those is asked for the DS version once more, and for nothing else, also if the new version is in another folder.
 *
 * Where the folders "saves" and "data" are:
 *   Windows, Linux   beside the program
 *   macOS            in "Chrono Trigger Data" beside the app: in the app they would break its signature, and an update
 *                    would delete them
 *   iOS, Android     in the app's own storage. The data is left out of backups; the saves are where they always were
 * Where the game's folder cannot be written they are in the place in the system that the Builder's games used, until it
 * can be: then both are brought over. That place else has only a note of which copy was played last (last-played.txt), so
 * that a new version in another folder takes its saves and its data. What is copied is copied: nothing is ever taken away
 * from where it was, and saves that others take the place of are kept beside them.
 *
 * The work is here, in portable C. Each system has the screens (setup_macos.m, setup_windows.c, setup_linux.c, setup_ios.m,
 * setup_android.c). Paths are UTF-8, or "fd:12" for a file that is open already. */
#ifndef CT_SETUP_H
#define CT_SETUP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SETUP_GAME "Chrono Trigger"
#define SETUP_ID "chrono-trigger-dsnes" /* the game's folder among the system's (nshvc_game.id): not the original's, so that
                                         * neither takes the other's saves */
#define SETUP_OLD_ID "chrono-trigger-modernscript"      /* the same of versions up to 0.5.0: what is there is copied, and stays */

/* ---- the player's files ---- */
enum { SETUP_US, SETUP_DS, SETUP_DISC, SETUP_FILES };     /* all but the disc are needed */

const char *setup_file_title(int file);
const char *setup_file_adds(int file);          /* what it is for */
const char *setup_file_md5(int file);           /* the one expected */
bool setup_file_needed(int file);

typedef struct SetupCheck {
    bool ok;                                    /* it is the file asked for */
    char md5[33];                               /* its own, as it is; "" if it cannot be read */
    char note[400];                             /* why it is not, or how it was taken */
} SetupCheck;

/* A ROM with or without the 512 bytes of a copier before it; another image of the disc, too, if the movies on it are the
 * same. It reads all of the file. progress and cancel may be NULL. */
bool setup_check(const char *path, int file, SetupCheck *out, void (*progress)(void *ctx, double fraction), void *ctx,
                 volatile int *cancel);
int setup_file_of(const char *path);            /* which of them a file looks to be by what is in it; -1: none */
/* The lines under a file that was checked: the sum expected, its own, and how it went. */
void setup_check_text(int file, const char *name, const SetupCheck *check, char *out, size_t bytes);

/* ---- where all is ---- */

/* The folders are found, and the saves made ready in them. `beside`: the folder that has or gets "saves" and "data", NULL
 * where there can be none; `system`: the place in the system. */
void setup_begin(const char *beside, const char *system);
void setup_begin_phone(const char *folder);     /* the data's folder is made in it */

const char *setup_folder(void);                 /* the one with "saves" and "data" in it */
const char *setup_saves(void);
const char *setup_data(void);
bool setup_is_beside(void);                     /* it is the game's own folder, not the system's place */
void setup_data_path(const char *name, char *out, size_t bytes);
void setup_playing(void);                       /* the note says that this copy was played last */

/* ---- what is to be done ---- */
enum {
    SETUP_ASK,                                  /* ask for files */
    SETUP_RENEW,                                /* make the data (again) of what is here, or take another copy's */
    SETUP_READY,                                /* nothing: play */
    SETUP_STUCK                                 /* the saves could not be brought (setup_trouble): not to be played */
};
int setup_look(void);
const char *setup_trouble(void);
bool setup_has(int file);                       /* what it gives is there already: it need not be chosen */
bool setup_lost(int file);                      /* it was there, and is damaged or gone */
bool setup_asked_for(void);                     /* the player wanted to add files: the data is whole without them */

/* The player wants to add files: asked at the next start. */
bool setup_want_files(void);
void setup_want_no_files(void);

typedef void (*SetupProgress)(void *ctx, double fraction, const char *status);      /* status NULL: the same as before */

/* The work, on a thread with a stack of SETUP_STACK. `files`: what was chosen, NULL or "" for each that was not, or NULL for
 * SETUP_RENEW. false, with the reason in `error`, "" if it was cancelled: what was there before is there still. */
#define SETUP_STACK (64u << 20)
bool setup_work(const char *const files[SETUP_FILES], SetupProgress progress, void *ctx, volatile int *cancel, char *error,
                size_t bytes);

/* ---- what the screens say, the same words everywhere ---- */
#define SETUP_ASK_TITLE   "Your copies of the game"
#define SETUP_ASK_TEXT    "The game's data is copyrighted, so it is not included. It is made once from your own copies: a ROM of the " \
                          "American Super Nintendo cartridge (.sfc or .smc) and of the DS one (.nds). The ROMs' program is not used."
#define SETUP_ADD_TITLE   "Add to your game"
#define SETUP_ADD_TEXT    "Choose what you want to add. What is here already need not be chosen again."
#define SETUP_LOST_TEXT   "Some of the game's data is damaged or gone, and has to be made again from your files."
#define SETUP_OLDER_TITLE "Your DS ROM is needed once more"
#define SETUP_OLDER_TEXT  "This version adds the extra content of the DS version. The version you set up before kept only the script of " \
                          "your DS ROM (.nds), so please choose that ROM again. Until you do, nothing is changed: your saved games and " \
                          "the game's data stay as they are."
#define SETUP_WORK_TITLE  "Setting up " SETUP_GAME
#define SETUP_AGAIN_TITLE "Updating " SETUP_GAME
#define SETUP_DONE_TITLE  SETUP_GAME " is ready"
#define SETUP_DONE_TEXT   "Your ROMs and disc image are no longer needed for playing. You can remove them from this device, but keep " \
                          "a copy of each: a later version may ask for one again."
#define SETUP_MORE_TEXT   "Add Files on the pause screen asks for what is not here yet."
#define SETUP_OPEN_TEXT   "Keep the app open until this is done."
#define SETUP_FAIL_TITLE  "The setup did not finish"
#define SETUP_STUCK_TITLE "Your saved games are elsewhere"
#define SETUP_KEYS_TEXT   "The arrow keys move, X confirms and talks, Z cancels and runs, S opens the menu, A changes who goes along, Q and W " \
                          "turn pages and Tab shows the map; a controller works as it is plugged in. Escape, or a controller's menu button, " \
                          "opens the pause screen, where every key and button can be changed."
const char *setup_ask_title(void);
const char *setup_ask_text(void);
void setup_saves_text(char *out, size_t bytes); /* where the saves are, and that they go with the game's folder */

/* ---- the start of the program (setup_start.c; on Android the activities do this) ---- */

/* Before the engine's: false if the program is to end, with its status. A start with everything in place shows nothing.
 * For tests and scripts, without a window: --setup, with --file FILE for each. */
bool setup_start(int argc, char **argv, int *status);

/* Each system's: its folders, and its screens, which do the work: true to play. They run on the thread of the windows. */
bool setup_host_beside(char *out, size_t bytes);
bool setup_host_system(char *out, size_t bytes);
bool setup_host_screens(int todo);
void setup_host_playing(void);                  /* the engine is told where the saves are (PORT_SAVEDIR) */

/* A thread with a stack of SETUP_STACK; with `wait` it is over when this returns. */
bool setup_thread(void (*work)(void *ctx), void *ctx, bool wait);

/* A page of the screens: which files are chosen, and whether that is enough to go on. */
typedef struct SetupChoice {
    bool chosen[SETUP_FILES], checking[SETUP_FILES];
    SetupCheck check[SETUP_FILES];
} SetupChoice;
bool setup_can_go(const SetupChoice *choice);
#define SETUP_HERE_TEXT "\xE2\x9C\x93 Here already"

#endif
