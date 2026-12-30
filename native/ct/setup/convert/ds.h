/* ds.h: what is taken from the DS version, from the player's own cartridge: the texts (ds.py), which are the files of its
 * folder msg/big, one picture, and what its own places are made of. */
#ifndef CONVERT_DS_H
#define CONVERT_DS_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define DS_ROM_BYTES 134217728

/* Those files as one: how many as a word, for each its name (DS_NAME_BYTES), where it begins and how long it is, then the
 * files. That is all the restored script needs of the cartridge, and what the setup keeps of it: free() it. NULL: `rom` is
 * no such cartridge, or cannot be read. */
enum { DS_NAME_BYTES = 24, DS_ENTRY_BYTES = DS_NAME_BYTES + 8 };
uint8_t *ds_texts(FILE *rom, size_t *bytes);

/* The picture of THE END as the DS version has it (the_end.c), DS_PICTURE_BYTES: three sheets of 128 tiles, two dots in a byte;
 * its map tiles, three bytes for each cell; and eight palettes of 16 colours. free() it. NULL: `rom` has none. */
enum { DS_SHEET_BYTES = 0x1000, DS_CELLS_BYTES = 0x1800, DS_COLOURS_BYTES = 0x100,
       DS_PICTURE_BYTES = 3 * DS_SHEET_BYTES + DS_CELLS_BYTES + DS_COLOURS_BYTES };
uint8_t *ds_end_picture(FILE *rom);

/* Parts of its files, one behind the other: for the places, enemies and things that only the DS version has. Which ones the recipe
 * says (restored.h; it is in the same file). A part is `bytes` long from `from` on, of a file by its number, as it is or unpacked, or of the
 * program's tables: those of an overlay by its number, or of what is always there. DS_DOTS: a picture, two dots in a byte. */
enum { DS_FILE, DS_UNPACKED, DS_DOTS, DS_OVERLAY, DS_PROGRAM };
typedef struct DsPart { uint8_t kind; uint16_t number; uint32_t from, bytes; } DsPart;
extern const DsPart ds_extra_parts[];
extern const size_t ds_extra_count;
uint8_t *ds_extra(FILE *rom, const DsPart *parts, size_t count, size_t *bytes);         /* free() it. NULL: they are not there */

/* The game's code in a cartridge's head ("YQUE"): 0 if it cannot be read. */
int ds_game(FILE *rom, char code[5]);

#endif
