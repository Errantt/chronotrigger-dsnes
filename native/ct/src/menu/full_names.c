/* full_names.c: the full names (world/names.h) in the menus' lists. Not in the original. */
#include "menu/menu_items.h"
#include "menu/menu_party.h"
#include "world/names.h"

/*
 * Each row of a list has a line of HELP_TILES tiles of its own. The letters stand on the same line as the menus' own. So
 * their tails (g, p, y) reach two lines under the 16 that a row has, and are drawn into the tiles of the row below, over
 * its letters. The two rows can have different colours: the tiles of one screen are all of one palette, which has the
 * colours of every kind of row, four for each.
 */
enum {
    DOWN = 3, FIRST_LINE = 4 + DOWN,    /* of a name in its row's 16 */
    TAIL_FROM = 16 - FIRST_LINE, TAIL_LINES = 2,        /* of a name */
    SEEN_FROM = 4,                      /* of a row's 16 lines a list shows those from here on */
    ROW_LINES = 12,
    KIND_AT = 16, KIND_ASIDE = 1        /* where a line of the bag has the kind of thing */
};

static u8 names_palette;

bool menu_full_names(void)
{
    return FullNamesThere();
}

MenuWide menu_wide(void)
{
    if (!menu_full_names()) {
        return WIDE_NOT;
    }
    if (menu_screen == SCREEN_EQUIPMENT || (menu_screen == SCREEN_MAIN && main_choice == CHOICE_EQUIPMENT)) {
        return WIDE_GEAR;
    }
    return menu_screen == SCREEN_SHOP ? WIDE_SHOP : WIDE_NOT;
}

bool menu_spread(void) { return menu_wide() != WIDE_NOT && !NarrowLettersThere(); }

unsigned menu_arrows_aside(void)
{
    return menu_wide() == WIDE_NOT ? 0 : menu_wide() == WIDE_GEAR && !menu_spread() ? WIDE_ASIDE : WIDE_ARROWS_ASIDE;
}

void MenuFullNamesColours(u8 palette, unsigned groups)
{
    static const u8 from[] = { [NAMES_USABLE] = 2, [NAMES_DULL] = 7, [NAMES_PLAIN] = 0, [NAMES_NEXT] = 3 };

    names_palette = palette;
    for (unsigned group = 0; group < COUNT(from); group++) {
        for (unsigned n = 0; n < LETTER_COLOURS_EACH && (groups & 1u << group) != 0; n++) {
            picture.colours[palette * 16 + group * LETTER_COLOURS_EACH + n] = picture.colours[from[group] * 16 + n];
        }
    }
}

/* ---- the tiles ---- */

static TileSet *tiles_of(unsigned line, u32 *first)
{
    bool front = line >= FRONT_NAMES_LINE;

    *first = front ? FRONT_FULL_NAMES + (line - FRONT_NAMES_LINE) * HELP_TILES : TILES_FULL_NAMES + line * HELP_TILES;
    return front ? &menu_front_tiles : &menu_tiles;
}

/* Lines of a picture into a row's: from `from` on, into those from `to` on. */
static void stamp(unsigned line, unsigned column, const NamePicture *of, MenuNameGroup group, unsigned from,
                  unsigned lines, unsigned to)
{
    u32 first;
    TileSet *tiles = tiles_of(line, &first);
    u8 colours = (u8)(line >= FRONT_NAMES_LINE ? 0 : group * LETTER_COLOURS_EACH);

    for (unsigned y = 0; y < lines && from + y < GLYPH_ROWS; y++) {
        for (unsigned x = 0; x < NAME_DOTS_MOST && column + x < HELP_COLUMNS * 8; x++) {
            u8 dot = of->dots[from + y][x];
            unsigned at = column + x, row = to + y;

            if (dot != 0) {
                tile_at(tiles, first + (row >= 8 ? HELP_COLUMNS : 0) + at / 8)->dots[row & 7][at & 7] = (u8)(dot + colours);
            }
        }
    }
}

