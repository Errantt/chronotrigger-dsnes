/* restored.h: the restored script's sections of game.dat (restored.c). */
#ifndef CONVERT_RESTORED_H
#define CONVERT_RESTORED_H

#include "base.h"

/* The sections that stand for English ones of the same name, of the American cartridge's sections and the DS version's
 * texts (ds.h). */
void restored_build(const Pack *english, const u8 *ds, size_t ds_bytes, Pack *out);

/* What they are made by: tools/convert/restored/recipe.py writes it when a release is built. */
extern const u8 restored_recipe[];
extern const size_t restored_recipe_bytes;

/* The game.dat with the DS version's script: of the one without it, the American cartridge's sections and the DS version's
 * texts. official-script/tools/setup_recipe.py writes what it is made by. */
Bytes official_build(const u8 *plain, size_t plain_bytes, const Pack *english, const u8 *ds, size_t ds_bytes);
extern const u8 official_recipe[];
extern const size_t official_recipe_bytes;

#endif
