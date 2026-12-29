/* battle_party.c: the party's part of the panel where there are full names: the frame between the enemies and the party
   stands two cells further right than in the original, so that every enemy's name has room, and the members' names are in
   the letters of those, with their points closed up. Not in the original. */
#include <string.h>

#include "btlgfx/btlgfx_figures.h"
#include "btlgfx/btlgfx_menus.h"
#include "data/btlgfx_windows_tables.h"

/*
 * What does not stand on cells is drawn into a picture that lies on the panel from its column FIRST on, with tiles of its
 * own in both sets that layer 3 can have. It has the panel's rows and the one below them for the tails of the last name
 * (battle_names.c says how a line's tails are drawn).
 */
enum {
    FIRST = PARTY_COLUMN, COLUMNS = 10, ROWS = WINDOW_ROWS + 1, TILES_USED = COLUMNS * ROWS,
    NAME_LINE = 7, TAIL_FROM = 16 - NAME_LINE, TAIL_LINE = 16 + 4, DIGITS_LINE = 8,
    HP_LETTERS = 3, MP_LETTERS = 2, LETTER_DOTS = 8
};
_Static_assert((int)TILES_USED <= (int)BATTLE_PARTY_TILES_COUNT, "the party's tiles");

/* By the way the gauges are shown: the picture's cells, and where things begin in it. AWAY: that is written in cells. */
enum { AWAY = 0xFF };
typedef struct PartyPlaces { u8 columns, name, room, hp, sign, mp; } PartyPlaces;
static const PartyPlaces places_by_gauges[] = {
    [GAUGES_NONE] = { .columns = 5, .name = 0, .room = 39, .hp = AWAY, .sign = AWAY, .mp = AWAY },
    [GAUGES_WITH_NAMES] = { .columns = 10, .name = 45, .room = 36, .hp = 0, .sign = 22, .mp = 27 },
    [GAUGES_AT_THE_END] = { .columns = 8, .name = 0, .room = 37, .hp = 37, .sign = 59, .mp = AWAY }
};
/* With narrow letters: `hp` and `mp` are where the numbers end, and the headings begin at `hp_word` and `mp_word`. */
typedef struct NarrowPlaces { PartyPlaces at; u8 hp_word, mp_word; } NarrowPlaces;
static const NarrowPlaces narrow_places[] = {
    [GAUGES_NONE] = { { .columns = 5, .name = 0, .room = 39, .hp = AWAY, .sign = AWAY, .mp = AWAY }, 0, 0 },
    [GAUGES_WITH_NAMES] = { { .columns = 10, .name = 45, .room = 36, .hp = 21, .sign = 23, .mp = 40 }, 0, 27 },
    [GAUGES_AT_THE_END] = { { .columns = 10, .name = 0, .room = 38, .hp = 59, .sign = 61, .mp = 79 }, 38, 64 }
};

static const PartyPlaces *party_places(void)
{
    return NarrowLettersThere() ? &narrow_places[battle_menu.gauges].at : &places_by_gauges[battle_menu.gauges];
}

typedef struct PartyLine { u8 name_colour, points_colour, hp[HP_LETTERS], mp[MP_LETTERS], sign; } PartyLine;
static struct PartyPicture {
    bool on, covered;                   /* a command window lies over what is at the left, whose rest is not to be seen */
    u8 there;                           /* bits: the members whose lines are drawn */
    PartyLine lines[MEMBERS];
} party;

/* The dots, 1 to 3, and with DULL those in the second colour. */
enum { DULL = 4 };
static u8 dots[ROWS * 8][COLUMNS * 8];

static u16 tile_of(unsigned row, unsigned column) { return (u16)(BATTLE_PARTY_TILES + row * COLUMNS + column); }

static bool is_own(unsigned row, unsigned column)
{
    return window_text[PAGE_PANEL][row][FIRST + column].tile == tile_of(row, column);
}

static void put_dot(unsigned line, unsigned x, u8 dot, u8 colour)
{
    if (dot != 0 && line < COUNT(dots) && x < COUNT(dots[0])) {
        dots[line][x] = (u8)(dot | (colour != TEXT_WHITE ? DULL : 0));
    }
}

static void draw_letters(unsigned line, unsigned x, const u8 *letters, unsigned count, unsigned apart, u8 colour)
{
    for (unsigned n = 0; n < count; n++) {
        for (unsigned y = 0; y < 8; y++) {
            for (unsigned column = 0; column < 8; column++) {
                put_dot(line + y, x + n * apart + column, battle_font[letters[n]].dots[y][column], colour);
            }
        }
    }
}

