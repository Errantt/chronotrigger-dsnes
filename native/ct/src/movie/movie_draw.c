/*
 * movie_draw.c: the movie in the window, as large as it fits there.
 *
 * The disc's frames are 4:3, with black rows above and below the picture, which is about as wide as 16:9. The black
 * rows are not drawn: a wide window has the picture at its full width.
 *
 * It is painted pictures of few dots, shown at six times their size and more. So what the packing left in a frame is
 * taken out (movie_smooth.c), and it is drawn anew at four times its size (movie_net.c), each while the one before it
 * shows. From there the GPU makes it as large as the window, along its edges, and lays the grain of film over it
 * (shaders/movie.shade, movie_grain.c). On a computer that is too slow for the net, the GPU makes the first step too.
 */
#include "movie/movie.h"
#include "nshvc/nshvc.h"
#include "video/view.h"

enum { TWICE_WIDTH = 2 * MOVIE_WIDTH };  /* up to this the window has neither net nor grain */
/* The net rests when so many more frames were waited for too long than were not. Then it is tried on a frame now and
   then, which is not shown, and is back when so many in a row were quick. Each that is not makes the next rest longer. */
enum { SLOW_MOST = 10, QUICK_ENOUGH = 3, REST_FRAMES = 15, REST_FRAMES_MOST = 240 };
static const double slow_wait_ms = 9.0; /* of the 16 that a picture has */
enum { QUICK_UPDATES = 3 };             /* of the four that a frame has */

/* What shaders/movie.shade is told: how much sharper than it was, how strong the grain is (in parts of white, on the
   average, where it is strongest), how many texels of it a pixel has, and from where in it the two parts of the grain
   are taken. Last how many texels a pixel covers each way: above one it is made from all of them, not along the edges.
   The sizes of the sheet below are in the shader too. */
enum { SHARPER, GRAIN, GRAIN_STEP, GRAIN_PLACES, COVERS = GRAIN_PLACES + 4 };
static const float sharper = 0.8f, grain = 0.0058f;
/* So many texels of the grain lie across the picture, however large it is: it belongs to the film. But they are never
   smaller than a pixel. */
static const float grain_across = 2600.0f;
/* Film has another grain in every picture, and 24 of them a second, whatever is on it. */
enum { FILM_PICTURES = 24, UPDATES_A_SECOND = 60 };
/* The shader reads one image, so that has the picture, and the film's grain below it. */
enum { SHEET_WIDTH = MOVIE_NET_WIDTH, SHEET_HEIGHT = MOVIE_NET_HEIGHT + GRAIN_TILE };

typedef struct Frame {
    u32 number;                         /* 0: none */
    u8 movie;
    bool is_large;                      /* the net has it in work */
    MovieParts parts;
} Frame;

void movie_follow(void)
{
    if (!movie_shows()) {
        movie_sound_off();
        return;
    }
    movie_stream_to(movie_shown.movie, movie_shown.at);
    movie_sound_at(movie_shown.at, movie_shown.faded != 0);
}

/* Unpacks a frame and softens it, and gives it to the net if that is to make it. Without data it stays what it was. */
static bool frame_begin(Frame *frame, u32 number, bool with_net)
{
    static u32 texels[MOVIE_WIDTH * MOVIE_HEIGHT];
    u32 size;
    const u8 *data = movie_stream_frame(number, &size);

    if (data == NULL) {
        return false;
    }
    if (frame->is_large) {
        movie_net_end();                /* it may still have the frame that was here */
    }
#ifdef CT_MOVIE_GPU
    if (with_net && movie_quality() > 0) {
        const MovieParts *parts = movie_window_frame(movie_shown.movie,number);
        if (!parts) return false;
        frame->parts = *parts;
    } else
#endif
    {
        movie_frame_unpack(data, size, texels);
        movie_smooth(texels + PICTURE_TOP * MOVIE_WIDTH, movie_frame_coarse(data, size), &frame->parts);
    }
    if (with_net) {
        movie_net_begin(&frame->parts, movie_shown.movie, number);
    }
    frame->number = number;
    frame->movie = movie_shown.movie;
    frame->is_large = with_net;
    return true;
}

/* Puts the frame into the image of its size. The result is how long that had to wait for the net, in ms. */
static double frame_send(Frame *frame, nshvc_image small, nshvc_image large)
{
    static u32 texels[MOVIE_WIDTH * PICTURE_HEIGHT];
    double before = nshvc_seconds(), waited;
    const u32 *made;

    if (!frame->is_large) {
        movie_join(&frame->parts, texels);
        nshvc_image_write(small, texels);
        return 0.0;
    }
    made = movie_net_end();
    waited = (nshvc_seconds() - before) * 1000.0;
    if (!made) {
        frame->is_large = false;
        movie_join(&frame->parts, texels);
        nshvc_image_write(small, texels);
        return waited;
    }
    nshvc_image_write(large, made);
    return waited;
}

