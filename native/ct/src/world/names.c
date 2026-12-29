/* names.c: the names in full (names.h). */
#include <string.h>

#include "system/language.h"
#include "world/names.h"

enum { APOSTROPHE = 0xE7, GAP = 0xEF, BLANK = 0xFF };      /* between words: the cartridge's names have either */

bool FullNamesThere(void)
{
    return !JP && item_full_names.count == ITEM_NAMES && technique_full_names.count == TECHNIQUE_NAMES
        && enemy_full_names.count == ENEMY_NAMES;
}

bool NarrowLettersThere(void) { return narrow_letters != NULL && FullNamesThere(); }

Bytes FullName(NameOf of, u16 number)
{
    static const BlockSet *const all[] = {
        [NAME_OF_ITEM] = &item_full_names, [NAME_OF_TECHNIQUE] = &technique_full_names,
        [NAME_OF_ENEMY] = &enemy_full_names
    };
    Bytes name = { 0 };

    if (number < all[of]->count) {
        name = block(all[of], number);
        while (name.size != 0 && name.at[name.size - 1] == 0) {
            name.size--;
        }
    }
    return name;
}

Bytes CartridgeName(NameOf of, u16 number)
{
    const u8 *row = of == NAME_OF_ITEM ? item_names[number] : of == NAME_OF_ENEMY ? enemy_names[number]
                                                                                   : technique_names[number];
    bool picture = of == NAME_OF_ITEM || (of == NAME_OF_TECHNIQUE && row[0] == NAME_PICTURE);
    Bytes name = { .at = row + picture, .size = NAME_ROW - picture };

    while (name.size != 0 && (name.at[name.size - 1] == GAP || name.at[name.size - 1] == BLANK)) {
        name.size--;
    }
    return name;
}

static u8 letter_of(Bytes name, u32 n) { return name.at[n] == BLANK ? GAP : name.at[n]; }

static unsigned letter_dots(u8 letter)
{
    return NarrowLettersThere() ? narrow_letter_widths[letter] : text_glyph_widths[letter];
}

unsigned NameDots(Bytes name)
{
    unsigned dots = 0;

    for (u32 n = 0; n < name.size; n++) {
        dots += letter_dots(letter_of(name, n));
    }
    return dots;
}

/* What the gaps of a name can lose, or its apostrophes. */
static unsigned less_in(Bytes name, u8 letter, unsigned each)
{
    unsigned less = 0;

    for (u32 n = 0; n < name.size; n++) {
        less += letter_of(name, n) == letter ? each : 0;
    }
    return less;
}

static unsigned apostrophes_less(Bytes name)
{
    return NarrowLettersThere() ? less_in(name, APOSTROPHE, NAME_APOSTROPHE_LESS) : 0;
}

Bytes NameThatFits(NameOf of, u16 number, unsigned room)
{
    Bytes name = FullName(of, number);

    return NameDots(name) <= room + less_in(name, GAP, NAME_GAP_LESS) + apostrophes_less(name) ? name : CartridgeName(of, number);
}

/* The dots of the letters lie over the dark shadow of the ones beside them, and that over the grey. */
static void put_narrow(NamePicture *to, unsigned column, u8 letter)
{
    enum { DOWN = 1 };                  /* the dialogues' letters have a row over the capitals */
    static const u8 above[4] = { 0, 2, 1, 3 };

    for (unsigned row = 0; row < NARROW_ROWS; row++) {
        for (unsigned x = 0; x < 8 && column + x < NAME_DOTS_MOST; x++) {
            u8 dot = narrow_letters[letter].dots[row][x], *there = &to->dots[DOWN + row][column + x];

            if (above[dot] > above[*there]) {
                *there = dot;
            }
        }
    }
}

unsigned NarrowLettersPut(NamePicture *to, unsigned column, Bytes text)
{
    unsigned at = column;

    for (u32 n = 0; n < text.size; n++) {
        put_narrow(to, at, letter_of(text, n));
        at += narrow_letter_widths[letter_of(text, n)];
    }
    return at - column;
}

void NamePictureMake(NamePicture *to, Bytes name, unsigned room)
{
    unsigned wide = NameDots(name), over = wide > room ? wide - room : 0, at = 0;
    unsigned gaps = less_in(name, GAP, NAME_GAP_LESS), closer = over > gaps ? over - gaps : 0;

    memset(to, 0, sizeof *to);
    for (u32 n = 0; n < name.size; n++) {
        u8 letter = letter_of(name, n);
        unsigned less = 0;

        if (letter == GAP) {
            less = over < NAME_GAP_LESS ? over : NAME_GAP_LESS;
        } else if (letter == APOSTROPHE && NarrowLettersThere() && closer != 0) {
            less = NAME_APOSTROPHE_LESS;
            closer -= less;
        }

        if (NarrowLettersThere()) {
            put_narrow(to, at, letter);
        }
        /* A letter takes the place of what the one before it has there. */
        for (unsigned row = 0; row < GLYPH_ROWS && !NarrowLettersThere(); row++) {
            for (unsigned x = 0; x < GLYPH_COLUMNS && at + x < NAME_DOTS_MOST; x++) {
                to->dots[row][at + x] = text_glyphs[letter].dots[row][x];
            }
        }
        at += letter_dots(letter) - less;
        over -= less;
    }
}