/* A name that the player has made of wide letters is in the battle's own, a little closer together. */
static void draw_name(unsigned member, const PartyPlaces *at, u8 colour)
{
    enum { CLOSER = 7 };
    const u8 *letters = game.names[member_figures[member].character];
    Bytes name = { .at = letters, .size = 0 };
    NamePicture picture_of_it;

    while (name.size < MEMBER_NAME_LETTERS && letters[name.size] != 0) {
        name.size++;
    }
    if (NameDots(name) > at->room) {
        const NameRows *rows = &member_name_rows[member];

        draw_letters(16 * member, at->name, rows->marks, MEMBER_NAME_LETTERS, CLOSER, colour);
        draw_letters(16 * member + DIGITS_LINE, at->name, rows->letters, MEMBER_NAME_LETTERS, CLOSER, colour);
        return;
    }
    NamePictureMake(&picture_of_it, name, at->room);
    for (unsigned y = 0; y < GLYPH_ROWS; y++) {
        unsigned line = 16 * member + (y < TAIL_FROM ? NAME_LINE + y : TAIL_LINE + y - TAIL_FROM);

        for (unsigned x = 0; x < at->room; x++) {
            put_dot(line, at->name + x, picture_of_it.dots[y][x], colour);
        }
    }
}

static void draw_points(unsigned member, const PartyPlaces *at)
{
    const PartyLine *of = &party.lines[member];
    unsigned line = 16 * member + DIGITS_LINE;

    if (NarrowLettersThere()) {
        enum { DIGIT_FROM = 1, SIGN_FROM = 3 };     /* the first dots of the letters in their cells */

        draw_letters(line, at->hp - HP_LETTERS * BATTLE_DIGIT_DOTS - DIGIT_FROM, of->hp, HP_LETTERS, BATTLE_DIGIT_DOTS,
                     of->points_colour);
        draw_letters(line, at->sign - SIGN_FROM, &of->sign, 1, LETTER_DOTS, of->points_colour);
        draw_letters(line, at->mp - MP_LETTERS * BATTLE_DIGIT_DOTS - DIGIT_FROM, of->mp, MP_LETTERS, BATTLE_DIGIT_DOTS,
                     of->points_colour);
        return;
    }
    draw_letters(line, at->hp, of->hp, HP_LETTERS, LETTER_DOTS, of->points_colour);
    draw_letters(line, at->sign, &of->sign, 1, LETTER_DOTS, of->points_colour);
    if (at->mp != AWAY) {
        draw_letters(line, at->mp, of->mp, MP_LETTERS, LETTER_DOTS, of->points_colour);
    }
}

static void draw_headings(const PartyPlaces *at)
{
    static const u8 hp[] = { LETTER_H, LETTER_P }, mp[] = { LETTER_M, LETTER_P };

    if (NarrowLettersThere()) {         /* the battle's own two words, over the numbers */
        const NarrowPlaces *narrow = &narrow_places[battle_menu.gauges];

        draw_letters(0, narrow->hp_word, hp, COUNT(hp), LETTER_DOTS, TEXT_WHITE);
        draw_letters(0, narrow->mp_word, mp, COUNT(mp), LETTER_DOTS, TEXT_WHITE);
        return;
    }
    draw_letters(0, at->hp, hp, COUNT(hp), LETTER_DOTS, TEXT_WHITE);
    if (at->mp != AWAY) {
        draw_letters(0, at->mp, mp, COUNT(mp), LETTER_DOTS, TEXT_WHITE);
    }
}

/* A cell has the colours of one palette. Where both meet it is the white one, whose second colour is the brightest of the
   other's. */
static void make_tile(unsigned row, unsigned column)
{
    static const u8 as_white[4] = { 0, 1, 2, 2 };
    Tile tile;
    bool white = false, dull = false;

    for (unsigned n = 0; n < 64; n++) {
        u8 dot = dots[row * 8 + n / 8][column * 8 + n % 8];

        white |= dot != 0 && (dot & DULL) == 0;
        dull |= (dot & DULL) != 0;
    }
    for (unsigned n = 0; n < 64; n++) {
        u8 dot = dots[row * 8 + n / 8][column * 8 + n % 8];

        tile.dots[n / 8][n % 8] = white && (dot & DULL) != 0 ? as_white[dot & 3] : dot & 3;
    }
    *tile_at(&field_over_tiles, tile_of(row, column)) = tile;
    *tile_at(&effect_layer_tiles, tile_of(row, column)) = tile;
    if (row < WINDOW_ROWS && is_own(row, column)) {
        window_text[PAGE_PANEL][row][FIRST + column].palette = dull && !white ? TEXT_YELLOW : TEXT_WHITE;
    }
}

