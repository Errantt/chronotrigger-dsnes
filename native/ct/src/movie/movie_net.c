/*
 * movie_net.c: a frame drawn anew at four times its size, by a small net that has learnt these movies.
 *
 * It has seven layers. In each, every number of every dot is a sum over the numbers that the dot and its eight
 * neighbours had in the layer before, each times a weight. Four go in for a dot: its brightness as it was unpacked,
 * the same without the packing's traces, and its colour. Sixteen a dot go from layer to layer, of which those below
 * nothing become nothing; at the end the first layer's are added. The last layer makes 24 of them: the brightness of
 * the sixteen dots that take the place of one, and how the colour, which is there for two by two of those, differs from
 * the picture's evenly enlarged.
 *
 * The weights are in several tables, each for the scenes it draws best (movie_net_weights.h). All were taught from the
 * same first one, so where one scene turns into another the table can turn into the next one's too.
 *
 * The wide nets run on the GPU, with the same layers and output. More goes in: see below.
 * The small net uses plain sums, so it runs on any processor and is the same everywhere. It is a lot of them, 900 million a frame.
 * So a frame is made while the one before it shows, by the engine's other threads: the picture is cut into bands, a
 * job each, which know as many rows beyond their own as a dot can depend on.
 */
#include <stdatomic.h>
#include <string.h>

#include "movie/movie.h"
#include "movie/movie_gpu.h"
#include "movie/movie_net_weights.h"
#include "nshvc/nshvc.h"

enum { ADDING_LAYER = 5, LAST_LAYER = 6, FIRST_INPUTS = 4, NUMBERS = 16, LAST_NUMBERS = 24, LANES = 4 };
enum { DOTS_AT_ONCE = 4, LAST_DOTS_AT_ONCE = 2 };
enum { BANDS = 2, BAND = PICTURE_HEIGHT / BANDS, BEYOND = 8 };
/* Round what a band works on lies one dot of nothing, so that every dot has eight neighbours. */
enum { LINE = MOVIE_WIDTH + 2, LINES = BAND + 2 * BEYOND + 2 };
enum { TURNING = 10 };                  /* frames that a table takes to turn into the next */

typedef float Four __attribute__((vector_size(16), aligned(4), may_alias));     /* four numbers worked on together */

typedef struct Band {
    float in[LINES * LINE * FIRST_INPUTS];
    float first[LINES * LINE * NUMBERS], even[LINES * LINE * NUMBERS], odd[LINES * LINE * NUMBERS];
    float made[BAND + 2 * BEYOND][MOVIE_WIDTH * LAST_NUMBERS];
    const float *numbers;               /* those, or a wide net's: LAST_NUMBERS a dot, from the band's first row on */
    float red[2 * (BAND + 2 * BEYOND)][2 * MOVIE_WIDTH], blue[2 * (BAND + 2 * BEYOND)][2 * MOVIE_WIDTH];
} Band;

static const MovieParts *source;
#ifdef CT_MOVIE_GPU
static void *graph;
static const MovieDot *middle_dots;                    /* the wide nets' own numbers of the frame */
/* What was drawn last, as the net made it: its brightness, and its colour at half the size, blue and red. */
static float drawn_bright[MOVIE_NET_HEIGHT][MOVIE_NET_WIDTH];
static float drawn_colour[MOVIE_NET_HEIGHT / 2][MOVIE_NET_WIDTH / 2][2];
static float drawn_frames[MOVIE_NET_HEIGHT / 2][MOVIE_NET_WIDTH / 2];  /* how many frames it stands for, at that size */
/* What a wide net made of a frame: its numbers, how much of the picture drawn last stays in each quarter of a dot, and
   the colour of that picture there. */
static float settled[PICTURE_HEIGHT * MOVIE_WIDTH][LAST_NUMBERS], stays[PICTURE_HEIGHT * MOVIE_WIDTH][4];
static float last_colour[PICTURE_HEIGHT * MOVIE_WIDTH][8];
/* The frame's own colour, blue and red, each row with one more at each end. */
static float own_colour[2][PICTURE_HEIGHT][MOVIE_WIDTH + 2];
#endif
static float weights[NET_WEIGHTS], added[NET_SUMS];    /* the frame's table */
static u32 texels[MOVIE_NET_HEIGHT * MOVIE_NET_WIDTH];
static nshvc_job_group in_work;
static atomic_uint bands_left;          /* of the picture in work */

static void wait_for_work(void)
{
    nshvc_jobs_wait(in_work);
    in_work.id = 0;
}

/* A row of a layer. `from` and `to` are its first dot in the layer before and in this one, `inputs` how many numbers a
   dot has there, and `fours` how many times four it gets. `dots` are made together. */
static inline __attribute__((always_inline)) void sum_row(const float *from, unsigned inputs, const float *weight_of,
                                                          const float *add, float *to, unsigned fours, unsigned dots)
{
    for (unsigned x = 0; x < MOVIE_WIDTH; x += dots) {
        const float *weight = weight_of;
        Four sums[DOTS_AT_ONCE][LAST_NUMBERS / LANES];

        for (unsigned dot = 0; dot < dots; dot++) {
            for (unsigned n = 0; n < fours; n++) {
                sums[dot][n] = *(const Four *)(add + n * LANES);
            }
        }
        for (int near = 0; near < 9; near++) {
            const float *input = from + ((near / 3 - 1) * LINE + (int)x + near % 3 - 1) * (int)inputs;

            for (unsigned i = 0; i < inputs; i++, weight += fours * LANES) {
                for (unsigned dot = 0; dot < dots; dot++) {
                    for (unsigned n = 0; n < fours; n++) {
                        sums[dot][n] += *(const Four *)(weight + n * LANES) * input[dot * inputs + i];
                    }
                }
            }
        }
        for (unsigned dot = 0; dot < dots; dot++) {
            memcpy(to + (x + dot) * fours * LANES, sums[dot], fours * sizeof(Four));
        }
    }
}

