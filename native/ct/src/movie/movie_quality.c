#include <stdio.h>
#include "movie/movie.h"
#include "nshvc/nshvc.h"

static int quality = MOVIE_CPU;

int movie_quality(void)
{
    return quality;
}

#ifdef CT_MOVIE_GPU
/* Keep this device preference separate from bindings, saves and run-ahead state. */
enum { FIRST = 60, LAST = FIRST + 6 };
/* The file is read to where it knows these frames and the two on either side. */
enum { READ_TO = FIRST + 2 };
static const char preference[] = "cinematic.sav";

static void remember(void)
{
    u8 chosen = (u8)quality;
    nshvc_save_write(preference, &chosen, sizeof chosen);
}

/* Only the two that enlarge have a net. */
static bool take(int choice)
{
    if (!movie_net_select(choice > 0 ? (unsigned)choice : 0)) return false;
    quality = choice;
    return true;
}

/* Warm once, then reserve a quarter of each 15 fps interval for the rest of the game. One frame may take longer: the
   choice is kept, so something else at work in that moment must not decide it. */
static bool fits(int width)
{
    bool missed = false;
    if (!movie_net_select(width)) return false;
    for (u32 n = FIRST; n <= LAST; n++) {
        double start = nshvc_seconds();
        const MovieParts *parts = movie_window_frame(MOVIE_OPENING, n);
        if (!parts) return false;
        movie_net_begin(parts, MOVIE_OPENING, n);
        if (!movie_net_end()) return false;
        double ms = 1000 * (nshvc_seconds() - start);
        fprintf(stderr, "Cinematic %d frame %u: %.2f ms\n", width, n, ms);
        if (n > FIRST && ms > 50) {
            if (missed) return false;
            missed = true;
        }
    }
    return true;
}

void movie_quality_start(void)
{
    u8 saved;
    if (!movie_is_there(MOVIE_OPENING)) return;
    if (nshvc_save_read(preference, &saved, sizeof saved) == sizeof saved &&
        (saved == (u8)MOVIE_OFF || saved == MOVIE_ORIGINAL || saved == MOVIE_MEDIUM || saved == MOVIE_HIGH)) {
        if (!take(saved == (u8)MOVIE_OFF ? MOVIE_OFF : saved)) quality = MOVIE_ORIGINAL;
        return;
    }
    movie_stream_to(MOVIE_OPENING, READ_TO * UPDATES_A_FRAME);
    /* An incomplete sample says nothing about the device. Try again next launch. */
    for (u32 n = FIRST; n <= LAST; n++) {
        u32 size;
        if (!movie_stream_frame(n, &size) || size < 8) {
            movie_stream_close();
            return;
        }
    }
    /* Should the test take the game down with it, the next launch does without. */
    quality = MOVIE_ORIGINAL;
    remember();
    quality = fits(MOVIE_HIGH) ? MOVIE_HIGH : fits(MOVIE_MEDIUM) ? MOVIE_MEDIUM : MOVIE_ORIGINAL;
    if (!quality) movie_net_select(0);
    movie_stream_close();
    remember();
}

/* A net that this device cannot have is passed over, so that the others can still be chosen. */
void movie_quality_cycle(void)
{
    static const s16 choices[] = { MOVIE_OFF, MOVIE_ORIGINAL, MOVIE_MEDIUM, MOVIE_HIGH };
    enum { CHOICES = sizeof choices / sizeof *choices };
    unsigned at = 0;
    while (at < CHOICES - 1 && choices[at] != quality) at++;
    do {
        at = (at + 1) % CHOICES;
    } while (!take(choices[at]));
    remember();
}
#else
void movie_quality_start(void) {}
void movie_quality_cycle(void) {}
#endif