static void stamp_name(unsigned line, unsigned column, const NamePicture *of, MenuNameGroup group)
{
    stamp(line, column, of, group, 0, TAIL_FROM, FIRST_LINE);
}

/* The tails of the row above, at the first line that a list shows of a row. */
static void stamp_tails(unsigned line, unsigned column, const NamePicture *of, MenuNameGroup group)
{
    stamp(line, column, of, group, TAIL_FROM, TAIL_LINES, SEEN_FROM);
}

static NamePicture picture_of(MenuName name)
{
    NamePicture made = { 0 };

    if (name.number != 0) {
        NamePictureMake(&made, NameThatFits(name.of, name.number, name.room), name.room);
    }
    return made;
}

void MenuNameLineDraw(unsigned line, MenuName name, MenuName above)
{
    u32 first;
    TileSet *tiles = tiles_of(line, &first);
    NamePicture one = picture_of(above);

    tiles_clear(tiles, first, HELP_TILES);
    stamp_tails(line, above.column, &one, above.group);
    one = picture_of(name);
    stamp_name(line, name.column, &one, name.group);
    tiles_changed(tiles, first, HELP_TILES);
}

/* Behind the last row the lines go on without a gap, so its tails are in the first of the next. */
void MenuTailsDraw(unsigned line, MenuName above)
{
    u32 first;
    TileSet *tiles = tiles_of(line, &first);
    NamePicture one = picture_of(above);

    tiles_clear(tiles, first, HELP_TILES);
    stamp(line, above.column, &one, above.group, TAIL_FROM, TAIL_LINES, 0);
    tiles_changed(tiles, first, HELP_TILES);
}

/* The picture before an item's name into its line, from a dot on. */
void MenuNameLinePicture(unsigned line, unsigned column, u16 item, MenuNameGroup group)
{
    u32 first;
    TileSet *tiles = tiles_of(line, &first);

    for (unsigned y = 0; y < 8 && item != 0 && item < ITEM_NAMES; y++) {
        for (unsigned x = 0; x < 8; x++) {
            u8 dot = tile_at(&menu_tiles, item_names[item][0])->dots[y][x];

            if (dot != 0) {
                tile_at(tiles, first + HELP_COLUMNS + (column + x) / 8)->dots[y][(column + x) % 8]
                    = (u8)(dot + group * LETTER_COLOURS_EACH);
            }
        }
    }
    tiles_changed(tiles, first, HELP_TILES);
}

/* Narrow letters into a line that is drawn, from a dot on or up to one. */
static void stamp_narrow(unsigned line, unsigned column, bool ends_there, Bytes text, MenuNameGroup group)
{
    NamePicture made = { 0 };
    u32 first;
    TileSet *tiles = tiles_of(line, &first);

    (void)NarrowLettersPut(&made, 0, text);
    stamp_name(line, column - (ends_there ? NameDots(text) : 0), &made, group);
    tiles_changed(tiles, first, HELP_TILES);
}

void MenuNameLineNumber(unsigned line, unsigned end, u32 number, MenuNameGroup group)
{
    enum { MOST = 10, TEN = 10, ZERO = 0xD4 };
    u8 digits[MOST];
    unsigned at = MOST;

    do {
        digits[--at] = (u8)(ZERO + number % TEN);
        number /= TEN;
    } while (number != 0 && at != 0);
    stamp_narrow(line, end, true, (Bytes){ .at = digits + at, .size = MOST - at }, group);
}

/* ---- the cells ---- */

/* One row of cells of a line, the upper or the lower. */
static void place_row(MenuPlace at, unsigned line, unsigned column, unsigned cells, bool lower, u8 palette)
{
    u32 first;
    u8 look = (u8)(palette * LOOK_FIRST_PALETTE | (line >= FRONT_NAMES_LINE ? LOOK_IN_FRONT : 0));

    (void)tiles_of(line, &first);
    for (unsigned n = 0; n < cells; n++) {
        menu_cells[at + n] = menu_cell((u16)(first + (lower ? HELP_COLUMNS : 0) + column + n), look);
    }
}

