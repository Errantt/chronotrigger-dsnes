/* narrow_text.c: the menus' words and numbers in the narrow letters (world/names.h). Not in the original. */
#include <string.h>

#include "menu/menu_party.h"
#include "menu/narrow_text.h"
#include "world/names.h"

/*
 * The pages stay as the texts write them, a letter in a cell. Only when a row is shown are its letters taken together to
 * words and numbers, and drawn into tiles that this row of the picture has for itself. Words begin where they begin in
 * the page; numbers end where they end there. All letters are narrower than a cell, so nothing takes more room than it had.
 */
enum { DOTS = MENU_ROW * 8, PIECES = MENU_ROW, PIECE_LETTERS = MENU_ROW };
enum {
    CAPITAL_A = 0xA0, SMALL_Z = 0xD3, ZERO = 0xD4, NINE = 0xDD, EXCLAMATION = 0xDE, QUESTION = 0xDF, SLASH = 0xE0,
    APOSTROPHE = 0xE7, POINT = 0xE8, COMMA = 0xE9, HYPHEN = 0xEB, GAP = 0xEF, COLON = 0x2D,
    LETTER_L = CAPITAL_A + 11, LETTER_V = CAPITAL_A + 21
};

typedef struct Piece {
    u8 first, behind;                   /* its columns */
    bool number;                        /* it keeps its end */
    u8 letters[PIECE_LETTERS], count;
    Cell look;
} Piece;

static bool on_letters_page(Cell cell) { return cell.tile < NARROW_LETTERS && !cell.hflip && !cell.vflip; }

static bool is_digit(Cell cell) { return on_letters_page(cell) && cell.tile >= ZERO && cell.tile <= NINE; }

static bool is_letter(Cell cell)
{
    if (!on_letters_page(cell)) {
        return false;
    }
    switch (cell.tile) {
    case EXCLAMATION: case QUESTION: case SLASH: case APOSTROPHE: case POINT: case COMMA: case HYPHEN: case COLON:
        return true;
    default:
        return cell.tile >= CAPITAL_A && cell.tile <= NINE;
    }
}

static bool is_blank(Cell cell)
{
    return cell.tile == 0 || (on_letters_page(cell) && (cell.tile == LETTER_BLANK || cell.tile == GAP));
}

static bool same_look(Cell one, Cell other)
{
    return one.palette == other.palette && one.priority == other.priority;
}

static void take(Piece *to, const Cell *row, unsigned end)
{
    while (to->behind < end) {
        to->letters[to->count++] = is_blank(row[to->behind]) ? GAP : (u8)row[to->behind].tile;
        to->behind++;
    }
}

/* The column behind the letters that belong to a number or a word from `at` on. */
static unsigned run_end(const Cell *row, unsigned at, bool number)
{
    unsigned end = at;

    while (end < MENU_ROW && is_letter(row[end]) && same_look(row[end], row[at])
           && (number ? is_digit(row[end]) || (end != at && (row[end].tile == SLASH || row[end].tile == COLON))
                      : !is_digit(row[end]))) {
        end++;
    }
    return end;
}

/* The next letter behind no more than `gaps` blanks, or MENU_ROW. */
static unsigned next_letter(const Cell *row, unsigned at, unsigned gaps)
{
    unsigned to = at;

    while (to < MENU_ROW && to - at < gaps && is_blank(row[to])) {
        to++;
    }
    return to < MENU_ROW && is_letter(row[to]) ? to : MENU_ROW;
}

/* The screen that is seen: the first one shows, below its row of pictures, that of the choice under the hand. */
static unsigned seen_screen(void)
{
    return menu_screen == SCREEN_MAIN ? main_choice + 1u : menu_screen;
}

/* "LV" before a number: they are one piece, whose number keeps its end. Where games are saved and loaded they are two,
   as "MP" and its number are in the line below. */
static bool level_apart(void)
{
    return seen_screen() == SCREEN_SAVING || menu_screen == SCREEN_SAVE_ALONE || menu_screen == SCREEN_FILES;
}

static bool is_level_word(const Cell *row, unsigned at)
{
    enum { LETTERS = 2 };

    return at + LETTERS < MENU_ROW && row[at].tile == LETTER_L && row[at + 1].tile == LETTER_V
        && run_end(row, at, false) == at + LETTERS;
}

