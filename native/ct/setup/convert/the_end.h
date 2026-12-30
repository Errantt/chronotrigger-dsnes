/* the_end.h: the picture of Crono and Marle by night over the words "THE END" (the_end.c). */
#ifndef CONVERT_THE_END_H
#define CONVERT_THE_END_H

#include "base.h"

/* What the picture's place is made of. The American cartridge has all of it still but the three sheets of dots, though nothing
 * there leads to it. */
enum { THE_END_LAYOUT = 0x1E, THE_END_SET = 0x36, THE_END_COLOURS = 0x58, THE_END_SHEETS = 3 };

typedef struct EndPicture {
    Bytes sheets[THE_END_SHEETS];               /* a byte for each dot */
    Bytes cells, colours;                       /* of its map tiles and its palettes, as in the pack; none: the American cartridge's */
} EndPicture;

EndPicture the_end_of_ds(const u8 *ds);         /* the DS version's (ds_end_picture) */
EndPicture the_end_of_japanese(const Rom *rom);
void the_end_put(Pack *pack, EndPicture *picture);      /* into its place, in the middle, and with the map tiles that needs */
void the_end_script(int number, Bytes *block);  /* the two scripts that have to do with it changed, others as they are */

#endif
