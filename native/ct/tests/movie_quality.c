/* Link with movie_quality.c and -DCT_MOVIE_GPU. Simulate slow and missing devices without a GPU. */
#include <assert.h>
#include "movie/movie.h"
#include "nshvc/nshvc.h"

static int saved = -1, selected, limit, frames, hiccup, saved_in_test;
static bool available = true, present = true;
static double now;

int nshvc_save_read(const char *name, void *data, u32 size)
{
    if (saved < 0) return -1;
    *(u8 *)data = saved;
    return 1;
}

int nshvc_save_write(const char *name, const void *data, u32 size)
{
    saved = *(const u8 *)data;
    return 1;
}

bool movie_is_there(Movie movie) { return present; }
void movie_stream_to(Movie movie, u32 at) {}
void movie_stream_close(void) {}
const u8 *movie_stream_frame(u32 n, u32 *size)
{
    static u8 sample[8];
    *size = sizeof sample;
    return sample;
}
const MovieParts *movie_window_frame(Movie movie, u32 n)
{
    static MovieParts parts;
    return &parts;
}
double nshvc_seconds(void) { return now; }

bool movie_net_select(unsigned width)
{
    selected = width;
    return !width || available;
}
void movie_net_begin(const MovieParts *parts, Movie movie, u32 n)
{
    frames++;
    saved_in_test = saved;
    now += n == 60 || (int)n == hiccup || (n >= 65 && selected > limit) ? 0.060 : 0.020;
}
const u32 *movie_net_end(void)
{
    static u32 pixel;
    return &pixel;
}

int main(void)
{
    present = false;
    movie_quality_start();
    assert(saved == -1 && movie_quality() == MOVIE_CPU);
    present = true;
    int tiers[] = { MOVIE_HIGH, MOVIE_MEDIUM, MOVIE_ORIGINAL };
    for (unsigned i = 0; i < 3; i++) {
        saved = -1;
        limit = tiers[i];
        movie_quality_start();
        assert(movie_quality() == limit && saved == limit && selected == limit);
        /* A launch that the test ended is not tested again. */
        assert(saved_in_test == MOVIE_ORIGINAL);
    }
    /* One slow frame does not cost a tier. */
    saved = -1;
    limit = MOVIE_HIGH;
    hiccup = 62;
    movie_quality_start();
    assert(movie_quality() == MOVIE_HIGH);
    hiccup = 0;
    saved = MOVIE_ORIGINAL;
    frames = 0;
    limit = MOVIE_HIGH;
    movie_quality_start();
    assert(!frames && movie_quality() == MOVIE_ORIGINAL);
    movie_quality_cycle();
    assert(saved == MOVIE_MEDIUM);
    movie_quality_cycle();
    assert(saved == MOVIE_HIGH);
    available = false;
    movie_quality_start();
    assert(movie_quality() == MOVIE_ORIGINAL && saved == MOVIE_HIGH);
    available = true;
    movie_quality_start();
    assert(!frames && movie_quality() == MOVIE_HIGH);
    /* Off comes after High, needs no net, and is still there at the next launch. */
    movie_quality_cycle();
    assert(movie_quality() == MOVIE_OFF && saved == (u8)MOVIE_OFF && !selected);
    frames = 0;
    movie_quality_start();
    assert(!frames && movie_quality() == MOVIE_OFF);
    movie_quality_cycle();
    assert(movie_quality() == MOVIE_ORIGINAL && saved == MOVIE_ORIGINAL);
    /* Without a net there are still the two that need none. */
    available = false;
    movie_quality_cycle();
    assert(movie_quality() == MOVIE_OFF && !selected);
    movie_quality_cycle();
    assert(movie_quality() == MOVIE_ORIGINAL);
}
