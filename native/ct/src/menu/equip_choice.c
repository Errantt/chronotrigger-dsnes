/* equip_choice.c: the equipment screen's second half: the four places, the list of what can be worn there, and what it
   would change. */
#include "menu/menu_gear.h"
#include "world/names.h"

u8 equipment_place;

enum {
    WINDOW_COLUMN = 2, WINDOW_COLUMNS = 12,             /* the windows at the left */
    CHOICE_LINES = 6,                   /* which of menu_lines has the list's rows and the windows' places */
    PLACES = WORN_PLACES, ROWS = 8,     /* of the hand: the four places, then the rows of the list */
    WINDOW_IN_PLACE = 255,              /* scroll of the windows' columns while the places stand open */
    LAST_RUN_SHUT = 9, LAST_RUN_OPEN = 8                /* of menu_lines: the list's last row beside the places, and open */
};

/* ---- the places of the hand ---- */

static HandPlace places_kept[PLACES + ROWS];

static void leads_nowhere(u8 place)
{
    HandPlace *of = &hand_places[place];

    of->up = of->down = of->left = of->right = place;
}

/*
 * The hand is on the four places, or on the rows of the list.
 * HOW: Those of the others lead nowhere, and neither do the rows that the list does not have; its last one leads over
 * the edge.
 */
void MenuEquipHandPlaces(bool on_list)
{
    unsigned rows = wearable_count < ROWS ? wearable_count : ROWS;
    u8 last = (u8)(PLACES + rows - 1);

    for (u8 n = 0; n < PLACES + ROWS; n++) {
        hand_places[n] = places_kept[n];
        if (on_list != (n >= PLACES) || (on_list && n > last)) {
            leads_nowhere(n);
        }
    }
    if (on_list) {
        hand_places[last].down = last | HAND_EDGE;
        hand_place_count = last + 1;
    } else {
        hand_place_count = PLACES;
    }
}

/* ---- the four places ---- */

/*
 * @routine C2:A321 MenuEquipOpenPlaces
 * WHAT IT DOES: Opens the part of the equipment screen with the four places of one character: his window is drawn at
 * the first place, and the hand goes to the weapon.
 */
void MenuEquipOpenPlaces(void)
{
    enum { LINES_OPEN = 0x45 };

    MenuCommandsRun(LIST_EQUIP_PLACES);
    MenuWornHands();
    for (unsigned n = 0; n < COUNT(places_kept); n++) {
        places_kept[n] = hand_places[n];
    }
    MenuEquipHandPlaces(false);
    member_row = member_cursor + member_scroll;
    (void)MenuCopyChosenMember();
    MenuDrawMemberWindow(menu_at(LAYER_1, 0, 0));
    MenuShiftColumns(SHIFTS_FIRST, false, WINDOW_COLUMN, WINDOW_COLUMNS, SHOW_2, WINDOW_IN_PLACE);
    menu_lines[CHOICE_LINES].runs = slide_table;
    menu_cursor = 0;
    MenuTailsRoom(CHOICE_LINES, LAST_RUN_SHUT);
    MenuEquipPlaceName();
    scroll_bar_off = true;
    MenuShow(SHOW_LAYER_1_TEXT);
    MenuShow(SHOW_LAYER_2_SCREEN);
    menu_lines_on = LINES_OPEN;
}

/*
 * @routine C2:A38B MenuEquipPlaceName
 * WHAT IT DOES: Writes the name of the place the hand is at, over the list, and again into the page's lower half, out
 * of which the list's window comes.
 */
void MenuEquipPlaceName(void)
{
    enum { COLUMN = 3, ROW = 10, LETTERS = 10, LINE_ROWS = 2, LOWER_HALF = 32 };

    equipment_place = class_in_row(menu_cursor);
    letter_look = 0;
    (void)MenuTextWrite(menu_at(LAYER_1, COLUMN, ROW), block(&menu_place_names, menu_cursor).at, LETTERS);
    MenuCopy(menu_at(LAYER_1, 0, ROW - 1 + LOWER_HALF), menu_at(LAYER_1, 0, ROW - 1), MENU_ROW, LINE_ROWS);
}

/*
 * @routine C2:A3E2 MenuEquipMarkPlace
 * WHAT IT DOES: Shows the place the hand is at bright and the other three dull.
 */