static void first_row(const float *from, float *to)
{
    sum_row(from, FIRST_INPUTS, weights, added, to, NUMBERS / LANES, DOTS_AT_ONCE);
}

static void inner_row(const float *from, unsigned layer, float *to)
{
    enum { BEFORE = 9 * FIRST_INPUTS * NUMBERS, EACH = 9 * NUMBERS * NUMBERS };

    sum_row(from, NUMBERS, weights + BEFORE + (layer - 1) * EACH, added + layer * NUMBERS, to, NUMBERS / LANES,
            DOTS_AT_ONCE);
}

static void last_row(const float *from, float *to)
{
    sum_row(from, NUMBERS, weights + NET_WEIGHTS - 9 * NUMBERS * LAST_NUMBERS, added + LAST_LAYER * NUMBERS, to,
            LAST_NUMBERS / LANES, LAST_DOTS_AT_ONCE);
}

static float *dots_of(float *layer, unsigned row, unsigned numbers)
{
    return layer + ((row + 1) * LINE + 1) * numbers;
}

/* The picture's rows from `top` on as the first layer has them, each number a part of white. */
static void put_in(const MovieParts *parts, float *input, unsigned stride, unsigned top, unsigned rows)
{
    for (unsigned row = 0; row < rows; row++) {
        float red[MOVIE_WIDTH], blue[MOVIE_WIDTH], *in = input + row * stride * FIRST_INPUTS;
        unsigned first, second;
        float part = movie_between(top + row, 2, COLOUR_HEIGHT, &first, &second);

        movie_enlarge_row(parts->red[first], parts->red[second], part, COLOUR_WIDTH, 2, red);
        movie_enlarge_row(parts->blue[first], parts->blue[second], part, COLOUR_WIDTH, 2, blue);
        for (unsigned x = 0; x < MOVIE_WIDTH; x++) {
            in[x * FIRST_INPUTS] = parts->rough[top + row][x] / 255.0f;
            in[x * FIRST_INPUTS + 1] = parts->bright[top + row][x] / 255.0f;
            in[x * FIRST_INPUTS + 2] = blue[x] / 255.0f;
            in[x * FIRST_INPUTS + 3] = red[x] / 255.0f;
        }
    }
}

/* All seven layers. The row below the last is nothing, whatever a band with more rows left there. */
static void run_layers(Band *band, unsigned rows)
{
    float *layers[] = { band->first, band->even, band->odd };

    for (unsigned n = 0; n < 3; n++) {
        memset(layers[n] + (rows + 1) * LINE * NUMBERS, 0, LINE * NUMBERS * sizeof(float));
    }
    for (unsigned row = 0; row < rows; row++) {
        first_row(dots_of(band->in, row, FIRST_INPUTS), dots_of(band->first, row, NUMBERS));
    }
    for (unsigned layer = 1; layer < LAST_LAYER; layer++) {
        float *from = layer == 1 ? band->first : layer % 2 == 0 ? band->odd : band->even;
        float *into = layer % 2 == 0 ? band->even : band->odd;

        for (unsigned row = 0; row < rows; row++) {
            const float *first = dots_of(band->first, row, NUMBERS);
            float *to = dots_of(into, row, NUMBERS);

            inner_row(dots_of(from, row, NUMBERS), layer, to);
            for (unsigned n = 0; n < MOVIE_WIDTH * NUMBERS; n++) {
                to[n] = layer == ADDING_LAYER ? to[n] + first[n] : to[n] > 0.0f ? to[n] : 0.0f;
            }
        }
    }
    for (unsigned row = 0; row < rows; row++) {
        last_row(dots_of(band->odd, row, NUMBERS), band->made[row]);
    }
}

#ifdef CT_MOVIE_GPU
/* A row of the colour at twice the picture's size, from that of the wide nets' dots: they learnt to add to this one. */
static void enlarge_dots(unsigned row, unsigned part_of_dot, float *to)
{
    float rows[2][MOVIE_WIDTH];
    unsigned at[2];
    float part = movie_between(row, 2, PICTURE_HEIGHT, &at[0], &at[1]);

    for (unsigned n = 0; n < 2; n++) {
        const float *own = own_colour[part_of_dot - 2][at[n]] + 1;

        for (unsigned x = 0; x < MOVIE_WIDTH; x++) {
            rows[n][x] = 255.0f * own[x];
        }
    }
    movie_enlarge_row(rows[0], rows[1], part, MOVIE_WIDTH, 2, to);
}
#endif

#ifdef CT_MOVIE_GPU
/* A row of what a wide net has of the colour, added to the evenly enlarged one, and as much as stays there of the picture
   drawn last. Two dots at once. */
