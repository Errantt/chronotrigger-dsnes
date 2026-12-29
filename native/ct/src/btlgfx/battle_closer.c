/* battle_closer.c: with narrow letters, the numbers beside the battle's two lists: the battle's own, a dot closer together
   than its cells are, and the word behind an item in the letters of the names. Not in the original. */
#include <string.h>

#include "btlgfx/btlgfx_menus.h"
#include "data/btlgfx_windows_tables.h"

/* Tiles of its own in both sets that layer 3 can have: a row of cells for each line of a list, and one for the word, which
   is the same in all lines. */
enum {
    COUNT_CELLS = 2, POINTS_CELLS = 7, WORD_CELLS = 4,
    COUNTS = BATTLE_CLOSER_TILES, POINTS = COUNTS + WINDOW_LIST_LINES * COUNT_CELLS,
    WORD = POINTS + WINDOW_LIST_LINES * POINTS_CELLS, TILES_END = WORD + WORD_CELLS
};
_Static_assert((int)TILES_END <= (int)BATTLE_CLOSER_TILES + (int)BATTLE_CLOSER_TILES_COUNT, "the tiles beside the lists");

static void begin(unsigned first, unsigned cells)
{
    tiles_clear(&field_over_tiles, first, cells);
    tiles_clear(&effect_layer_tiles, first, cells);
}

static void put_dot(unsigned first, unsigned cells, unsigned x, unsigned y, u8 dot)
{
    if (dot != 0 && x < cells * 8) {
        tile_at(&field_over_tiles, first + x / 8)->dots[y][x % 8] = dot;
        tile_at(&effect_layer_tiles, first + x / 8)->dots[y][x % 8] = dot;
    }
}

static void put_own(unsigned first, unsigned cells, unsigned x, u8 letter)
{
    for (unsigned y = 0; y < 8; y++) {
        for (unsigned column = 0; column < 8; column++) {
            put_dot(first, cells, x + column, y, battle_font[letter].dots[y][column]);
        }
    }
}

static void place(WindowPage page, unsigned line, unsigned column, unsigned first, unsigned cells, u8 colour)
{
    tiles_changed(&field_over_tiles, first, cells);
    tiles_changed(&effect_layer_tiles, first, cells);
    for (unsigned n = 0; n < cells; n++) {
        window_text[page][2 * line + 1][column + n] = (Cell){ .tile = (u16)(first + n), .palette = colour, .priority = 1 };
    }
}

void battle_count_closer(unsigned line, unsigned column, const u8 *digits, u8 colour)
{
    unsigned first = COUNTS + line * COUNT_CELLS;

    begin(first, COUNT_CELLS);
    for (unsigned n = 0; n < COUNT_CELLS; n++) {
        put_own(first, COUNT_CELLS, n * BATTLE_DIGIT_DOTS, digits[n]);
    }
    place(PAGE_ITEMS, line, column, first, COUNT_CELLS, colour);
}

void battle_word_closer(unsigned line, unsigned column, const u8 *word, unsigned letters, u8 colour)
{
    enum { ASIDE = 2 };                 /* where the battle's own word begins in its cell */
    NamePicture made = { 0 };

    (void)NarrowLettersPut(&made, ASIDE, (Bytes){ .at = word, .size = letters });
    begin(WORD, WORD_CELLS);
    for (unsigned y = 0; y < NARROW_ROWS; y++) {
        for (unsigned x = 0; x < WORD_CELLS * 8; x++) {
            put_dot(WORD, WORD_CELLS, x, y, made.dots[1 + y][x]);
        }
    }
    place(PAGE_ITEMS, line, column, WORD, WORD_CELLS, colour);
}

/* The cells from the points on have been written: they are set again, closer by a dot behind each number. */
void battle_points_closer(unsigned line, unsigned column)
{
    static const u8 closer[POINTS_CELLS] = { 0, 1, 1, 1, 1, 1, 2 };
    unsigned first = POINTS + line * POINTS_CELLS;

    begin(first, POINTS_CELLS);
    for (unsigned n = 0; n < POINTS_CELLS; n++) {
        const Cell *cell = &window_text[PAGE_TECHNIQUES][2 * line + 1][column + n];

        put_own(first, POINTS_CELLS, n * 8 - closer[n], (u8)(cell->tile - FIELD_OVER_LETTERS));
    }
    place(PAGE_TECHNIQUES, line, column, first, POINTS_CELLS, TEXT_WHITE);
}