void MenuEquipMarkPlace(void)
{
    enum { ROW = 9 };

    MenuMarkPlace(menu_at(LAYER_1, VER(17, 20), ROW));
}

static u16 worn_shown[PLACES];          /* what the four lines say */

void MenuWornHands(void)
{
    for (unsigned n = 0; n < PLACES && menu_full_names(); n++) {
        hand_places[n].x -= WORN_NAMES_ASIDE * 8;
    }
    for (unsigned n = 0; n < PLACES + ROWS && menu_wide(); n++) {
        bool gear = menu_wide() == WIDE_GEAR;

        hand_places[n].x += n < PLACES ? (gear ? WIDE_ASIDE + (menu_spread() ? 0 : NARROW_GEAR_ASIDE) : 0) : gear && !menu_spread() ? 0 : -WIDE_ASIDE;
    }
}

/* On the equipment screen narrow names stand some dots further right, and their pictures with them, in the same tiles. */
static bool worn_narrow(void) { return menu_wide() == WIDE_GEAR && !menu_spread(); }

static MenuName worn_name(u8 row, u8 bright)
{
    enum { ROOM = 104, NARROW_ROOM = 94, PICTURE = 8 };
    bool narrow = worn_narrow();

    return (MenuName){ .of = NAME_OF_ITEM, .number = worn_shown[row], .room = narrow ? NARROW_ROOM : ROOM,
                       .column = narrow ? PICTURE + NARROW_GEAR_ASIDE : 0,
                       .group = bright == PLACES || bright == row ? NAMES_PLAIN : NAMES_DULL };
}

/* The four lines with full names, all bright (PLACES) or one of them. */
static void write_worn(MenuPlace at, u8 bright)
{
    enum { PALETTE = 5, SHOP_PALETTE = 6, FIRST_LINE = 12, DULL = 7 * LOOK_FIRST_PALETTE, LOWER_HALF = 32 * MENU_ROW };
    static const MenuName none;
    /* The equipment screen shows the row behind the four lines once more, over the experience, for it is empty. Now it has
       tails, and another one is shown there. */
    enum { VALUES_LINES = 2, EMPTY_RUN = 7, EMPTY_LINES = 471, OTHER_EMPTY_LINES = 63 };
    LineRun *empty = &menu_lines[VALUES_LINES].runs.run[EMPTY_RUN];

    if (at < LOWER_HALF && empty->value[0] == EMPTY_LINES) {
        empty->value[0] = OTHER_EMPTY_LINES;
    }
    at -= WORN_NAMES_ASIDE;
    MenuFullNamesColours(at < LOWER_HALF ? PALETTE : SHOP_PALETTE, 1 << NAMES_PLAIN | 1 << NAMES_DULL);
    for (u8 row = 0; row <= PLACES; row++) {
        unsigned line = FIRST_LINE + row;
        MenuPlace to = (MenuPlace)(at + row * 2 * MENU_ROW);
        MenuName above = row != 0 ? worn_name(row - 1, bright) : none;

        if (row == PLACES) {
            MenuTailsDraw(line, above);
            MenuTailsPlace((MenuPlace)(to + !worn_narrow()), line);
            break;
        }
        MenuNameLineDraw(line, worn_name(row, bright), above);
        if (worn_narrow()) {
            MenuNameLinePicture(line, NARROW_GEAR_ASIDE, worn_shown[row], worn_name(row, bright).group);
            MenuNameLinePlace(to, line, FULL_NAME_CELLS + 1);
            continue;
        }
        to = MenuKindPictureWrite(to, worn_shown[row], bright == PLACES || bright == row ? 0 : DULL);
        MenuNameLinePlace(to, line, FULL_NAME_CELLS);
    }
    letter_look = 0;
}

/*
 * @routine C2:A3ED MenuMarkPlace
 * WHAT IT DOES: Gives the four lines of equipment their colours, the chosen one its own.
 */
void MenuMarkPlace(MenuPlace at)
{
    enum { DULL = 7 * LOOK_FIRST_PALETTE };
    u8 chosen = class_in_row(equipment_place);

    if (menu_full_names()) {
        write_worn((MenuPlace)(at + MENU_ROW), chosen);
        return;
    }
    for (u8 row = 0; row < PLACES; row++) {
        MenuTextLineAttributes((MenuPlace)(at + row * 2 * MENU_ROW), VER(11, 9), row == chosen ? 0 : DULL);
    }
}

