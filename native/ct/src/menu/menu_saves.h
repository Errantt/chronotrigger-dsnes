/*
 * menu_saves.h: saved games: the files, the screens that show them, saving, and choosing one at the start.
 */
#ifndef CT_MENU_SAVES_H
#define CT_MENU_SAVES_H

#include "menu/menu_core.h"

/* ---- the files (save_files.c) ----
 *
 * game1.sav to game3.sav, each a Game as it stands, and common.sav with what is beside them: the cartridge's few
 * bytes. */
typedef enum SavedState { SAVED_GOOD, SAVED_NEVER, SAVED_SPOILED } SavedState;
SavedState MenuSaveCheck(unsigned place);
bool MenuSaveWrite(unsigned place);     /* false: it could not be written, and the place is as it was */
void MenuSaveRead(unsigned place);
void MenuCompletionOpens(bool for_that);        /* as every menu opens: whether it is MENU_NOTE_FINISHED */
bool MenuCompletionOpen(void);          /* the save screen is there to note that a saved game was finished */
bool MenuCompletionWrite(unsigned place);
bool MenuCompletionDone(void);
void MenuSaveReadNewGame(unsigned place);       /* a finished game's things for a new game */
void MenuExtraChoose(bool wanted);      /* whether the game that begins has the DS version's own places */
void MenuSaveDelete(unsigned place);
extern bool saved_new_game_plus;        /* $307FE2: a game was finished: New Game + is offered */
extern u8 saved_rounds;                 /* $307FE1: how often a game was finished, the most */
extern u8 saved_last_place;             /* $307FE0: the place that was last saved in, or NO_SAVED_PLACE */
void saved_common_write(void);          /* after one of the two was changed */

/* ---- the three places (save_slots.c, save_screen.c) ---- */

extern u8 save_place;                   /* the place worked with, 0 to 2 */
extern u8 save_cursor;                  /* the hand's row of them, which is marked ($7E007F) */
extern bool save_places_used[SAVED_PLACES];     /* it has a good game */
void MenuSlotsRead(void);
void MenuSlotsDraw(void);
/* Of save_place: */
void MenuSlotChapter(void);             /* its chapter's name, or that there is no game */
void MenuSlotWindow(void);
void MenuSlotParty(void);

Flow MenuSaveStart(void);
Flow MenuSaveSlotStep(void);
Flow MenuSaveQuestionStep(void);
Flow MenuSaveNoticeStep(void);
Flow MenuSaveAloneStart(void);
Flow MenuSaveAloneStep(void);
void MenuSaveDraw(void);                /* the first screen's panel */
void MenuSaveClose(void);
void MenuSaveMarkSlot(void);
void MenuSaveShowPlace(void);           /* what save_place holds, in place of another one's */

/* ---- choosing a game (choose_file.c) ---- */

/* The hand's places (LIST_FILES): the three games, then these. The hand is further to the right at FILES_NEW_GAME while
   it means a new game with a finished game's things. */
enum { FILES_NEW_GAME = 3, FILES_YES, FILES_NO };
extern bool new_game_allowed;           /* there is a place for a new one too */
extern bool finished_game_asked;        /* which finished game a new one is to begin with */
Flow MenuFileStart(void);
Flow MenuFileStep(void);
Flow MenuFileFinishedStep(void);
Flow MenuFileDeleteStep(void);

/* save_old.c: a game as version 1 of the files has it, as one of today. */
enum { OLD_GAME_BYTES = 1812 };
void saved_game_from_old(Game *to, const void *bytes);
void saved_game_to_old(void *bytes, const Game *from);

#endif