void MenuNameLinePlace(MenuPlace at, unsigned line, unsigned cells)
{
    u8 palette = line >= FRONT_NAMES_LINE ? 0 : names_palette;

    place_row((MenuPlace)(at - MENU_ROW), line, 0, cells > FULL_NAME_CELLS ? cells : FULL_NAME_CELLS, false, palette);
    place_row(at, line, 0, cells, true, palette);
}

void MenuTailsPlace(MenuPlace at, unsigned line)
{
    place_row((MenuPlace)(at - MENU_ROW), line, 0, FULL_NAME_CELLS + 1, false, line >= FRONT_NAMES_LINE ? 0 : names_palette);
}

MenuPlace MenuKindPictureWrite(MenuPlace at, u16 item, u8 look)
{
    letter_look = look;
    menu_cells[at - MENU_ROW] = menu_letter_cell(LETTER_BLANK, look);
    if (item != 0 && item < ITEM_NAMES) {
        return MenuTextWrite(at, item_names[item], 1);
    }
    menu_cells[at] = menu_letter_cell(LETTER_BLANK, look);
    return at + 1;
}

/* ---- the lines of the screen ---- */

void MenuTailsRoom(unsigned lines, unsigned run)
{
    RunList *runs = &menu_lines[lines].runs;

    if (!menu_full_names() || run >= runs->count || runs->run[run].lines != ROW_LINES) {
        return;
    }
    runs->run[run].lines += TAIL_LINES;
    if (run + 1 < runs->count && runs->run[run + 1].lines > TAIL_LINES) {
        runs->run[run + 1].lines -= TAIL_LINES;
    }
}

/* ---- the bag ---- */

static bool there(u16 item)
{
    return item != 0 && item < ITEM_NAMES;
}

static MenuName bag_name(u16 item)
{
    enum { ROOM = FULL_NAME_CELLS * 8 + 1 };    /* the longest ends in a blank column */

    return (MenuName){ .of = NAME_OF_ITEM, .number = there(item) ? item : 0, .room = ROOM,
                       .group = there(item) && item_usable_here(item) ? NAMES_USABLE : NAMES_PLAIN };
}

/* A kind in capitals, as the cartridge has them, is too wide here: all but the first become small letters. */
static NamePicture kind_picture(u16 item)
{
    enum { CAPITAL_A = 0xA0, CAPITAL_Z = 0xB9, TO_SMALL = 26, MOST = 16, ROOM = FULL_NAME_KIND_CELLS * 8 };
    NamePicture made = { 0 };
    u8 letters[MOST];
    Bytes kind, text = { letters, 0 };

    if (!there(item)) {
        return made;
    }
    kind = block(&menu_item_kinds, item);
    for (u32 n = 0; n < kind.size && n < MOST && kind.at[n] != 0; n++) {
        bool capital = kind.at[n] >= CAPITAL_A && kind.at[n] <= CAPITAL_Z;

        letters[text.size++] = (u8)(kind.at[n] + (n != 0 && capital ? TO_SMALL : 0));
    }
    NamePictureMake(&made, text, ROOM);
    return made;
}