/*
 * @routine C2:A6F0 MenuDrawWorn
 * WHAT IT DOES: Writes the names of the four things the character wears, in the order of the screen.
 */
void MenuDrawWorn(MenuPlace at)
{
    if (menu_full_names()) {
        for (u8 row = 0; row < PLACES; row++) {
            worn_shown[row] = *worn_item(&member_copy, class_in_row(row));
        }
        write_worn(at, PLACES);
        return;
    }
    for (u8 row = 0; row < PLACES; row++) {
        (void)MenuItemNameWrite((MenuPlace)(at + row * 2 * MENU_ROW), *worn_item(&member_copy, class_in_row(row)));
    }
}

/* ---- the list ---- */

/*
 * @routine C2:A41A MenuEquipOpenList
 * WHAT IT DOES: Opens the list of things to wear, puts the hand on the first, and says what that is.
 */
Flow MenuEquipOpenList(void)
{
    enum { WINDOW_COMES, OPEN };
    enum { BAR_COLUMN = 0x68, BAR_LINE = 0x42, LINES_OPEN = 0x5F };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case WINDOW_COMES:
        if (MenuEquipListIn() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = OPEN;
        /* fall through */
    case OPEN:
        MenuCommandsRun(LIST_EQUIP_LIST);
        MenuShow(SHOW_LAYER_2_SCREEN);
        scroll_bar_column = (u8)(BAR_COLUMN + menu_arrows_aside());
        scroll_bar_line = BAR_LINE;
        MenuEquipMakeList();
        menu_lines[CHOICE_LINES].runs = slide_table;
        MenuTailsRoom(CHOICE_LINES, LAST_RUN_OPEN);
        MenuHelpShow(wearable_items[0]);
        menu_lines_on = LINES_OPEN;
        MenuEquipHandPlaces(true);
        menu_cursor = PLACES;
        MenuCursorSound();
    }
    return flow_done();
}

/*
 * @routine C2:A45D MenuEquipPreviewList
 * WHAT IT DOES: Shows the list of things to wear below the name of the place while the hand is still on the places.
 */
void MenuEquipPreviewList(void)
{
    enum { BAR_COLUMN = 0x68, BAR_LINE = 0x62 };

    scroll_bar_column = (u8)(BAR_COLUMN + menu_arrows_aside());
    scroll_bar_line = BAR_LINE;
    MenuEquipMakeList();
}

/*
 * @routine C2:A463 MenuEquipMakeList
 * WHAT IT DOES: Makes and draws the list of what can be worn in the chosen place, from its beginning. The arrows have
 * four positions for each row.
 */
void MenuEquipMakeList(void)
{
    enum { BAR_LINES = 0x1500, POSITIONS = 4 };

    MenuListEquipment();
    wearable_scroll = 0;
    list_top = 0;
    list_first_cursor = PLACES;
    MenuListSize(ROWS, wearable_count, BAR_LINES);
    scroll_bar_end *= POSITIONS;
    scroll_bar_position = 0;
    MenuStartScrollBar();
    MenuEquipDrawList();
    MenuShow(SHOW_LAYER_3_SCREEN);
}

/*
 * @routine C2:A569 MenuEquipDrawList
 * WHAT IT DOES: Draws the eight rows of the list that are on the screen. After the end of the list they stay empty.
 */
void MenuEquipDrawList(void)
{
    enum { COLUMN = 3, ROW = 7 };

    for (unsigned n = 0; n < ROWS + (menu_full_names() ? 1u : 0u); n++) {
        unsigned row = wearable_scroll + n;
        bool there = row < wearable_count;

        if (menu_full_names()) {
            u16 above = n != 0 && row != 0 && row - 1 < wearable_count ? wearable_items[row - 1] : 0;

            MenuEquipDrawFullRow(n, there && n < ROWS ? wearable_items[row] : 0, above);
            continue;
        }
        MenuEquipDrawRow(menu_at(LAYER_3, COLUMN, (int)(ROW + 2 * n)), there ? wearable_items[row] : 0,
                         there ? wearable_counts[row] : 0);
    }
}

/* A row of the list with a full name, counted from the first in sight; the one behind the last has its tails, or the row
   that comes in. */