static bool is_level(const Cell *row, unsigned at)
{
    enum { LETTERS = 2 };
    unsigned next = at + LETTERS < MENU_ROW ? next_letter(row, at + LETTERS, 1) : MENU_ROW;

    return !level_apart() && next != MENU_ROW && is_digit(row[next]) && is_level_word(row, at)
        && same_look(row[next], row[at]);
}

static Piece piece_from(const Cell *row, unsigned at)
{
    enum { WORD_GAPS = 1, SHORT_WORD_GAPS = 2, SLASH_GAPS = 2 };
    Piece piece = { .first = (u8)at, .behind = (u8)at, .number = is_digit(row[at]), .look = row[at], .count = 0 };
    unsigned next;

    take(&piece, row, run_end(row, at, piece.number));
    if (piece.number) {
        /* "99/ 99"; and "500G" */
        while (piece.letters[piece.count - 1] == SLASH && (next = next_letter(row, piece.behind, SLASH_GAPS)) != MENU_ROW
               && is_digit(row[next]) && same_look(row[next], row[at])) {
            take(&piece, row, run_end(row, next, true));
        }
        next = next_letter(row, piece.behind, 0);
        if (next != MENU_ROW && same_look(row[next], row[at]) && run_end(row, next, false) == next + 1) {
            take(&piece, row, next + 1);
        }
        return piece;
    }
    if (level_apart() && is_level_word(row, at)) {
        return piece;
    }
    /* "LV50" is a number */
    if (is_level(row, at)) {
        take(&piece, row, run_end(row, next_letter(row, piece.behind, 1), true));
        piece.number = true;
        return piece;
    }
    /* Words with a blank between them go together, or with two behind a short form ("MAG.  DEF."), but not a single
       letter: that is a button's, or one of many side by side. */
    while ((next = next_letter(row, piece.behind, piece.letters[piece.count - 1] == POINT ? SHORT_WORD_GAPS : WORD_GAPS))
               != MENU_ROW && !is_digit(row[next])
           && !is_level(row, next) && !(level_apart() && is_level_word(row, next)) && same_look(row[next], row[at])) {
        unsigned end = run_end(row, next, false);

        if (piece.count == 1 || end == next + 1) {
            break;
        }
        piece.letters[piece.count++] = GAP;
        piece.behind = (u8)next;
        take(&piece, row, end);
    }
    return piece;
}

/* ---- where a piece goes ---- */

static Piece pieces[PIECES];
static unsigned piece_count;

/* A word in the left half with no number beside it: the name of the place for which the list is. */
static bool stands_alone(unsigned half_end)
{
    for (unsigned n = 0; n < piece_count; n++) {
        if (pieces[n].number && pieces[n].first < half_end) {
            return false;
        }
    }
    return true;
}

/* "Buy" and "Sell" beside each other, to choose from; else one of them is over its list. */
static bool words_beside(unsigned end)
{
    unsigned words = 0;

    for (unsigned n = 0; n < piece_count; n++) {
        words += !pieces[n].number && pieces[n].behind <= end;
    }
    return words > 1;
}

/* How many dots further right than in the page, where a screen is laid out for the narrow letters. The page's rows have the
   screen twice, one below the other. */
static int aside(const Piece *piece, unsigned page_row)
{
    enum { SCREEN_ROWS = 32 };
    enum { GEAR_RIGHT = 14, GEAR_NAME_ROWS = 12, GEAR_LAST = 28, GEAR_ASIDE = 8, GEAR_NAME_ASIDE = 4 };
    enum { GEAR_SECOND = 20, GEAR_SECOND_LESS = 3 };        /* "STAM." as far before its number as in the original */
    enum { SHOP_LISTS = 4, SHOP_LISTS_END = 23, SHOP_LEFT_END = 12, SHOP_WORD_ROWS = 8, SHOP_WORD = 8, SHOP_NUMBER = 16 };
    enum { SHOP_SELL_FROM = 6 };
    enum { SPEEDS_END = 6, SPEEDS_SLOW = 21, SLOW_ASIDE = 7 };      /* "Slow" ends as far behind the 8 as in the original */
    unsigned row = page_row % SCREEN_ROWS;

    if (seen_screen() == SCREEN_SETTINGS && page_row < SPEEDS_END && piece->first >= SPEEDS_SLOW && !piece->number) {
        return SLOW_ASIDE;
    }

    if (menu_wide() == WIDE_GEAR && piece->first >= GEAR_RIGHT) {
        return piece->number ? (piece->behind >= GEAR_LAST ? 0 : GEAR_ASIDE)
                             : row < GEAR_NAME_ROWS ? GEAR_NAME_ASIDE
                             : GEAR_ASIDE - (piece->first >= GEAR_SECOND ? GEAR_SECOND_LESS : 0);
    }
    if (menu_wide() == WIDE_GEAR) {
        return piece->number || stands_alone(GEAR_RIGHT) ? GEAR_ASIDE : 0;
    }
    if (menu_wide() == WIDE_SHOP && page_row >= SHOP_LISTS && page_row < SHOP_LISTS_END && piece->behind <= SHOP_LEFT_END) {
        if (!piece->number && row < SHOP_WORD_ROWS && words_beside(SHOP_LEFT_END)) {
            return piece->first < SHOP_SELL_FROM ? 0 : -NARROW_SELL_ASIDE;
        }
        return piece->number ? -SHOP_NUMBER : row < SHOP_WORD_ROWS ? -SHOP_WORD : 0;
    }
    return 0;
}