static void settle_colour(const float *made, const float (*stay)[4], const float (*last)[8], unsigned lower, float *blues,
                          float *reds)
{
    for (unsigned x = 0; x < MOVIE_WIDTH; x += 2, blues += LANES, reds += LANES, made += 2 * LAST_NUMBERS) {
        Four one = *(const Four *)made, two = *(const Four *)(made + LAST_NUMBERS);
        Four was_one = *(const Four *)(last[x] + 4 * lower), was_two = *(const Four *)(last[x + 1] + 4 * lower);
        Four stays_one = *(const Four *)stay[x], stays_two = *(const Four *)stay[x + 1], part, blue = *(Four *)blues, red = *(Four *)reds;

        part = lower ? __builtin_shufflevector(stays_one, stays_two, 2, 3, 6, 7)
                     : __builtin_shufflevector(stays_one, stays_two, 0, 1, 4, 5);
        blue += 255.0f * __builtin_shufflevector(one, two, 0, 2, 4, 6);
        red += 255.0f * __builtin_shufflevector(one, two, 1, 3, 5, 7);
        blue += part * (255.0f * __builtin_shufflevector(was_one, was_two, 0, 2, 4, 6) - blue);
        red += part * (255.0f * __builtin_shufflevector(was_one, was_two, 1, 3, 5, 7) - red);
        *(Four *)blues = blue;
        *(Four *)reds = red;
    }
}
#endif

/* The colour at twice the picture's size: evenly enlarged, and what the net has of it. Its rows are the band's. */
static void make_colour(Band *band, unsigned top, unsigned rows)
{
    for (unsigned row = 0; row < 2 * rows; row++) {
        const float *made = band->numbers + row / 2 * MOVIE_WIDTH * LAST_NUMBERS + NET_TIMES * NET_TIMES + row % 2 * 4;
        unsigned first, second;
        float part = movie_between(2 * top + row, NET_TIMES, COLOUR_HEIGHT, &first, &second);

#ifdef CT_MOVIE_GPU
        if (graph != NULL) {
            enlarge_dots(2 * top + row, 2, band->blue[row]);
            enlarge_dots(2 * top + row, 3, band->red[row]);
            settle_colour(made, &stays[(top + row / 2) * MOVIE_WIDTH], &last_colour[(top + row / 2) * MOVIE_WIDTH], row % 2,
                          band->blue[row], band->red[row]);
            continue;
        } else
#endif
        {
            movie_enlarge_row(source->red[first], source->red[second], part, COLOUR_WIDTH, NET_TIMES, band->red[row]);
            movie_enlarge_row(source->blue[first], source->blue[second], part, COLOUR_WIDTH, NET_TIMES, band->blue[row]);
        }
        for (unsigned x = 0; x < MOVIE_WIDTH; x++) {
            for (unsigned half = 0; half < 2; half++) {
                band->blue[row][2 * x + half] += 255.0f * made[x * LAST_NUMBERS + 2 * half];
                band->red[row][2 * x + half] += 255.0f * made[x * LAST_NUMBERS + 2 * half + 1];
            }
        }
    }
}

/* A row of the large picture. `top` is the picture's row that is the band's first. */
static void make_row(const Band *band, unsigned top, unsigned row)
{
    float bright[MOVIE_NET_WIDTH], red[MOVIE_NET_WIDTH], blue[MOVIE_NET_WIDTH];
    const float *made = band->numbers + (row / NET_TIMES - top) * MOVIE_WIDTH * LAST_NUMBERS + row % NET_TIMES * NET_TIMES;
    unsigned first, second;
    float part = movie_between(row, 2, MOVIE_NET_HEIGHT / 2, &first, &second);

    for (unsigned x = 0; x < MOVIE_WIDTH; x++) {
        *(Four *)(bright + x * NET_TIMES) = 255.0f * *(const Four *)(made + x * LAST_NUMBERS);
    }
#ifdef CT_MOVIE_GPU
    if (graph != NULL) {
        for (unsigned x = 0; x < MOVIE_NET_WIDTH; x++) {
            drawn_bright[row][x] = bright[x] / 255.0f;
        }
        if (row % 2 == 0) {
            for (unsigned x = 0; x < MOVIE_NET_WIDTH / 2; x++) {
                drawn_colour[row / 2][x][0] = band->blue[row / 2 - 2 * top][x] / 255.0f;
                drawn_colour[row / 2][x][1] = band->red[row / 2 - 2 * top][x] / 255.0f;
            }
        }
    }
#endif
    first -= 2 * top;
    second -= 2 * top;
    movie_enlarge_row(band->red[first], band->red[second], part, MOVIE_NET_WIDTH / 2, 2, red);
    movie_enlarge_row(band->blue[first], band->blue[second], part, MOVIE_NET_WIDTH / 2, 2, blue);
    movie_join_row(bright, red, blue, MOVIE_NET_WIDTH, texels + row * MOVIE_NET_WIDTH);
}