static void draw(void)
{
    const PartyPlaces *at = party_places();
    bool name_is_left = at->name == 0;

    memset(dots, 0, sizeof dots);
    if (at->hp != AWAY && (name_is_left || !party.covered)) {
        draw_headings(at);
    }
    for (unsigned member = 0; member < MEMBERS; member++) {
        if ((party.there >> member & 1) == 0) {
            continue;
        }
        if (!name_is_left || !party.covered) {
            draw_name(member, at, party.lines[member].name_colour);
        }
        if (at->hp != AWAY && (name_is_left || !party.covered)) {
            draw_points(member, at);
        }
    }
    for (unsigned row = 0; row < ROWS; row++) {
        for (unsigned column = 0; column < COLUMNS; column++) {
            make_tile(row, column);
        }
    }
    tiles_changed(&field_over_tiles, BATTLE_PARTY_TILES, TILES_USED);
    tiles_changed(&effect_layer_tiles, BATTLE_PARTY_TILES, TILES_USED);
}

/* ---- for the panel ---- */

void battle_party_clear(void)
{
    if (party.on) {
        memset(&party, 0, sizeof party);
        tiles_clear(&field_over_tiles, BATTLE_PARTY_TILES, TILES_USED);
        tiles_clear(&effect_layer_tiles, BATTLE_PARTY_TILES, TILES_USED);
    }
}

void battle_party_open(bool covered)
{
    party.on = true;
    party.covered = covered;
    for (unsigned row = 0; row < WINDOW_ROWS; row++) {
        for (unsigned column = 0; column < party_places()->columns; column++) {
            window_text[PAGE_PANEL][row][FIRST + column] = (Cell){
                .tile = tile_of(row, column), .palette = TEXT_WHITE, .priority = 1
            };
        }
    }
    draw();
}

void battle_party_name(unsigned member, u8 colour)
{
    if (party.on) {
        party.there |= (u8)(1u << member);
        party.lines[member].name_colour = colour;
        draw();
    }
}

void battle_party_points(unsigned member, const u8 *hp, const u8 *mp, u8 colour)
{
    PartyLine line = party.lines[member];

    memcpy(line.hp, hp, sizeof line.hp);
    memcpy(line.mp, mp, sizeof line.mp);
    line.sign = LETTER_SIGN;
    line.points_colour = colour;
    if (party.on && memcmp(&line, &party.lines[member], sizeof line) != 0) {
        party.lines[member] = line;
        draw();
    }
}

bool battle_party_tails(unsigned column, Cell *cell)
{
    unsigned n = column - FIRST;
    bool dull = false, any = false;

    if (!party.on || n >= COLUMNS || !is_own(WINDOW_ROWS - 1, n)) {
        return false;
    }
    for (unsigned dot = 0; dot < 64; dot++) {
        u8 one = dots[WINDOW_ROWS * 8 + dot / 8][n * 8 + dot % 8];

        any |= one != 0;
        dull |= (one & DULL) != 0;
    }
    if (any) {
        *cell = (Cell){ .tile = tile_of(WINDOW_ROWS, n), .palette = dull ? TEXT_YELLOW : TEXT_WHITE, .priority = 1 };
    }
    return any;
}

/* The panel's frame, with the part between the enemies and the party where it belongs. */
void battle_panel_frame(void)
{
    enum { DIVIDER = 12, MOVED = PARTY_COLUMN - 1 - DIVIDER, PATTERN = 4 };

    memcpy(window_frame, window_frames[FRAME_PANEL], sizeof window_frame);
    for (unsigned row = 0; row < WINDOW_ROWS && FullNamesThere(); row++) {
        window_frame[row][DIVIDER + MOVED] = window_frame[row][DIVIDER];
        for (unsigned n = 0; n < MOVED; n++) {
            window_frame[row][DIVIDER + n] = window_frame[row][DIVIDER + n - PATTERN];
        }
    }
}
