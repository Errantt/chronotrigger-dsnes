/* shop_count.c: how many of a ware: opening and closing that window, and counting up and down with the sum that belongs
   to it. */
#include "menu/menu_shops.h"
#include "world/names.h"

/* The columns in which the line with the facts of the ware comes into sight, under the list. */
enum { FACTS_COLUMN = 14 };
static u8 facts_columns(void)
{
    return VER(16, 15);
}

/*
 * @routine C2:E001 ShopCountWrite
 * WHAT IT DOES: Writes how many are chosen and what they cost.
 */
static void ShopCountWrite(void)
{
    menu_aside = menu_full_names() && !NarrowLettersThere();
    MenuCommandsRun(LIST_SHOP_COUNT);
    menu_aside = 0;
    MenuShow(SHOW_LAYER_1_LOWER);
}

/*
 * @routine C2:DA01 ShopCountMove
 * @routine C2:DA3D ShopCountOneMore
 * @routine C2:DA50 ShopCountOneLess
 * @routine C2:DA64 ShopCountTenMore
 * @routine C2:DA83 ShopCountTenLess
 * @routine C2:DA9F ShopSumLess
 * @routine C2:DAB1 ShopSumMore
 * WHAT IT DOES: Changes how many are to be bought or sold when a direction is pressed: right and left by one, up and
 * down by ten, from 1 to as many as can be had.
 */
void ShopCountMove(void)
{
    static const s8 steps[] = { [GOES_RIGHT] = 1, [GOES_LEFT] = -1, [GOES_DOWN] = -10, [GOES_UP] = 10 };
    int pieces = text_pieces;

    if (direction_number >= COUNT(steps)) {
        return;
    }
    pieces += steps[direction_number];
    pieces = pieces < 1 ? 1 : pieces > pieces_most ? pieces_most : pieces;
    if (pieces != text_pieces) {
        MenuCursorSound();
    }
    text_pieces = (u8)pieces;
    text_trade_sum = text_pieces * piece_price;
    ShopCountWrite();
}

/* The ware's full name has no room between the hand and the number, so it begins two columns further left, a column
   behind the names of the list, and the numbers stand one further right: up to the window's edge, as the prices. */
static void ShopCountName(MenuPlace at)
{
    enum { LINE = 9, PALETTE = 6, CELLS = 18, ROWS = 10, ROOM = 104 };
    static const MenuName none;
    MenuName name = { .of = NAME_OF_ITEM, .number = shop_ware, .group = NAMES_PLAIN, .room = ROOM };

    MenuFillBox((MenuPlace)(at - MENU_ROW), CELLS, ROWS, menu_letter_cell(LETTER_BLANK, 0));
    MenuFullNamesColours(PALETTE, 1 << NAMES_PLAIN | 1 << NAMES_DULL);
    MenuNameLineDraw(LINE, name, none);
    MenuTailsDraw(LINE + 1, name);
    at = MenuKindPictureWrite(at, shop_ware, 0);
    MenuNameLinePlace(at, LINE, FULL_NAME_CELLS);
    MenuTailsPlace((MenuPlace)(at + 2 * MENU_ROW), LINE + 1);
    letter_look = 0;
}

/*
 * @routine C2:DF76 ShopCountOpen
 * WHAT IT DOES: Opens the window in which it is chosen how many: the ware's name, the number, the sum, and what the
 * ware is worth, which is another line for each class of item.
 */
void ShopCountOpen(void)
{
    enum { NAME_COLUMN = 15, NAME_ROW = 55, FACTS_LINE = 0x16F };

    text_count = item_facts[shop_ware].strength;
    menu_cursor = SHOP_COUNT;
    MenuShiftColumns(SHIFTS_SECOND, false, FACTS_COLUMN, facts_columns(), SHOW_1, FACTS_LINE);
    if (menu_full_names()) {
        ShopCountName(menu_at(LAYER_1, NAME_COLUMN - 2, NAME_ROW));
    } else {
        (void)MenuItemNameWrite(menu_at(LAYER_1, NAME_COLUMN, NAME_ROW), shop_ware);
    }
    ShopCountWrite();
    MenuCommandsRun((MenuList)(LIST_SHOP_FACTS + MenuItemClass(shop_ware)));
}

/*
 * @routine C2:DFCF ShopCountClose
 * WHAT IT DOES: Closes that window, and writes the money as it is now. The ware is shown anew in the next frame.
 */
void ShopCountClose(void)
{
    enum { MONEY_COLUMN = 3, MONEY_ROW = 9, DIGITS = 7 };

    MenuShiftColumns(SHIFTS_SECOND, false, FACTS_COLUMN, facts_columns(), 0, 0);
    shop_row_shown = NO_ROW;
    (void)MenuNumberWrite(menu_at(LAYER_1, MONEY_COLUMN, MONEY_ROW), game.money, NUMBER_DIGITS(DIGITS));
    MenuShow(SHOW_LAYER_1_TEXT);
}

/*
 * @routine C2:E012 ShopNoExplanation
 * WHAT IT DOES: Empties the line that explains an item.
 */
void ShopNoExplanation(void)
{
    MenuHelpShow(0);
}
