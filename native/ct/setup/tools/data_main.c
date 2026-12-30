/* data_main.c: the setup's converter by itself, for making and checking a release (release/data.sh):
 *
 *   data US-ROM JAPANESE-ROM|- DS-ROM|- OUT.DAT [plain|script]
 *
 * It writes game.dat and prints its MD5, and of a DS-ROM's texts, picture and other parts the MD5s as well. The Japanese ROM is for the data of
 * who set up a version that asked for it. plain: with the picture, but not the script; script: with
 * both, but without the DS version's own places.
 *
 * It is no part of the game. */
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "../convert/convert.h"
#include "../convert/ds.h"
#include "../files.h"

typedef struct Work { uint8_t *us, *jp, *ds, *picture, *extra, *out; size_t ds_bytes, extra_bytes, bytes; char why[512]; } Work;

static void *work(void *p)
{
    Work *w = p;
    w->out = convert_cartridges(w->us, w->jp, w->ds, w->ds_bytes, w->picture, w->extra, w->extra_bytes,
                                &w->bytes, NULL, NULL, w->why, sizeof w->why);
    return NULL;
}

int main(int argc, char **argv)
{
    Work w = { 0 };
    pthread_attr_t room;
    pthread_t thread;
    size_t n = 0;
    char hex[33];
    int plain = argc == 6 && !strcmp(argv[5], "plain"), script = argc == 6 && !strcmp(argv[5], "script");

    if (argc != 5 && !plain && !script) {
        fprintf(stderr, "usage: data US-ROM JAPANESE-ROM|- DS-ROM|- OUT.DAT [plain|script]\n");
        return 2;
    }
    w.us = su_read_file(argv[1], &n);
    if (w.us && n == CONVERT_ROM_BYTES && strcmp(argv[2], "-")) {
        n = 0;
        w.jp = su_read_file(argv[2], &n);
    }
    if (!w.us || n != CONVERT_ROM_BYTES) {
        fprintf(stderr, "data: these are not the ROMs\n");
        return 1;
    }
    if (strcmp(argv[3], "-")) {
        FILE *f = su_fopen(argv[3], "rb");
        if (!f || !(w.ds = ds_texts(f, &w.ds_bytes)) || !(w.picture = ds_end_picture(f))) {
            fprintf(stderr, "data: no texts or no picture in %s\n", argv[3]);
            return 1;
        }
        if (!plain && !script && !(w.extra = ds_extra(f, ds_extra_parts, ds_extra_count, &w.extra_bytes))) {
            fprintf(stderr, "data: the parts for the places are not in %s\n", argv[3]);
            return 1;
        }
        fclose(f);
    }
    if (plain) {
        free(w.ds);
        w.ds = NULL;
    }
    pthread_attr_init(&room);
    pthread_attr_setstacksize(&room, CONVERT_STACK);
    if (pthread_create(&thread, &room, work, &w) || pthread_join(thread, NULL) || !w.out) {
        fprintf(stderr, "data: %s\n", w.why);
        return 1;
    }
    if (!su_write_file(argv[4], w.out, w.bytes)) {
        fprintf(stderr, "data: %s cannot be written\n", argv[4]);
        return 1;
    }
    su_md5_of(w.out, w.bytes, hex);
    printf("%s %lu\n", hex, (unsigned long)w.bytes);
    if (w.ds) {
        su_md5_of(w.ds, w.ds_bytes, hex);
        printf("%s %lu\n", hex, (unsigned long)w.ds_bytes);
        su_md5_of(w.picture, DS_PICTURE_BYTES, hex);
        printf("%s %d\n", hex, DS_PICTURE_BYTES);
        if (w.extra) {
            su_md5_of(w.extra, w.extra_bytes, hex);
            printf("%s %lu\n", hex, (unsigned long)w.extra_bytes);
        }
    }
    return 0;
}
