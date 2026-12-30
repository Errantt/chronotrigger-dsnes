/*
 * settings.h: what the player has chosen for the program itself, apart from any saved game: the language, full screen
 * or a window, the picture as a television with a tube shows it, or for one, and the player's controls
 * (input/controls.h). They are a file of their own beside the saved games.
 */
#ifndef CT_SETTINGS_H
#define CT_SETTINGS_H

#include "system/types.h"

void settings_start(void);              /* at the start of the program: reads them and sets the window by them */
void settings_update(void);             /* once an update: a switch made by the system's own keys or menu is kept too */
void settings_save(void);

bool settings_has_window(void);         /* a computer's: it can be full screen or not, and be closed */
bool settings_full_screen(void);
void settings_switch_full_screen(void);

/* The window is the signal of a real tube, and the picture is laid on its lines (video/view.h); off until the player
   chooses it. Only where there is a window, for a phone has no such display, and only while that has as few lines as a
   television's mode: on any other screen it is not offered, and one that was chosen before does nothing. */
bool settings_has_crt_output(void);
bool settings_crt_output(void);
void settings_switch_crt_output(void);

bool settings_has_filter(void);         /* whether the engine has one (CMakeLists.txt) */
bool settings_cathode_ray(void);        /* the engine's CRT filter; off until the player chooses it */
void settings_switch_cathode_ray(void);

Language settings_language(void);       /* the one asked for, there or not: the game follows when it can (system/language.h) */
void settings_choose_language(Language of);

#endif
