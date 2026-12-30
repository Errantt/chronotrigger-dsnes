/* own_files.h: the files made of the player's own copies of the game: game.dat, and the movies where there are any. A build
 * with the data in its package has them there; a release has them in the folder that its setup makes (setup/setup.h). */
#ifndef CT_OWN_FILES_H
#define CT_OWN_FILES_H

#include "system/types.h"

typedef struct OwnFile OwnFile;

OwnFile *own_file_open(const char *name);       /* NULL: it is not there */
size_t own_file_read(OwnFile *file, void *to, size_t bytes);    /* onwards only; fewer at the end */
void own_file_close(OwnFile *file);

/* Whether the player can add files that this game has not been given: the disc with the movies. Then it is asked for at the next start; false if that cannot be noted. */
bool own_files_can_be_added(void);
bool own_files_ask(void);

#endif
