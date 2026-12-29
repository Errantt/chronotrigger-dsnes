/* battle_names.c: full names (world/names.h) in the battle's windows. Not in the original. */
#include <string.h>

#include "btlgfx/btlgfx_menus.h"

/*
 * Each line of a page has tiles of its own, NAME_COLUMNS wide and two rows high, in both sets that layer 3 can have. The
 * letters stand on the same line as the battle's own. So their tails (g, p, y) reach two lines under the line's cells,
 * and are drawn into those of the next one, over its letters; the last line has a row of cells more for them. A cell has
 * one colour: that of the tails, where there are any.
 */
enum {
    NAME_COLUMNS = 16, LINE_TILES = 2 * NAME_COLUMNS, PAGE_LINES = WINDOW_LIST_LINES + 1,
    PAGE_TILES = PAGE_LINES * LINE_TILES,
    FIRST_LINE = 7, TAIL_FROM = 16 - FIRST_LINE, TAIL_LINES = GLYPH_ROWS - TAIL_FROM,
    SEEN_FROM = 4                       /* of a line's 16 rows of dots the window shows those from here on */
};
_Static_assert((int)WINDOW_PAGES * PAGE_TILES <= (int)BATTLE_NAME_TILES_COUNT, "the names' tiles");

static u8 name_column[WINDOW_PAGES];    /* where a page's names begin */
static bool names_on[WINDOW_PAGES];

static u16 tile_of(WindowPage page, unsigned line, unsigned column)
{
    return (u16)(BATTLE_NAME_TILES + page * PAGE_TILES + line * LINE_TILES + column);
}

static void changed(WindowPage page)
{
    tiles_changed(&field_over_tiles, tile_of(page, 0, 0), PAGE_TILES);
    tiles_changed(&effect_layer_tiles, tile_of(page, 0, 0), PAGE_TILES);
}

void battle_names_clear(WindowPage page)
{
    if (names_on[page]) {
        names_on[page] = false;
        tiles_clear(&field_over_tiles, tile_of(page, 0, 0), PAGE_TILES);
        tiles_clear(&effect_layer_tiles, tile_of(page, 0, 0), PAGE_TILES);
    }
}

static void stamp(WindowPage page, unsigned line, unsigned aside, const NamePicture *of, unsigned from, unsigned lines, unsigned to)
{
    for (unsigned y = 0; y < lines; y++) {
        for (unsigned x = aside; x < NAME_COLUMNS * 8; x++) {
            u8 dot = of->dots[from + y][x - aside];
            unsigned row = to + y;
            u16 tile = (u16)(tile_of(page, line, x / 8) + (row >= 8 ? NAME_COLUMNS : 0));

            if (dot != 0) {
                tile_at(&field_over_tiles, tile)->dots[row & 7][x & 7] = dot;
                tile_at(&effect_layer_tiles, tile)->dots[row & 7][x & 7] = dot;
            }
        }
    }
}

static void place(WindowPage page, unsigned line, bool lower, unsigned column, unsigned cells, u8 colour)
{
    for (unsigned n = 0; n < cells; n++) {
        window_text[page][2 * line + lower][column + n] = (Cell){
            .tile = (u16)(tile_of(page, line, n) + (lower ? NAME_COLUMNS : 0)), .palette = colour, .priority = 1
        };
    }
}

void battle_name_put(WindowPage page, unsigned line, unsigned column, NameOf of, u16 number, unsigned room, u8 colour)
{
    battle_name_put_at(page, line, column * 8, of, number, room, colour);
}

void battle_name_put_at(WindowPage page, unsigned line, unsigned dot, NameOf of, u16 number, unsigned room, u8 colour)
{
    NamePicture picture_of_it;
    unsigned column = dot / 8, aside = dot % 8, cells = (aside + room + 7) / 8;

    NamePictureMake(&picture_of_it, NameThatFits(of, number, room), room);
    names_on[page] = true;
    name_column[page] = (u8)column;
    stamp(page, line, aside, &picture_of_it, 0, TAIL_FROM, FIRST_LINE);
    stamp(page, line + 1, aside, &picture_of_it, TAIL_FROM, TAIL_LINES, SEEN_FROM);
    changed(page);
    place(page, line, false, column, cells, colour);
    place(page, line, true, column, cells, colour);
    if (line + 1 < WINDOW_LIST_LINES) {
        place(page, line + 1, false, column, cells, colour);
    }
}

static bool has_tails(WindowPage page, unsigned line, unsigned column)
{
    const Tile *tile = tile_at(&field_over_tiles, tile_of(page, line, column));

    for (unsigned y = 0; y < TAIL_LINES; y++) {
        for (unsigned x = 0; x < 8; x++) {
            if (tile->dots[SEEN_FROM + y][x] != 0) {
                return true;
            }
        }
    }
    return false;
}

/* The page is to be shown: the row over a line's letters has the colour of the tails in it, else that of the letters. */
void battle_names_show(WindowPage page)
{
    enum { TEXT_ROW = MAP_ROW_TEXT - FIELD_BATTLE_ROWS };
    bool here = names_on[page];

    if (!FullNamesThere()) {
        return;
    }
    for (unsigned column = 0; column < WINDOW_COLUMNS; column++) {
        unsigned n = column - name_column[page];
        bool inside = here && n < NAME_COLUMNS;
        Cell tails = text_cell(LETTER_BLANK, TEXT_WHITE);

        for (unsigned line = 0; line < WINDOW_LIST_LINES && inside; line++) {
            Cell *cell = &window_text[page][2 * line][column];

            if (cell->tile == tile_of(page, line, n)) {
                cell->palette = window_text[page][line != 0 && has_tails(page, line, n) ? 2 * line - 1 : 2 * line + 1]
                                           [column].palette;
            }
        }
        /* only under a name that no command window lies over */
        if (inside && window_text[page][WINDOW_ROWS - 1][column].tile == tile_of(page, WINDOW_LIST_LINES - 1, n) + NAME_COLUMNS
            && has_tails(page, WINDOW_LIST_LINES, n)) {
            tails = (Cell){ .tile = tile_of(page, WINDOW_LIST_LINES, n),
                            .palette = window_text[page][WINDOW_ROWS - 1][column].palette, .priority = 1 };
        }
        if (page == PAGE_PANEL) {
            (void)battle_party_tails(column, &tails);
        }
        battle_text_put(TEXT_ROW + WINDOW_ROWS, column, tails);
    }
}
