/* convert.h: the converter, as the setup sees it: the player's cartridges to game.dat.
 *
 * It is native/ct/tools/convert.py in C and gives the same bytes. The same cartridges give the same data on every
 * system. It is not made for two threads at once. */
#ifndef CONVERT_H
#define CONVERT_H

#include <stddef.h>
#include <stdint.h>

#define CONVERT_ROM_BYTES 0x400000

/* `progress`, or NULL: told how much is done, 0 to 1. It returns 0 for the conversion to stop. */
typedef int (*convert_progress)(void *ctx, double fraction);

/* game.dat of both cartridges, CONVERT_ROM_BYTES each without a copier's header, and with the DS version's script if there
 * are its texts (ds.h; else NULL): free() it. NULL, with the reason in `why`, if it could not be made. It takes
 * CONVERT_STACK of its thread. */
#define CONVERT_STACK (64u << 20)
uint8_t *convert_cartridges(const uint8_t *american, const uint8_t *japanese, const uint8_t *ds, size_t ds_bytes, size_t *bytes,
                            convert_progress progress, void *ctx, char *why, size_t why_bytes);

#endif
