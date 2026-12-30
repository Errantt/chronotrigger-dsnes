/* own_files.c: the files made of the player's own copies of the game (own_files.h). */
#include "data/own_files.h"

#ifdef CT_SETUP
#include <stdio.h>

#include "files.h"
#include "setup.h"

OwnFile *own_file_open(const char *name)
{
    char path[SU_PATH];

    setup_data_path(name, path, sizeof path);
    return (OwnFile *)su_fopen(path, "rb");
}

size_t own_file_read(OwnFile *file, void *to, size_t bytes)
{
    return fread(to, 1, bytes, (FILE *)file);
}

void own_file_close(OwnFile *file)
{
    fclose((FILE *)file);
}

bool own_files_can_be_added(void)
{
    return !setup_has(SETUP_DISC);
}

bool own_files_ask(void)
{
    return setup_want_files();
}
#else
#include <stdlib.h>

#include "nshvc/nshvc.h"

struct OwnFile { nshvc_asset asset; };

OwnFile *own_file_open(const char *name)
{
    nshvc_asset asset = nshvc_asset_open(name);
    OwnFile *file = asset.id != 0 ? malloc(sizeof *file) : NULL;

    if (file != NULL) {
        file->asset = asset;
    } else if (asset.id != 0) {
        nshvc_asset_close(asset);
    }
    return file;
}

size_t own_file_read(OwnFile *file, void *to, size_t bytes)
{
    return nshvc_asset_read(file->asset, to, (u32)bytes);
}

void own_file_close(OwnFile *file)
{
    nshvc_asset_close(file->asset);
    free(file);
}

bool own_files_can_be_added(void)
{
    return false;
}

bool own_files_ask(void)
{
    return false;
}
#endif