static void make_band(void *context, u32 number)
{
    static Band bands[BANDS];
    unsigned from = number * BAND, top = number == 0 ? 0 : from - BEYOND;
    unsigned rows = (number + 1 == BANDS ? PICTURE_HEIGHT : from + BAND + BEYOND) - top;

    Band *band = &bands[number];
    if (context) {
        band->numbers = (const float *)context + top * MOVIE_WIDTH * LAST_NUMBERS;
    } else {
        put_in(source, dots_of(band->in, 0, FIRST_INPUTS), LINE, top, rows);
        memset(band->in + (rows + 1) * LINE * FIRST_INPUTS, 0, LINE * FIRST_INPUTS * sizeof(float));
        run_layers(band, rows);
        band->numbers = band->made[0];
    }
    make_colour(&bands[number], top, rows);
    for (unsigned row = NET_TIMES * from; row < NET_TIMES * (from + BAND); row++) {
        make_row(&bands[number], top, row);
    }
    atomic_fetch_sub(&bands_left, 1);
}

/* Adds of a table that part. */
static void mix_table(unsigned table, float part)
{
    const s16 *weight = net_weights[table];
    float *to = weights;

    for (unsigned layer = 0; layer < NET_LAYERS; layer++) {
        const float *step = net_steps[table] + layer * NUMBERS;
        unsigned inputs = layer == 0 ? FIRST_INPUTS : NUMBERS, numbers = layer == LAST_LAYER ? LAST_NUMBERS : NUMBERS;

        for (unsigned n = 0; n < 9 * inputs; n++) {
            for (unsigned number = 0; number < numbers; number++) {
                *to++ += part * step[number] * (float)*weight++;
            }
        }
    }
    for (unsigned n = 0; n < NET_SUMS; n++) {
        added[n] += part * net_added[table][n];
    }
}

/* The table of the frame's scene. Where the next scene does not begin with a cut, the two are mixed round there. */
static void choose_table(Movie movie, u32 number)
{
    enum { SCENES = sizeof net_scenes / sizeof net_scenes[0] };
    unsigned now = 0;
    float part = 1.0f;

    while (now + 1 < SCENES && (net_scenes[now + 1].movie < movie
                                || (net_scenes[now + 1].movie == movie && net_scenes[now + 1].from <= number))) {
        now++;
    }
    memset(weights, 0, sizeof weights);
    memset(added, 0, sizeof added);
    if (now + 1 < SCENES && net_scenes[now + 1].movie == movie && net_scenes[now + 1].turns
            && net_scenes[now + 1].from - number <= TURNING / 2) {
        part = 0.5f + (float)(net_scenes[now + 1].from - number) / (float)TURNING;
        mix_table(net_scenes[now + 1].table, 1.0f - part);
    } else if (net_scenes[now].turns && number - net_scenes[now].from < TURNING / 2) {
        part = 0.5f + (float)(number - net_scenes[now].from) / (float)TURNING;
        mix_table(net_scenes[now - 1].table, 1.0f - part);
    }
    mix_table(net_scenes[now].table, part);
}

#ifdef CT_MOVIE_GPU
/*
 * The wide nets see more than a frame. Beside its own numbers a dot gets those of the two frames before and the two
 * after, each laid over this one along its motion (movie_motion.c), and the picture that was drawn last, laid over it in
 * the same way: sixteen of brightness and four times two of colour. So what the packing did to one frame alone is
 * outvoted, and an outline is drawn where it was drawn before.
 *
 * With the picture drawn last goes, for each quarter of a dot, how many frames it stands for. What is shown is the mean
 * of it and what the net draws, each for as many frames as it stands for, where the frames are so alike that it still
 * holds (likeness). So a drawing that stands becomes the mean of all its frames, and one that changes begins anew at
 * once. The nets were taught with this. Where neighbouring cells moved differently the picture drawn last is torn: the
 * net still sees it, but it stands for nothing, because its steps would show along every outline there.
 */
enum { AROUND = 2, WINDOW = 2 * AROUND + 1, NEIGHBOURS = 2 * AROUND, CELLS = MOVIE_WIDTH / MOVIE_CELL
       * ((PICTURE_HEIGHT + MOVIE_CELL - 1) / MOVIE_CELL) };
enum { FRAMES_IN = WINDOW * MOVIE_DOT_PARTS, WIDE_INPUTS = FRAMES_IN + LAST_NUMBERS + 4 };
_Static_assert((int)NEIGHBOURS == (int)MOVIE_DESKS && (int)WIDE_INPUTS == (int)MOVIE_GPU_INPUTS
               && (int)LAST_NUMBERS == (int)MOVIE_GPU_OUTPUTS, "a desk for each neighbour, and the nets' numbers");
enum { MOST_FRAMES = 16 };              /* that the picture drawn last can stand for; tools/movies/net.py has it too */
/* The neighbours in the order the nets were taught; the first is the frame that was drawn last. */
static const int neighbours[NEIGHBOURS] = { -1, 1, -2, 2 };

/* One more is kept than are looked at: the one that is needed next is unpacked while this one is made. */
enum { SEEN = WINDOW + 1 };
typedef struct Seen { Movie movie; u32 number; MovieParts parts; MovieDot dots[PICTURE_HEIGHT * MOVIE_WIDTH]; } Seen;
static Seen seen[SEEN];
static const Seen *around[NEIGHBOURS], *middle;
static MovieWay ways[CELLS];                            /* to the frame before */
static float *input;
static atomic_uint neighbours_left;
static u32 packed[MOVIE_WIDTH * MOVIE_HEIGHT / 4], packed_size;      /* that one's data; the stream goes on meanwhile */
static bool failed, goes_on;
static Movie drawn_movie;
static u32 drawn_number;

