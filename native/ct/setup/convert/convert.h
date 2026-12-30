/* convert.h: the converter, as the setup sees it: the player's cartridges to game.dat.
 *
 * It is native/ct/tools/convert.py in C and gives the same bytes, but for the picture of THE END the DS version's script and its own places, which
 * official-script/tools/patch_script.py and add_extra.py put in there. The same cartridges give the same data on every
 * system. It is not made for two threads at once. */
#ifndef CONVERT_H
#define CONVERT_H

#include <stddef.h>
#include <stdint.h>

#define CONVERT_ROM_BYTES 0x400000

/* `progress`, or NULL: told how much is done, 0 to 1. It returns 0 for the conversion to stop. */
typedef int (*convert_progress)(void *ctx, double fraction);

/* game.dat of the American cartridge, CONVERT_ROM_BYTES without a copier's header, in English only, and with the DS version's
 * script if there are its texts (ds.h; else NULL), and with its own places too if there is `ds_extra` (ds.h; else NULL). The picture of THE END (the_end.h) is the Japanese cartridge's if there is that,
 * else the DS version's (ds_end_picture); with neither the place is black. Nothing else of the Japanese one is asked. free() it. NULL, with the reason in `why`, if it could not be made. It takes
 * CONVERT_STACK of its thread. */
#define CONVERT_STACK (64u << 20)
uint8_t *convert_cartridges(const uint8_t *american, const uint8_t *japanese, const uint8_t *ds, size_t ds_bytes,
                            const uint8_t *ds_picture, const uint8_t *ds_extra, size_t ds_extra_bytes, size_t *bytes,
                            convert_progress progress, void *ctx, char *why, size_t why_bytes);

#endif