/* Whether this computer has the time for the net, asked for each frame. With one core there is nobody to make a frame
   while the game goes on. */
typedef struct Pace {
    bool rests, is_tried;
    int slow, quick;                    /* frames waited for too long, more than not; trials in a row that were quick */
    int rest, frames_to_trial;
    u32 tried_at;                       /* the movie's update */
} Pace;
static Pace pace = { .rest = REST_FRAMES };

static void pace_waited(double ms)
{
    if (ms > slow_wait_ms) {
        pace.slow++;
    } else if (pace.slow > 0) {
        pace.slow--;
    }
    if (pace.slow >= SLOW_MOST) {
        pace = (Pace){ .rests = true, .rest = pace.rest, .frames_to_trial = pace.rest };
    }
}

/* While the net rests: begins a trial with a new frame, when it is time for one. */
static void pace_try(const Frame *frame)
{
    static MovieParts parts;            /* the frame's own go on to the next while the trial may still be at work */

    if (!pace.is_tried && --pace.frames_to_trial <= 0) {
        movie_net_end();                /* one from long ago */
        parts = frame->parts;
        movie_net_begin(&parts, frame->movie, frame->number);
        pace.is_tried = true;
        pace.tried_at = movie_shown.at;
    }
}

static void pace_judge(void)
{
    if (!pace.is_tried || movie_shown.at - pace.tried_at < QUICK_UPDATES) {
        return;
    }
    pace.is_tried = false;
    if (!movie_net_is_done()) {
        pace.quick = 0;
        pace.rest = 2 * pace.rest < REST_FRAMES_MOST ? 2 * pace.rest : REST_FRAMES_MOST;
        pace.frames_to_trial = pace.rest;
    } else if (++pace.quick == QUICK_ENOUGH) {
        pace = (Pace){ .rest = REST_FRAMES };
    }
}

/* The picture of the frame that is due, as an image, at its own size or as the net has it. Before the first, and where
   the file has none, it is what was there before. */
static nshvc_image image_now(bool with_net, bool *is_large)
{
    static nshvc_image small, large;
    static Frame next;                  /* the one in work */
    static u8 sent_movie;               /* what the image has */
    static u32 sent_number;
    static bool sent_large;
    static int previous = MOVIE_CPU;
    u32 number = movie_frame_due();
    int quality = movie_quality();
    if (previous != quality) {
        movie_net_end();
        next.number = sent_number = 0;
        next.is_large = sent_large = false;
        previous = quality;
    }
    if (quality == MOVIE_CPU) {
        with_net = with_net && nshvc_cores() > 1;
        pace_judge();
    }
    if (small.id == 0) {
        small = nshvc_image_create(MOVIE_WIDTH, PICTURE_HEIGHT, NSHVC_IMAGE_RGBA);
        large = nshvc_image_create(MOVIE_NET_WIDTH, MOVIE_NET_HEIGHT, NSHVC_IMAGE_RGBA);
    }
    movie_stream_to(movie_shown.movie, movie_shown.at);
    if (movie_shown.movie != sent_movie || number < sent_number) {
        static const u32 black[MOVIE_WIDTH * PICTURE_HEIGHT];

        nshvc_image_write(small, black);
        sent_movie = movie_shown.movie;
        sent_number = 0;
        sent_large = false;
    }
    /* One that was turned off while it showed fades out as the disc has it. */
    if ((quality == MOVIE_ORIGINAL || quality == MOVIE_OFF) && number != sent_number) {
        static u32 pixels[MOVIE_WIDTH * MOVIE_HEIGHT];
        u32 size;
        const u8 *data = movie_stream_frame(number, &size);
        if (data) {
            movie_frame_unpack(data, size, pixels);
            nshvc_image_write(small, pixels + PICTURE_TOP * MOVIE_WIDTH);
            sent_number = number;
        }
    } else if (number != sent_number) {
        bool is_ready = next.number == number && next.movie == movie_shown.movie;

        if (is_ready || frame_begin(&next, number, with_net && !pace.rests)) {
            double waited = frame_send(&next, small, large);

            sent_number = number;
            sent_large = next.is_large;
            if (pace.rests && with_net) {
                pace_try(&next);
            } else if (quality == MOVIE_CPU && is_ready && next.is_large) {
                pace_waited(waited);
            }
        }
    }
    if (with_net && !pace.rests && (next.number != number + 1 || next.movie != movie_shown.movie)) {
        frame_begin(&next, number + 1, true);
    }
    *is_large = sent_large;
    return sent_large ? large : small;
}

