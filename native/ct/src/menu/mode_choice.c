/* mode_choice.c: the choice of the battle mode at the beginning of a new game, active or waiting: its screen, the hand
   and the text about each mode. It comes before the screen for the first name. */
#include "menu/menu_core.h"
#include "menu/menu_party.h"
#include "menu/menu_saves.h"

enum { CHOICE_ACTIVE, CHOICE_WAIT };    /* the hand's places */

/* The pictures of the heading have tiles of their own, which the text asks for by these. */
static void own_tiles(void)
{
    enum { FIRST_ASKED_FOR = 0x180, ROWS = 8 };

    for (int row = 0; row < ROWS; row++) {
        for (int column = 0; column < MENU_ROW; column++) {
            Cell *cell = &menu_cells[menu_at(LAYER_1, column, row)];

            if (cell->tile >= FIRST_ASKED_FOR && cell->tile < FIRST_ASKED_FOR + MODE_TILES) {
                cell->tile = (u16)(TILES_MODE + cell->tile - FIRST_ASKED_FOR);
            }
        }
    }
}

/*
 * @routine C2:E576 MenuModeDraw
 * WHAT IT DOES: Draws the screen of a new game in which the battle mode is chosen.
 */
void MenuModeDraw(void)
{
    enum { COLOURS = 64, COLOUR_COUNT = 16, HELP_SCROLL = 1, LINES_LETTERS = 2 };

    menu_cursor = CHOICE_ACTIVE;
    help_text_shown = 0;
    MenuCommandsRun(LIST_MODE);
    own_tiles();
    MenuBuildWindowShading();
    MenuColours(COLOURS, menu_mode_colours, COLOUR_COUNT);
    picture.layer[LAYER_3].scroll_y = HELP_SCROLL;
    menu_lines_on = 1u << LINES_SHADING | 1u << LINES_LETTERS;
    MenuShow(SHOW_LAYER_1);
    MenuShow(SHOW_LAYER_2);
}

/*
 * @routine C2:E5D3 MenuModeExplain
 * WHAT IT DOES: Has the text about the mode under the hand written, unless it is there already.
 */
static void MenuModeExplain(void)
{
    enum { COLUMN = 4, ROWS = 8, SEEN_ROW = 17, LETTERS_A_FRAME = 2 };
    u8 text = NOTICE_FIRST_MODE + menu_cursor;

    if (text != help_text_shown) {
        help_text_shown = text;
        help_speed = LETTERS_A_FRAME;
        MenuHelpStart(&menu_notices, text, menu_at(LAYER_3, COLUMN, 0), ROWS, SEEN_ROW);
        help_speed = 1;
    }
}

/* ---- and then, whether the DS version's own places are in the game ---- */

/* In the menus' letters: capitals from $A0, small ones from $BA. */
static const u8 extra_heading[] = {
    0xA4, 0xD1, 0xCD, 0xCB, 0xBA, 0xFF, 0xA2, 0xC8, 0xC7, 0xCD, 0xBE, 0xC7, 0xCD, 0
};
static const u8 extra_yes[] = { 0xB8, 0xA4, 0xB2, 0 }, extra_no[] = { 0xAD, 0xAE, 0 };
static const u8 extra_help[] = {
    0xAD, 0xBE, 0xD0, 0xEF, 0xBA, 0xCB, 0xBE, 0xBA, 0xCC, 0xE9, 0xEF, 0xBB, 0xC8, 0xCC, 0xCC, 0xBE, 0xCC, 0xE9, 0xEF, 0xC2, 0xCD, 0xBE, 0xC6, 0xCC, 0xEF, 0xBA, 0xC7, 0xBD, 0x05, 0xBA, 0xC7, 0xEF, 0xBE, 0xC7, 0xBD, 0xC2, 0xC7, 0xC0, 0xEF, 0xBF, 0xC2, 0xCB, 0xCC, 0xCD, 0xEF, 0xBA, 0xBD, 0xBD, 0xBE, 0xBD, 0xEF, 0xC2, 0xC7, 0xEF, 0xCD, 0xC1, 0xBE, 0x05, 0xAD, 0xC2, 0xC7, 0xCD, 0xBE, 0xC7, 0xBD, 0xC8, 0xEF, 0xA3, 0xB2, 0xEF, 0xCF, 0xBE, 0xCB, 0xCC, 0xC2, 0xC8, 0xC7, 0xE8, 0xEF, 0xAC, 0xC8, 0xCC, 0xCD, 0xEF, 0xC8, 0xBF, 0x05, 0xC2, 0xCD, 0xEF, 0xC8, 0xC9, 0xBE, 0xC7, 0xCC, 0xEF, 0xC5, 0xBA, 0xCD, 0xBE, 0xEF, 0xC2, 0xC7, 0xEF, 0xCD, 0xC1, 0xBE, 0xEF, 0xC0, 0xBA, 0xC6, 0xBE, 0xE8, 0,
    0xB3, 0xC1, 0xBE, 0xEF, 0xC0, 0xBA, 0xC6, 0xBE, 0xEF, 0xBA, 0xCC, 0xEF, 0xC2, 0xCD, 0xEF, 0xD0, 0xBA, 0xCC, 0xEF, 0xC8, 0xC7, 0xEF, 0xCD, 0xC1, 0xBE, 0x05, 0xB2, 0xCE, 0xC9, 0xBE, 0xCB, 0xEF, 0xAD, 0xC2, 0xC7, 0xCD, 0xBE, 0xC7, 0xBD, 0xC8, 0xE9, 0xEF, 0xD0, 0xC2, 0xCD, 0xC1, 0xC8, 0xCE, 0xCD, 0xEF, 0xCD, 0xC1, 0xBE, 0x05, 0xBA, 0xCB, 0xBE, 0xBA, 0xCC, 0xE9, 0xEF, 0xC2, 0xCD, 0xBE, 0xC6, 0xCC, 0xEF, 0xBA, 0xC7, 0xBD, 0xEF, 0xBE, 0xC7, 0xBD, 0xC2, 0xC7, 0xC0, 0xEF, 0xCD, 0xC1, 0xBA, 0xCD, 0x05, 0xCD, 0xC1, 0xBE, 0xEF, 0xA3, 0xB2, 0xEF, 0xCF, 0xBE, 0xCB, 0xCC, 0xC2, 0xC8, 0xC7, 0xEF, 0xBA, 0xBD, 0xBD, 0xBE, 0xBD, 0xE8, 0
};
static const u32 extra_help_starts[] = { 0, 114, sizeof extra_help };
/* It never changes, so that it is no state: a quick save made here finds it in the next run too (system/state.h). */
static const BlockSet extra_helps = { .bytes = extra_help, .starts = extra_help_starts };