/* A row in narrow letters: the name, how many, and the kind in its capitals. */
static void draw_narrow_row(unsigned row, u16 item, unsigned count)
{
    enum { SIGN = 98, COUNT_END = 115, KIND = 120, KIND_MOST = 16 };
    enum { SMALL_A = 0xBA, SMALL_Z = 0xD3, TO_CAPITAL = 26 };
    static const u8 sign = 0x2D;
    static const MenuName none;
    MenuName name = bag_name(item);
    u8 letters[KIND_MOST];
    Bytes kind, text = { letters, 0 };

    MenuNameLineDraw(row, name, none);
    if (!there(item)) {
        return;
    }
    stamp_narrow(row, SIGN, false, (Bytes){ &sign, 1 }, name.group);
    MenuNameLineNumber(row, COUNT_END, count, name.group);
    kind = block(&menu_item_kinds, item);
    for (u32 n = 0; n < kind.size && n < KIND_MOST && kind.at[n] != 0; n++) {
        bool small = kind.at[n] >= SMALL_A && kind.at[n] <= SMALL_Z;

        letters[text.size++] = (u8)(kind.at[n] - (small ? TO_CAPITAL : 0));
    }
    stamp_narrow(row, KIND, false, text, NAMES_PLAIN);
}

void MenuNarrowBagRow(MenuPlace at, unsigned row, u16 item, unsigned count)
{
    enum { CELLS = 24 };

    draw_narrow_row(row, item, count);
    at = MenuKindPictureWrite(at, item, letter_look);
    MenuNameLinePlace(at, row, CELLS);
}

void MenuFullNameDraw(unsigned row, u16 item, u16 above)
{
    enum { COLUMN = KIND_AT * 8 + KIND_ASIDE };

    if (row == BAG_ROWS_IN_SIGHT && item == 0) {
        MenuTailsDraw(row, bag_name(above));
    } else {
        MenuNameLineDraw(row, bag_name(item), bag_name(above));
    }
    if (FULL_NAME_KINDS) {
        NamePicture kind = kind_picture(above);

        if (row == BAG_ROWS_IN_SIGHT && item == 0) {
            stamp(row, COLUMN, &kind, NAMES_PLAIN, TAIL_FROM, TAIL_LINES, 0);
        } else {
            stamp_tails(row, COLUMN, &kind, NAMES_PLAIN);
        }
        kind = kind_picture(item);
        stamp_name(row, COLUMN, &kind, NAMES_PLAIN);
    }
}

/* The plain colours beside the usable ones', and room for the letters: they are a line higher than the
   menus' own, and behind the last row there are its tails. */
void MenuFullNamesRoom(void)
{
    enum { USABLE_PALETTE = 2, LIST_LINE = 88, HIGHER = 1, LETTERS = 1 << LAYER_1 };
    enum { LIST_LINES = 3, LAST_RUN = 2 + BAG_ROWS_IN_SIGHT - 1 };

    if (!menu_full_names()) {
        return;
    }
    MenuFullNamesColours(USABLE_PALETTE, 1 << NAMES_PLAIN);
    MenuTailsRoom(LIST_LINES, LAST_RUN);
    for (unsigned n = 0; n < COUNT(menu_lines); n++) {
        RunList *runs = &menu_lines[n].runs;
        unsigned line = 0;

        if (menu_lines[n].kind != LINES_LAYERS) {
            continue;
        }
        for (unsigned at = 0; at + 1 < runs->count; at++) {
            line += runs->run[at].lines;
            if (line == LIST_LINE && (runs->run[at].value[0] & LETTERS) == 0 && (runs->run[at + 1].value[0] & LETTERS) != 0) {
                runs->run[at].lines -= HIGHER;
                runs->run[at + 1].lines += HIGHER;
            }
        }
    }
}

MenuPlace MenuFullNameWrite(MenuPlace at, u16 item, unsigned row)
{
    at = MenuKindPictureWrite(at, item, letter_look);
    MenuNameLinePlace(at, row, FULL_NAME_CELLS);
    return at + FULL_NAME_CELLS;
}

MenuPlace MenuFullNameKindWrite(MenuPlace at, unsigned row)
{
    place_row((MenuPlace)(at - MENU_ROW), row, KIND_AT, FULL_NAME_KIND_CELLS, false, names_palette);
    place_row(at, row, KIND_AT, FULL_NAME_KIND_CELLS, true, names_palette);
    return at + FULL_NAME_KIND_CELLS;
}
