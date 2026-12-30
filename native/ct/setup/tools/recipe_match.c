/* recipe_match.c: how one file is made of the bytes of another, for official-script/tools/extra_recipe.py:
 *
 *   recipe_match SOURCE WANTED SOURCE-2 WANTED-2 STEPS
 *
 * The steps are those of convert/restored.c: a number n; n / 2 bytes, which stand behind it if n is even, and else come from the
 * place that the next number says, in the source or, behind its end, in what has been made so far. The second pair is of
 * the same sizes, and the same steps make it: that is the data with the other picture of THE END. It prints how many bytes are
 * written out, and how many of them at most behind one another.
 *
 * It is no part of the game. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LEAST = 5, HASH_BITS = 22, DEEP = 400, LONG = 4096 };

static uint16_t *all;                           /* the source and what is wanted behind it: a byte of each pair in one */
static size_t source, wanted;
static uint32_t *newest, *before;               /* the places that begin with the same bytes, plus 1 */
static FILE *out;

static uint8_t *load(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    uint8_t *p;

    if (f == NULL) {
        fprintf(stderr, "recipe_match: %s cannot be read\n", path);
        exit(1);
    }
    fseek(f, 0, SEEK_END);
    *n = (size_t)ftell(f);
    rewind(f);
    p = malloc(*n + 1);
    if (p == NULL || fread(p, 1, *n, f) != *n) {
        exit(1);
    }
    fclose(f);
    return p;
}

static uint32_t hash(const uint16_t *p)
{
    uint32_t h = 0;
    int i;

    for (i = 0; i < LEAST; i++) {
        h = (h ^ p[i]) * 0x9E3779B1u;
        h ^= h >> 15;
    }
    return h >> (32 - HASH_BITS);
}

static void note(size_t at)
{
    uint32_t h;

    if (at + LEAST <= source + wanted) {
        h = hash(all + at);
        before[at] = newest[h];
        newest[h] = (uint32_t)at + 1;
    }
}

static void number(size_t n)
{
    do {
        fputc((int)(n & 127) | (n > 127 ? 128 : 0), out);
        n >>= 7;
    } while (n != 0);
}

typedef struct Run { size_t from, n; } Run;

static void look(Run *best, size_t place, size_t at)
{
    size_t here = source + at, most = wanted - at, n = 0;

    if (place >= here || (best->n != 0 && best->n < most && all[place + best->n] != all[here + best->n])) {
        return;
    }
    if (place < source && source - place < most) {
        most = source - place;                  /* (a run does not go over the source's end) */
    }
    while (n < most && all[place + n] == all[here + n]) {
        n++;
    }
    if (n >= LEAST && n > best->n) {
        *best = (Run){ place, n };
    }
}

int main(int argc, char **argv)
{
    uint8_t *p[4];
    size_t n[4], at = 0, own = 0, i, beside = 0, sum = 0, longest = 0;
    int k;

    if (argc != 6) {
        fprintf(stderr, "usage: recipe_match SOURCE WANTED SOURCE-2 WANTED-2 STEPS\n");
        return 2;
    }
    for (k = 0; k < 4; k++) {
        p[k] = load(argv[k + 1], &n[k]);
    }
    source = n[0], wanted = n[1];
    if (n[2] != source || n[3] != wanted) {
        fprintf(stderr, "recipe_match: the two pairs are not of the same sizes\n");
        return 1;
    }
    all = malloc((source + wanted + LEAST) * sizeof *all);
    newest = calloc((size_t)1 << HASH_BITS, sizeof *newest);
    before = calloc(source + wanted, sizeof *before);
    out = fopen(argv[5], "wb");
    if (all == NULL || newest == NULL || before == NULL || out == NULL) {
        return 1;
    }
    for (i = 0; i < source; i++) {
        all[i] = (uint16_t)(p[0][i] | p[2][i] << 8);
    }
    for (i = 0; i < wanted; i++) {
        all[source + i] = (uint16_t)(p[1][i] | p[3][i] << 8);
    }
    for (i = 0; i < source; i++) {
        note(i);
    }
    while (at <= wanted) {
        Run best = { 0, 0 };
        size_t end;

        if (at < wanted) {
            look(&best, beside + at, at);       /* on beside the last one, after a difference */
            look(&best, at, at);
            if (at + LEAST <= wanted && best.n < LONG) {
                uint32_t next = newest[hash(all + source + at)];

                for (k = 0; next != 0 && k < DEEP && best.n < LONG; k++, next = before[next - 1]) {
                    look(&best, next - 1, at);
                }
            }
        }
        if ((best.n != 0 || at == wanted) && at > own) {
            number((at - own) * 2);
            for (i = own; i < at; i++) {
                if (p[1][i] != p[3][i]) {
                    fprintf(stderr, "recipe_match: at %zu the two differ, and neither source has it\n", i);
                    return 1;
                }
            }
            fwrite(p[1] + own, 1, at - own, out);
            sum += at - own;
            longest = at - own > longest ? at - own : longest;
        }
        if (at == wanted) {
            break;
        }
        if (best.n != 0) {
            number(best.n * 2 + 1);
            number(best.from);
            beside = best.from > at ? best.from - at : 0;
        }
        for (end = at + (best.n != 0 ? best.n : 1); at < end; at++) {
            note(source + at);
        }
        own = best.n != 0 ? at : own;
    }
    if (fclose(out) != 0) {
        return 1;
    }
    printf("%zu %zu\n", sum, longest);
    return 0;
}