/* ---- the row ---- */

bool MenuNarrowText(int layer)
{
    return layer != LAYER_2 && menu_screen != SCREEN_NAMING && NarrowLettersThere();
}

void MenuNarrowTake(Cell *row)
{
    piece_count = 0;
    for (unsigned at = 0; at < MENU_ROW; at++) {
        Piece piece;

        if (!is_letter(row[at])) {
            continue;
        }
        piece = piece_from(row, at);
        at = piece.behind - 1u;
        if (seen_screen() == SCREEN_SETTINGS && piece.number) {
            continue;                   /* a row of numbers to choose from */
        }
        if (piece.count == 1 && !piece.number) {
            continue;                   /* a letter by itself stays as it is */
        }
        for (unsigned n = piece.first; n < piece.behind; n++) {
            row[n].tile = LETTER_BLANK;
        }
        pieces[piece_count++] = piece;
    }
}

/* The menus' own letters have the second four colours of a palette, which is all that some palettes have: those of a
   value that gets better or worse. The narrow ones have them where the letter they stand for does. */
static u8 colours_from(TileSet *tiles, u8 letter)
{
    enum { HALF = 4 };
    const Tile *own = tile_at(tiles, letter);

    for (unsigned y = 0; y < 8; y++) {
        for (unsigned x = 0; x < 8; x++) {
            if (own->dots[y][x] >= HALF) {
                return HALF;
            }
        }
    }
    return 0;
}

void MenuNarrowPut(int layer, unsigned seen_row, unsigned page_row, Cell *row)
{
    static NamePicture made;
    static bool used[MENU_PAGES][PAGE_ROWS];
    TileSet *tiles = layer == LAYER_3 ? &menu_front_tiles : &menu_tiles;
    u32 first = (layer == LAYER_3 ? FRONT_NARROW : TILES_NARROW) + seen_row * MENU_ROW;

    if (piece_count == 0 && !used[layer][seen_row]) {
        return;
    }
    used[layer][seen_row] = piece_count != 0;
    tiles_clear(tiles, first, MENU_ROW);
    for (unsigned n = 0; n < piece_count; n++) {
        const Piece *piece = &pieces[n];
        Bytes text = { .at = piece->letters, .size = piece->count };
        unsigned wide = NameDots(text);
        u8 colours = colours_from(tiles, piece->letters[0]);
        int from = (piece->number ? piece->behind * 8 - (int)wide : piece->first * 8) + aside(piece, page_row);

        memset(&made, 0, sizeof made);
        (void)NarrowLettersPut(&made, 0, text);
        for (unsigned x = 0; x < wide && x < NAME_DOTS_MOST; x++) {
            unsigned at = (unsigned)from + x;

            for (unsigned y = 0; y < NARROW_ROWS && at < DOTS; y++) {
                u8 dot = made.dots[1 + y][x];

                if (dot != 0) {
                    tile_at(tiles, first + at / 8)->dots[y][at % 8] = (u8)(dot + colours);
                }
            }
            if (at < DOTS) {
                row[at / 8] = piece->look;
                row[at / 8].tile = (u16)(first + at / 8);
            }
        }
    }
    tiles_changed(tiles, first, MENU_ROW);
}