static void unpack(Seen *frame, const void *data, u32 size)
{
    static u32 pixels[MOVIE_WIDTH * MOVIE_HEIGHT];

    movie_frame_unpack(data, size, pixels);
    movie_smooth(pixels + PICTURE_TOP * MOVIE_WIDTH, movie_frame_coarse(data, size), &frame->parts);
    put_in(&frame->parts, frame->dots[0].part, MOVIE_WIDTH, 0, PICTURE_HEIGHT);
}

static Seen *seen_frame(Movie movie, u32 number)
{
    Seen *frame = &seen[number % SEEN];
    const u8 *data;
    u32 size;

    if (frame->movie == movie && frame->number == number) {
        return frame;
    }
    data = movie_stream_frame(number, &size);
    if (data == NULL || size < 8) {
        return NULL;
    }
    wait_for_work();                    /* it may be the one that is unpacked there, or have the place of one it looks at */
    if (frame->movie == movie && frame->number == number) {
        return frame;
    }
    unpack(frame, data, size);
    frame->movie = movie;
    frame->number = number;
    return frame;
}

/* Only the game's thread reads the stream. The frames are the workers' until movie_net_end. A movie that goes on
   needs one new frame a time, and has it from the job that makes the frame before (look_ahead). */
const MovieParts *movie_window_frame(Movie movie, u32 number)
{
    const Seen *frame = seen_frame(movie, number);

    return frame == NULL ? NULL : &frame->parts;
}

static bool look_around(Movie movie, u32 number)
{
    middle = seen_frame(movie, number);
    if (middle == NULL) {
        return false;
    }
    middle_dots = middle->dots;
    for (unsigned n = 0; n < NEIGHBOURS; n++) {
        s32 there = (s32)number + neighbours[n];

        around[n] = there < 1 ? NULL : seen_frame(movie, (u32)there);
    }
    goes_on = !failed && around[0] != NULL && drawn_movie == movie && drawn_number + 1 == number;
    drawn_movie = movie;
    drawn_number = number;
    return true;
}

/* Gives the frame that the next one will need to a job, if the stream has it. */
static Seen *look_ahead(Movie movie, u32 number)
{
    Seen *frame = &seen[number % SEEN];
    const u8 *data = movie_stream_frame(number, &packed_size);

    if (data == NULL || packed_size < 8 || packed_size > sizeof packed
            || (frame->movie == movie && frame->number == number)) {
        return NULL;
    }
    memcpy(packed, data, packed_size);
    frame->movie = movie;
    frame->number = number;
    return frame;
}

static int within(int at, int most)
{
    return at < 0 ? 0 : at > most ? most : at;
}

/* Each number becomes the mean of those round it, `near` to each side, MEAN_MOST at most. */
enum { MEAN_MOST = 2 };
static void mean_round(float *plane, int near)
{
    static float rows[PICTURE_HEIGHT][MOVIE_WIDTH];
    const float share = 1.0f / ((2 * near + 1) * (2 * near + 1));

    for (int y = 0; y < PICTURE_HEIGHT; y++) {
        memset(rows[y], 0, sizeof rows[y]);
        for (int from = y - near; from <= y + near; from++) {
            const float *row = plane + within(from, PICTURE_HEIGHT - 1) * MOVIE_WIDTH;

            for (int x = 0; x < MOVIE_WIDTH; x++) {
                rows[y][x] += row[x];
            }
        }
    }
    for (int y = 0; y < PICTURE_HEIGHT; y++) {
        float *to = plane + y * MOVIE_WIDTH, line[MOVIE_WIDTH + 2 * MEAN_MOST];

        for (int x = -near; x < MOVIE_WIDTH + near; x++) {
            if (x < 0 || x >= MOVIE_WIDTH) {
                line[x + near] = rows[y][within(x, MOVIE_WIDTH - 1)];
            }
        }
        memcpy(line + near, rows[y], sizeof rows[y]);
        memset(to, 0, MOVIE_WIDTH * sizeof *to);
        for (int from = 0; from <= 2 * near; from++) {
            for (int x = 0; x < MOVIE_WIDTH; x++) {
                to[x] += share * line[x + from];
            }
        }
    }
}

/* Where a cell has moved and one round it has not moved with it. And where a cell seems to stand but several round it
   drift, for then it most likely does too. */
static void find_tears(bool *torn)
{
    enum { ACROSS = MOVIE_WIDTH / MOVIE_CELL, DOWN = CELLS / ACROSS, DRIFT = 4, DRIFTING = 3 };

    for (int row = 0; row < DOWN; row++) {
        for (int column = 0; column < ACROSS; column++) {
            MovieWay way = ways[row * ACROSS + column];
            unsigned drifting = 0;
            bool apart = false;

            for (int n = 0; n < 9; n++) {
                MovieWay other = ways[within(row + n / 3 - 1, DOWN - 1) * ACROSS + within(column + n % 3 - 1, ACROSS - 1)];

                apart |= other.x != way.x || other.y != way.y;
                drifting += (other.x != 0 || other.y != 0) && other.x >= -DRIFT && other.x <= DRIFT
                            && other.y >= -DRIFT && other.y <= DRIFT;
            }
            torn[row * ACROSS + column] = apart && (way.x != 0 || way.y != 0 || drifting >= DRIFTING);
        }
    }
}

/* How much of its count each dot of the picture drawn last keeps: nothing in a torn cell, and less than all beside one,
   or its square edge would show in an even sky. */