static void MenuExtraDraw(void)
{
    enum { ROWS = 15, HEADING_COLUMN = 10, HEADING_ROW = 5, CHOICE_COLUMN = 13, YES_ROW = 11, NO_ROW = 13 };

    MenuFill(menu_at(LAYER_1, 0, 0), ROWS * MENU_ROW, menu_cell(0, 0));
    (void)MenuTextWrite(menu_at(LAYER_1, HEADING_COLUMN, HEADING_ROW), extra_heading, 0);
    (void)MenuTextWrite(menu_at(LAYER_1, CHOICE_COLUMN, YES_ROW), extra_yes, 0);
    (void)MenuTextWrite(menu_at(LAYER_1, CHOICE_COLUMN, NO_ROW), extra_no, 0);
    menu_cursor = 0;
    help_text_shown = 0xFF;
    MenuShow(SHOW_LAYER_1);
}

static void MenuExtraExplain(void)
{
    enum { COLUMN = 4, ROWS = 8, SEEN_ROW = 17, LETTERS_A_FRAME = 2 };

    if (menu_cursor != help_text_shown) {
        help_text_shown = menu_cursor;
        help_speed = LETTERS_A_FRAME;
        MenuHelpStart(&extra_helps, menu_cursor, menu_at(LAYER_3, COLUMN, 0), ROWS, SEEN_ROW);
        help_speed = 1;
    }
}

/*
 * @routine C2:E236 MenuModeStep
 * WHAT IT DOES: The step of a new game in which the battle mode is chosen: active or waiting. Confirming keeps it in
 * the settings. The question about the DS version's own places comes next.
 */
Flow MenuModeStep(void)
{
    enum { STEP_EXTRA = 5 };

    MenuReadButtons();
    MenuModeExplain();
    if ((menu_buttons & MENU_CONFIRM) == 0) {
        if (cursor_before != menu_cursor) {
            MenuCursorSound();
        }
        return FLOW_DONE;
    }
    game.settings.active_mode = menu_cursor == CHOICE_ACTIVE;
    MenuCursorSound();
    MenuExtraDraw();
    menu_step = STEP_EXTRA;
    return FLOW_DONE;
}

/* Confirming keeps the answer and lets the screen go dark; the screen for the name comes next. */
Flow MenuExtraStep(void)
{
    enum { CHOOSE, DARKER };
    enum { STEP_NAME = 3 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == CHOOSE) {
        MenuReadButtons();
        MenuExtraExplain();
        if ((menu_buttons & MENU_CONFIRM) == 0) {
            if (cursor_before != menu_cursor) {
                MenuCursorSound();
            }
            return flow_done();
        }
        MenuExtraChoose(menu_cursor == 0);
        menu_step = STEP_NAME;
        MenuTasksStop(SLOT_BIT(SLOT_TEXT) | SLOT_BIT(SLOT_BAR) | SLOT_BIT(SLOT_FIGURES) | SLOT_BIT(SLOT_SECOND_HAND));
        step->at = DARKER;
    }
    return MenuFadeOut() == FLOW_WAITS ? FLOW_WAITS : flow_done();
}