/* The sheet: the picture at four times its size, made so by the net or else along its edges, and the grain. */
static nshvc_image sheet_of(nshvc_image image, const nshvc_material *along_edges)
{
    static const nshvc_rect picture = { 0.0f, 0.0f, MOVIE_NET_WIDTH, MOVIE_NET_HEIGHT };
    static const nshvc_rect below = { 0.0f, MOVIE_NET_HEIGHT, GRAIN_TILE, SHEET_HEIGHT };
    static nshvc_draw_list list;
    static nshvc_image sheet, film;

    if (list.id == 0) {
        static u32 texels[GRAIN_TILE * GRAIN_TILE];

        list = nshvc_draw_list_create();
        nshvc_draw_samples(list, 1);
        sheet = nshvc_image_create(SHEET_WIDTH, SHEET_HEIGHT, NSHVC_IMAGE_RGBA);
        film = nshvc_image_create(GRAIN_TILE, GRAIN_TILE, NSHVC_IMAGE_RGBA);
        movie_grain(texels);
        nshvc_image_write(film, texels);
    }
    nshvc_draw_list_clear(list, SHEET_WIDTH, SHEET_HEIGHT);
    nshvc_draw_image(list, image, &picture, along_edges);
    nshvc_draw_image(list, film, &below, NULL);
    nshvc_draw_list_to_image(list, sheet);
    return sheet;
}

/* Where the grain is taken from, by chance for each picture of the film. It stands while the movie does. */
static void grain_places(float places[4])
{
    u32 number = movie_shown.at * FILM_PICTURES / UPDATES_A_SECOND;

    for (u32 n = 0; n < 4; n++) {
        u32 v = (number * 4 + n + 1) * 2654435761u;

        v = (v ^ v >> 15) * 2246822519u;
        places[n] = (float)((v ^ v >> 13) >> 8) / 16777216.0f * GRAIN_TILE;
    }
}

/* Without a window the picture has the movie's own size. With CRT output each of its rows has as many whole lines as the
   game's have, and it is as wide as the signal, as the disc's console showed it; nothing is drawn larger then. */
void movie_draw(void)
{
    static nshvc_draw_list list;
    static nshvc_material along_edges, shown;
    nshvc_display window = nshvc_display_info();
    nshvc_screen screen = { .width = MOVIE_WIDTH, .height = PICTURE_HEIGHT };
    s32 width = MOVIE_WIDTH, height = PICTURE_HEIGHT, wide, high;
    nshvc_image image;
    nshvc_rect place;
    bool is_large;

    if (window.width > 0 && window.height > 0) {
        width = window.width;
        height = window.height;
        screen.aspect = NSHVC_ASPECT_FILL;
    }
    wide = width;
    high = width * PICTURE_HEIGHT / MOVIE_WIDTH;
    if (high > height) {
        wide = height * MOVIE_WIDTH / PICTURE_HEIGHT;
        high = height;
    }
    if (view.crt_lines > 0) {
        wide = width;
        high = view.crt_lines * PICTURE_HEIGHT;
    }
    place.x0 = (float)((width - wide) / 2);
    place.y0 = (float)((height - high) / 2);
    place.x1 = place.x0 + (float)wide;
    place.y1 = place.y0 + (float)high;
    if (list.id == 0) {
        list = nshvc_draw_list_create();
        along_edges.shader = nshvc_shader_load("movie");
        shown = along_edges;
        shown.inputs[SHARPER] = sharper;
        shown.inputs[GRAIN] = grain;
    }
    bool larger = view.crt_lines == 0;
    bool enhance = larger && (movie_quality() > 0 || (movie_quality() == MOVIE_CPU && wide > TWICE_WIDTH));
    image = image_now(enhance, &is_large);
    if (enhance && movie_quality() > 0) {
        /* The GPU model already restores detail. Use the picture directly so
           held frames stay identical, without the animated grain pass. */
        shown.inputs[SHARPER] = 0.32f;
        shown.inputs[GRAIN] = 0.0f;
        shown.inputs[COVERS] = (float)(is_large ? MOVIE_NET_WIDTH : MOVIE_WIDTH) / (float)wide;
    } else if (enhance) {
        image = sheet_of(image, is_large ? NULL : &along_edges);
        shown.inputs[COVERS] = 0.0f;
        shown.inputs[GRAIN_STEP] = (float)wide > grain_across ? grain_across / (float)wide : 1.0f;
        grain_places(&shown.inputs[GRAIN_PLACES]);
    }
    nshvc_screen_set(&screen);
    nshvc_draw_list_clear(list, (u32)width, (u32)height);
    bool edges = larger && movie_quality() == MOVIE_CPU && wide > MOVIE_WIDTH;
    nshvc_draw_image(list, image, &place, enhance ? &shown : edges ? &along_edges : NULL);
    nshvc_picture_lists(&list, 1, (u32)movie_shown.faded * 255 / FADE_UPDATES << 24);      /* black over it */
}