static void find_whole(float *whole)
{
    static float round[PICTURE_HEIGHT * MOVIE_WIDTH];
    static bool torn[CELLS];

    find_tears(torn);
    for (unsigned dot = 0; dot < PICTURE_HEIGHT * MOVIE_WIDTH; dot++) {
        unsigned x = dot % MOVIE_WIDTH, y = dot / MOVIE_WIDTH;

        whole[dot] = torn[y / MOVIE_CELL * (MOVIE_WIDTH / MOVIE_CELL) + x / MOVIE_CELL] ? 0.0f : 1.0f;
    }
    memcpy(round, whole, sizeof round);
    mean_round(round, 2);
    for (unsigned dot = 0; dot < PICTURE_HEIGHT * MOVIE_WIDTH; dot++) {
        whole[dot] *= round[dot] > 0.5f ? 2.0f * round[dot] - 1.0f : 0.0f;
    }
}

/* The picture drawn last, laid over this frame. A way is in quarters of a dot, so in whole dots of the large picture.
   Where there is none, the frame itself stands for it. */
static void carry_on(void)
{
    static float whole[PICTURE_HEIGHT * MOVIE_WIDTH];

    if (goes_on) {
        find_whole(whole);
    }
    for (int y = 0; y < PICTURE_HEIGHT; y++) {
        for (int x = 0; x < MOVIE_WIDTH; x++) {
            const MovieDot *dot = &middle->dots[y * MOVIE_WIDTH + x];
            MovieWay way = ways[y / MOVIE_CELL * (MOVIE_WIDTH / MOVIE_CELL) + x / MOVIE_CELL];
            float *to = input + (y * MOVIE_WIDTH + x) * WIDE_INPUTS + FRAMES_IN;

            if (!goes_on || way.x == MOVIE_NOWHERE) {
                for (int n = 0; n < NET_TIMES * NET_TIMES; n++) {
                    *to++ = dot->part[1];
                }
                for (int n = 0; n < 4; n++) {
                    *to++ = dot->part[2];
                    *to++ = dot->part[3];
                }
                memset(to, 0, 4 * sizeof *to);
                continue;
            }
            int left = NET_TIMES * x + way.x, left_colour = 2 * x + ((way.x + 1) >> 1);

            if (left >= 0 && left + NET_TIMES <= MOVIE_NET_WIDTH && left_colour >= 0 && left_colour + 2 <= MOVIE_NET_WIDTH / 2) {
                float share = whole[y * MOVIE_WIDTH + x] / MOST_FRAMES;

                for (int j = 0; j < NET_TIMES; j++) {
                    memcpy(to + j * NET_TIMES, &drawn_bright[within(NET_TIMES * y + j + way.y, MOVIE_NET_HEIGHT - 1)][left],
                           NET_TIMES * sizeof *to);
                }
                for (int j = 0; j < 2; j++) {
                    int row = within(2 * y + j + ((way.y + 1) >> 1), MOVIE_NET_HEIGHT / 2 - 1);

                    memcpy(to + 16 + 4 * j, drawn_colour[row][left_colour], 4 * sizeof *to);
                    to[LAST_NUMBERS + 2 * j] = share * drawn_frames[row][left_colour];
                    to[LAST_NUMBERS + 2 * j + 1] = share * drawn_frames[row][left_colour + 1];
                }
                continue;
            }
            for (int j = 0; j < NET_TIMES; j++) {
                const float *row = drawn_bright[within(NET_TIMES * y + j + way.y, MOVIE_NET_HEIGHT - 1)];

                for (int i = 0; i < NET_TIMES; i++) {
                    *to++ = row[within(NET_TIMES * x + i + way.x, MOVIE_NET_WIDTH - 1)];
                }
            }
            for (int j = 0; j < 2; j++) {
                const float (*row)[2] = drawn_colour[within(2 * y + j + ((way.y + 1) >> 1), MOVIE_NET_HEIGHT / 2 - 1)];

                for (int i = 0; i < 2; i++) {
                    const float *colour = row[within(2 * x + i + ((way.x + 1) >> 1), MOVIE_NET_WIDTH / 2 - 1)];

                    *to++ = colour[0];
                    *to++ = colour[1];
                }
            }
            for (int j = 0; j < 2; j++) {
                const float *row = drawn_frames[within(2 * y + j + ((way.y + 1) >> 1), MOVIE_NET_HEIGHT / 2 - 1)];

                for (int i = 0; i < 2; i++) {
                    *to++ = whole[y * MOVIE_WIDTH + x] / MOST_FRAMES
                            * row[within(2 * x + i + ((way.x + 1) >> 1), MOVIE_NET_WIDTH / 2 - 1)];
                }
            }
        }
    }
}

/* How well the picture drawn last fits this frame, for each dot: SURE where nothing differs, less the more it does, and
   -SURE at most. Two things tell, brightness and colour together: the frame before, laid over this one, in the mean of
   five by five dots; and the picture itself beside what the net now draws, in that of three by three. The second finds
   a drift too slow to show between two frames, before it adds up to a slip. */
enum { KINDS = 3 };
static const float sure_most = 20.0f, frames_apart = 4.0f, slipped = 6.0f;
static float likeness[PICTURE_HEIGHT * MOVIE_WIDTH];

/* A row of the means of the four dots that evenly enlarging the colour makes of one: three quarters of its own, and an eighth
   of each neighbour's, across and down. */
