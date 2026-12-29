/*
 * names.h: the names of items, techniques and enemies in full, in the letters of the dialogues, which take less room than
 * the menus' and the battle's own. Not in the original. game.dat has them when the official script has been put in
 * (official-script/); without them, and in Japanese, everybody writes the names as they always have.
 */
#ifndef CT_NAMES_H
#define CT_NAMES_H

#include "data/text_tables.h"

typedef enum NameOf { NAME_OF_ITEM, NAME_OF_TECHNIQUE, NAME_OF_ENEMY } NameOf;

bool FullNamesThere(void);
/* Whether the names, and with them the menus' words and numbers, are in narrow letters after the menus' own instead of the
   dialogues' (narrow_letters in data/text_tables.h). The menus and the battle are then laid out for those. */
bool NarrowLettersThere(void);
Bytes FullName(NameOf of, u16 number);           /* without a picture or sign before it, and without its end */
Bytes CartridgeName(NameOf of, u16 number);      /* the same of the name in its row of 11 letters */
unsigned NameDots(Bytes name);                  /* how wide it is */
/* The full name, or the cartridge's where that is wider than `room` dots even with narrower gaps between its words. */
Bytes NameThatFits(NameOf of, u16 number, unsigned room);

/* A name as it is drawn: TEXT_FIRST_ROW of world/text.h is not in it. A gap may lose up to NAME_GAP_LESS dots for the name
   to fit into the room, and in narrow letters, where that is not enough, an apostrophe NAME_APOSTROPHE_LESS. */
enum { NAME_DOTS_MOST = 200, NAME_GAP_LESS = 2, NAME_APOSTROPHE_LESS = 1 };
typedef struct NamePicture { u8 dots[GLYPH_ROWS][NAME_DOTS_MOST]; } NamePicture;
void NamePictureMake(NamePicture *to, Bytes name, unsigned room);
/* Narrow letters from a column on, over what is there. How far it goes with them, up to where the next letter would be. */
unsigned NarrowLettersPut(NamePicture *to, unsigned column, Bytes text);

#endif