void MenuEquipDrawFullRow(unsigned n, u16 item, u16 above)
{
    enum { COLUMN = 2, ROW = 7, ROOM = 103, NARROW_ASIDE = 7, GEAR_ROOM = 94 };
    bool narrow = NarrowLettersThere();
    bool in_gear = narrow && menu_wide() == WIDE_GEAR;
    /* narrow ones begin a dot further left than the original's, or two; in the shop, whose left window is there, by a column more */
    unsigned column = COLUMN - (narrow && menu_wide() == WIDE_SHOP), aside = narrow ? NARROW_ASIDE - in_gear : 0;
    u16 room = in_gear ? GEAR_ROOM : ROOM;      /* up to the window's frame */

    if (n == ROWS && item == 0) {
        MenuTailsDraw(FRONT_NAMES_LINE + n, (MenuName){ .of = NAME_OF_ITEM, .number = above, .room = room, .column = (u8)aside });
    } else {
        MenuNameLineDraw(FRONT_NAMES_LINE + n, (MenuName){ .of = NAME_OF_ITEM, .number = item, .room = room, .column = (u8)aside },
                         (MenuName){ .of = NAME_OF_ITEM, .number = above, .room = room, .column = (u8)aside });
    }
    MenuNameLinePlace(menu_at(LAYER_3, (int)column, (int)(ROW + 2 * n)), FRONT_NAMES_LINE + n, FULL_NAME_CELLS);
}

/*
 * @routine C2:A59A MenuEquipDrawRow
 * WHAT IT DOES: Writes one row of the list: the item's name without the picture of its kind, which is the same for all;
 * in Japanese the count behind it. For no item blanks are written.
 */
void MenuEquipDrawRow(MenuPlace at, u16 item, u8 count)
{
    enum { ROW_LETTERS = 10 };

    letter_look = LOOK_IN_FRONT;
    if (item == 0) {
        for (unsigned n = 0; n < ROW_LETTERS; n++) {
            at = MenuLetterWrite(at, LETTER_BLANK, NO_LIMIT);
        }
    } else {
        at = MenuTextWrite(at, item_names[item] + 1, VER(10, 8));
        if (JP) {
            letter_look = LOOK_IN_FRONT;
            (void)MenuNumberWrite(at, count, NUMBER_DIGITS(2));
        }
    }
    letter_look = 0;
}

/* ---- trying on ---- */

/*
 * @routine C2:A5C3 MenuEquipTryItem
 * WHAT IT DOES: Shows what the thing under the hand would change, and what it is. It is put on in the copy of the
 * character's record.
 */
void MenuEquipTryItem(void)
{
    u16 item = wearable_items[(u8)(wearable_scroll + menu_cursor - PLACES)];

    *worn_item(&member_copy, equipment_place) = item;
    MenuEquipCompare();
    MenuHelpShow(item);
}

static u8 look_of_change(unsigned now, unsigned before)
{
    enum { SAME = 0, BETTER = 2 * LOOK_FIRST_PALETTE, WORSE = 7 * LOOK_FIRST_PALETTE };

    return now == before ? SAME : now > before ? BETTER : WORSE;
}

/*
 * @routine C2:A5E7 MenuEquipCompare
 * WHAT IT DOES: Works out the values with the thing that is tried on and draws them, better ones and worse ones each in
 * a colour of their own.
 */
void MenuEquipCompare(void)
{
    const Abilities *before = &member_copy.with_gear;

    MenuWorkOutValues();
    MenuDoubleEvasion();
    text_looks[0] = look_of_change(new_attack, member_copy.attack);
    text_looks[1] = look_of_change(new_defence, member_copy.defence);
    text_looks[2] = look_of_change(new_abilities.power, before->power);
    text_looks[3] = look_of_change(new_abilities.speed, before->speed);
    text_looks[4] = look_of_change(new_abilities.evasion, before->evasion);
    text_looks[5] = look_of_change(new_abilities.magic, before->magic);
    text_looks[6] = look_of_change(new_abilities.stamina, before->stamina);
    text_looks[7] = look_of_change(new_abilities.accuracy, before->accuracy);
    text_looks[8] = look_of_change(new_abilities.magic_defence, before->magic_defence);
    hit_points_look = look_of_change(new_most_hit_points, member_copy.hp_most_with_gear);
    MenuCommandsRun(LIST_EQUIP_COMPARED);
    MenuShow(SHOW_LAYER_1_TEXT);
}