static void even_colour(int y, unsigned which, float *to)
{
    static const float weights[3] = { 0.125f, 0.75f, 0.125f };

    memset(to, 0, MOVIE_WIDTH * sizeof *to);
    for (int j = 0; j < 3; j++) {
        const float *row = own_colour[which][within(y + j - 1, PICTURE_HEIGHT - 1)];

        for (int i = 0; i < 3; i++) {
            const float weight = weights[j] * weights[i];

            for (int x = 0; x < MOVIE_WIDTH; x++) {
                to[x] += weight * row[x + i];
            }
        }
    }
}

/* What the picture drawn last differs by from what the net now draws: for four dots the sums of their brightness, and for
   each of them those of its colour, blue and red. */
static Four apart_of_four(const float *last, const float *made, Four colours[2])
{
    Four sum = { 0.0f }, rows[LANES], pairs[LANES];

    for (unsigned four = 0; four < NET_TIMES; four++) {
        Four low, high, low_next, high_next;

        for (unsigned dot = 0; dot < LANES; dot++) {
            rows[dot] = *(const Four *)(last + dot * WIDE_INPUTS + four * LANES) - *(const Four *)(made + dot * LAST_NUMBERS + four * LANES);
        }
        low = __builtin_shufflevector(rows[0], rows[1], 0, 4, 1, 5);
        low_next = __builtin_shufflevector(rows[2], rows[3], 0, 4, 1, 5);
        high = __builtin_shufflevector(rows[0], rows[1], 2, 6, 3, 7);
        high_next = __builtin_shufflevector(rows[2], rows[3], 2, 6, 3, 7);
        sum += __builtin_shufflevector(low, low_next, 0, 1, 4, 5);
        sum += __builtin_shufflevector(low, low_next, 2, 3, 6, 7);
        sum += __builtin_shufflevector(high, high_next, 0, 1, 4, 5);
        sum += __builtin_shufflevector(high, high_next, 2, 3, 6, 7);
    }
    for (unsigned dot = 0; dot < LANES; dot++) {
        const float *was = last + dot * WIDE_INPUTS + 16, *is = made + dot * LAST_NUMBERS + 16;
        Four upper = *(const Four *)was - *(const Four *)is, lower = *(const Four *)(was + LANES) - *(const Four *)(is + LANES);

        pairs[dot] = upper + __builtin_shufflevector(upper, upper, 2, 3, 2, 3);
        pairs[dot] += lower;
        pairs[dot] += __builtin_shufflevector(lower, lower, 2, 3, 2, 3);
    }
    pairs[0] = __builtin_shufflevector(pairs[0], pairs[1], 0, 4, 1, 5);
    pairs[2] = __builtin_shufflevector(pairs[2], pairs[3], 0, 4, 1, 5);
    colours[0] = __builtin_shufflevector(pairs[0], pairs[2], 0, 1, 4, 5);
    colours[1] = __builtin_shufflevector(pairs[0], pairs[2], 2, 3, 6, 7);
    return sum;
}

static void find_likeness(const float *output)
{
    enum { BRIGHT = NET_TIMES * NET_TIMES };
    static float frames[KINDS][PICTURE_HEIGHT * MOVIE_WIDTH], slip[KINDS][PICTURE_HEIGHT * MOVIE_WIDTH];

    for (unsigned y = 0; y < PICTURE_HEIGHT; y++) {
        float even[2][MOVIE_WIDTH];

        even_colour((int)y, 0, even[0]);
        even_colour((int)y, 1, even[1]);
        for (unsigned x = 0; x < MOVIE_WIDTH; x += LANES) {
            unsigned dot = y * MOVIE_WIDTH + x;
            const float *in = input + dot * WIDE_INPUTS;
            Four colours[2];

            *(Four *)&slip[0][dot] = apart_of_four(in + FRAMES_IN, output + dot * LAST_NUMBERS, colours) / (float)BRIGHT;
            for (unsigned n = 0; n < 2; n++) {
                *(Four *)&slip[1 + n][dot] = 0.25f * colours[n] - *(const Four *)&even[n][x];
            }
            for (unsigned n = 0; n < LANES; n++) {
                const float *now = in + n * WIDE_INPUTS + 1, *before = now + MOVIE_DOT_PARTS;

                for (unsigned kind = 0; kind < KINDS; kind++) {
                    frames[kind][dot + n] = before[kind] - now[kind];
                }
            }
        }
    }
    for (unsigned kind = 0; kind < KINDS; kind++) {
        mean_round(frames[kind], 2);
        mean_round(slip[kind], 1);
    }
    for (unsigned dot = 0; dot < PICTURE_HEIGHT * MOVIE_WIDTH; dot++) {
        float between = 0.0f, from_drawn = 0.0f, apart;

        for (unsigned kind = 0; kind < KINDS; kind++) {
            between += __builtin_fabsf(frames[kind][dot]);
            from_drawn += __builtin_fabsf(slip[kind][dot]);
        }
        between *= 255.0f / frames_apart;
        from_drawn *= 255.0f / slipped;
        apart = between > from_drawn ? between : from_drawn;
        likeness[dot] = sure_most * (apart > 2.0f ? -1.0f : 1.0f - apart);
    }
}

/* What the net made of a frame, and the picture drawn last with it for as many frames as that still stands for. */
static void settle(const float *output)
{
    enum { BRIGHT = NET_TIMES * NET_TIMES };

    find_likeness(output);
    for (unsigned dot = 0; dot < PICTURE_HEIGHT * MOVIE_WIDTH; dot++) {
        const float *made = output + dot * LAST_NUMBERS, *last = input + dot * WIDE_INPUTS + FRAMES_IN;
        unsigned x = dot % MOVIE_WIDTH, y = dot / MOVIE_WIDTH;

        float sure = likeness[dot];
        float holds = 0.5f + 0.5f * sure / (1.0f + (sure < 0.0f ? -sure : sure));
        Four frames = holds * MOST_FRAMES * *(const Four *)(last + LAST_NUMBERS), stay = frames / (frames + 1.0f), more = frames + 1.0f;
        const Four upper = __builtin_shufflevector(stay, stay, 0, 0, 1, 1), lower = __builtin_shufflevector(stay, stay, 2, 2, 3, 3);

        *(Four *)stays[dot] = stay;
        for (unsigned n = 0; n < 4; n++) {
            drawn_frames[2 * y + n / 2][2 * x + n % 2] = more[n] < MOST_FRAMES ? more[n] : MOST_FRAMES;
        }
        for (unsigned n = 0; n < BRIGHT; n += LANES) {
            Four now = *(const Four *)(made + n);

            *(Four *)(settled[dot] + n) = now + (n < BRIGHT / 2 ? upper : lower) * (*(const Four *)(last + n) - now);
        }
        memcpy(settled[dot] + BRIGHT, made + BRIGHT, 8 * sizeof(float));
        memcpy(last_colour[dot], last + BRIGHT, sizeof last_colour[dot]);
    }
}

static void lay_neighbour(unsigned n)
{
    MovieWay found[CELLS];
    float *to = input + (n + 1) * MOVIE_DOT_PARTS;

    if (around[n] == NULL) {
        for (unsigned dot = 0; dot < PICTURE_HEIGHT * MOVIE_WIDTH; dot++) {
            memcpy(to + dot * WIDE_INPUTS, &middle->dots[dot], sizeof(MovieDot));
        }
        return;
    }
    movie_motion(n, middle->parts.bright[0], around[n]->parts.bright[0], MOVIE_WIDTH, PICTURE_HEIGHT, found);
    movie_lay_over(middle->dots, around[n]->dots, found, MOVIE_WIDTH, PICTURE_HEIGHT, to, WIDE_INPUTS);
    if (n == 0) {
        memcpy(ways, found, sizeof ways);
    }
}

/* A job for each neighbour. The one that is done last goes on alone, with the net and the picture. One more may be the next
   frame's unpacking, into its place. */
static void make_wide(void *context, u32 number)
{
    const float *output;

    if (number == NEIGHBOURS) {
        unpack(context, packed, packed_size);
        return;
    }
    lay_neighbour(number);
    if (atomic_fetch_sub(&neighbours_left, 1) != 1) {
        return;
    }
    for (unsigned dot = 0; dot < PICTURE_HEIGHT * MOVIE_WIDTH; dot++) {
        memcpy(input + dot * WIDE_INPUTS, &middle->dots[dot], sizeof(MovieDot));
    }
    for (unsigned y = 0; y < PICTURE_HEIGHT; y++) {
        for (unsigned which = 0; which < 2; which++) {
            float *row = own_colour[which][y];

            for (unsigned x = 0; x < MOVIE_WIDTH; x++) {
                row[x + 1] = middle->dots[y * MOVIE_WIDTH + x].part[2 + which];
            }
            row[0] = row[1];
            row[MOVIE_WIDTH + 1] = row[MOVIE_WIDTH];
        }
    }
    carry_on();
    output = movie_gpu_run(graph);
    failed = output == NULL;
    if (failed) {
        atomic_store(&bands_left, 0);
        return;
    }
    settle(output);
    for (unsigned band = 0; band < BANDS; band++) {
        make_band(settled, band);
    }
}

bool movie_net_select(unsigned width)
{
    movie_net_end();
    movie_gpu_free(graph);
    drawn_movie = MOVIE_NONE;
    failed = false;
    graph = width ? movie_gpu_new(MOVIE_WIDTH, PICTURE_HEIGHT, width, &input) : NULL;
    return !width || graph;
}
#endif

void movie_net_begin(const MovieParts *parts, Movie movie, u32 number)
{
    movie_net_end();
    source = parts;
    atomic_store(&bands_left, BANDS);
#ifdef CT_MOVIE_GPU
    if (graph) {
        Seen *next;
        failed = !look_around(movie, number);
        if (failed) {
            atomic_store(&bands_left, 0);
            return;
        }
        atomic_store(&neighbours_left, NEIGHBOURS);
        next = look_ahead(movie, number + AROUND + 1);
        in_work = nshvc_jobs_begin(make_wide, next, NEIGHBOURS + (next != NULL));
        return;
    }
#endif
    choose_table(movie, number);
    in_work = nshvc_jobs_begin(make_band, NULL, BANDS);
}

const u32 *movie_net_end(void)
{
    wait_for_work();
#ifdef CT_MOVIE_GPU
    if (failed) return NULL;
#endif
    return texels;
}

bool movie_net_is_done(void)
{
    return atomic_load(&bands_left) == 0;
}
