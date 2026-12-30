/* restored.c: the restored script's sections of game.dat, made by a recipe.
 *
 * What the script says is decided and laid out by tools/convert/restored, in Python, for whoever works on it. A release
 * has the outcome instead, as a recipe (tools/convert/restored/recipe.py): take so many bytes from there, then these of
 * our own. What it takes is the player's: the American cartridge's texts and names, as they are and with their common
 * words written out, and the DS version's English texts in the American font's letters. What it has of its own is what
 * was written anew.
 *
 * The recipe: how many sections as a half; for each the length of its name and the name; the bytes of an element as a
 * half, and its kind; for texts how many as a half, and the length of each as a half; how many bytes it has as a word;
 * and steps until they are there. A step is a number n in groups of seven bits, lowest first: n / 2 bytes, which stand
 * behind it if n is even, and otherwise come from the place that the next number says. */
#include "restored.h"

#include <stdio.h>

#include "ds.h"

enum { PLAIN, TEXTS, WIDE };                    /* WIDE: numbers of two bytes, all below 0xFF, or 0xFFFF for none */
enum { NEW_LINE = 6, EXTRA = 0x12, FIRST_WORD = 0x21, FIRST_LETTER = 0xA0, FIRST_EXTRA_WORD = 8, WORDS_BEFORE = 31 };
enum { FONT_COUNT = 8, FONT_TABLE = 12, CHARACTERS = 0x7F, NO_LETTER = 0xFFFF, NUMBERS = 0x400 };
enum { ARCHIVE_HEAD = 16, ENGLISH = 1, LANGUAGES = 4 };         /* four texts belong together: nothing, English, nothing, French */
enum { DIALOGUE_LISTS = 26 };
enum { DOT = 0xE8, DOTS = 0xF1, QUOTE = 0xE7, STOPS = 1, UNSEEN = 2 };

/* ---- the recipe read on ---- */
typedef struct Reader { const u8 *p; size_t n, at; } Reader;

static u32 byte_of(Reader *r)
{
    if (r->at >= r->n) {
        fail("the restored script's recipe is cut short");
    }
    return r->p[r->at++];
}

static u32 half_of(Reader *r) { u32 low = byte_of(r); return low | byte_of(r) << 8; }
static u32 word_of(Reader *r) { u32 low = half_of(r); return low | half_of(r) << 16; }

static u32 number_of(Reader *r)
{
    u32 out = 0, one;
    int by = 0;

    do {
        one = byte_of(r);
        out |= (one & 0x7F) << by;
        by += 7;
    } while (one & 0x80 && by < 32);
    return out;
}

#ifdef CT_RESTORED_SCRIPT
typedef struct Made { char name[NAME_BYTES]; u32 element, kind, count, bytes; const u8 *lengths; } Made;

static Made section_of(Reader *r)
{
    Made m = { 0 };
    u32 n = byte_of(r), i;

    if (n >= NAME_BYTES) {
        fail("the restored script's recipe is not of this form");
    }
    for (i = 0; i < n; i++) {
        m.name[i] = (char)byte_of(r);
    }
    m.element = half_of(r);
    m.kind = byte_of(r);
    if (m.kind == TEXTS) {
        m.count = half_of(r);
        m.lengths = r->p + r->at;
        r->at += 2 * (size_t)m.count;
    }
    m.bytes = word_of(r);
    return m;
}
#endif

/* ---- what is taken from ---- */

/* A text with its common words written out, as the text program shows them. */
static void put_spelled(Bytes *out, const u8 *text, size_t n, const Blocks *words)
{
    size_t at = 0;

    while (at < n) {
        u32 code = text[at++], word = 0x10000;

        if (code >= FIRST_WORD && code < FIRST_LETTER) {
            word = code - FIRST_WORD;
        } else if (code == EXTRA && at < n && text[at] >= FIRST_EXTRA_WORD) {
            word = (u32)text[at++] - FIRST_EXTRA_WORD + WORDS_BEFORE;
        }
        if (word != 0x10000) {
            if (word >= (u32)words->n) {
                fail("a text has a common word that is not there");
            }
            put_bytes(out, words->p[word].data, words->p[word].n);
        } else {
            put_u8(out, (int)code);
        }
    }
}

typedef struct DsFile { const u8 *p; size_t n; } DsFile;

static DsFile ds_file(const u8 *ds, size_t bytes, u32 number, char name[DS_NAME_BYTES + 1])
{
    const u8 *entry = ds + 4 + (size_t)number * DS_ENTRY_BYTES;
    u32 at = le32(entry + DS_NAME_BYTES), n = le32(entry + DS_NAME_BYTES + 4);

    if (at > bytes || n > bytes - at) {
        fail("the DS version's texts are cut short");
    }
    memcpy(name, entry, DS_NAME_BYTES);
    name[DS_NAME_BYTES] = 0;
    return (DsFile){ ds + at, n };
}

/* What each number of a DS text is in the American font; 0 for what is not there. */
static void letters_of(DsFile font, u8 letters[NUMBERS])
{
    /* From letter 0xA0 on, but for the signs that ASCII has not, which stand as a blank. */
    static const char american[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?/  :&()'.,=-+% ";
    static const struct { u16 number; u8 code; } others[] = {
        { 0x177, 19 }, { 0x178, 20 }, { 0x179, 21 }, { 0x17A, 22 }, { 0x17B, 23 }, { 0x17C, 24 }, { 0x17D, 25 },
        { 0x17E, 32 }, { 0x17F, 12 }, { 0x181, 31 }, { 0x182, 27 }, { 0x183, 28 }, { 0x184, 29 }, { 0x188, 26 },
        { 0x38, 0xEF }, { 0x70, 0xEF }, { 0x72, 0xD1 }, { 0x56, 0xF4 }, { 0x62, 0xEE }, { 0x7A, UNSEEN }, { 0x7F, UNSEEN },
        { 0x8D, UNSEEN }
    };
    u32 count, n;

    memset(letters, 0, NUMBERS);
    if (font.n < FONT_TABLE || (count = le16(font.p + FONT_COUNT)) < CHARACTERS || font.n < FONT_TABLE + 2 * (size_t)count) {
        fail("the DS version's font is not of this form");
    }
    for (n = 0; n < CHARACTERS; n++) {
        u32 number = le16(font.p + FONT_TABLE + 2 * n);
        const char *found = n > ' ' ? strchr(american, (int)n) : NULL;
        u8 code = n == 0 ? STOPS : n == '\n' ? NEW_LINE : n == ' ' ? 0xEF : found != NULL ? (u8)(FIRST_LETTER + (found - american)) : 0;

        if (number < NUMBERS && letters[number] == 0) {         /* (a letter for two characters is the first's) */
            letters[number] = code;
        }
    }
    for (n = 0; n < COUNT(others); n++) {
        letters[others[n].number] = others[n].code;
    }
    for (n = 0x18A; n < 0x194; n++) {
        letters[n] = UNSEEN;
    }
}

/* A letter is a number written as in UTF-8. */
static void put_ds_text(Bytes *out, const u8 *p, const u8 *end, const u8 letters[NUMBERS])
{
    size_t dots = 0;

    while (p < end) {
        u32 number = *p++;
        u8 code;

        if (number >= 0xC0 && number < 0xE0 && p < end) {
            number = (number & 0x1F) << 6 | (*p++ & 0x3F);
        } else if (number >= 0x80) {
            number = NUMBERS;
        }
        code = number < NUMBERS ? letters[number] : 0;
        if (code == STOPS) {
            break;
        }
        if (code == UNSEEN) {
            continue;
        }
        dots = code == DOT ? dots + 1 : 0;
        if (dots == 3) {                        /* three are one letter */
            out->n -= 2;
            code = DOTS;
            dots = 0;
        }
        put_u8(out, code);
    }
    put_u8(out, 0);
}

static void put_ds(Bytes *out, const u8 *ds, size_t bytes)
{
    char name[DS_NAME_BYTES + 1];
    u8 letters[NUMBERS];
    u32 count, i;
    bool font = false;

    if (bytes < 4 || (count = le32(ds)) > (bytes - 4) / DS_ENTRY_BYTES) {
        fail("the DS version's texts are cut short");
    }
    for (i = 0; i < count; i++) {
        DsFile file = ds_file(ds, bytes, i, name);

        if (strcmp(name, "msgcmn.fnt") == 0) {
            letters_of(file, letters);
            font = true;
        }
    }
    if (!font) {
        fail("the DS version's font is not there");
    }
    for (i = 0; i < count; i++) {
        DsFile file = ds_file(ds, bytes, i, name);
        size_t length = strlen(name);
        u32 texts, n;

        if (length < 4 || strcmp(name + length - 4, ".msg") != 0 || file.n < ARCHIVE_HEAD + 4) {
            continue;
        }
        texts = (le32(file.p + ARCHIVE_HEAD) - ARCHIVE_HEAD) / 4;
        if (le32(file.p + ARCHIVE_HEAD) > file.n) {
            fail("the DS version's texts are not of this form");
        }
        for (n = ENGLISH; n < texts; n += LANGUAGES) {
            u32 from = le32(file.p + ARCHIVE_HEAD + 4 * n),
                to = n + 1 < texts ? le32(file.p + ARCHIVE_HEAD + 4 * n + 4) : (u32)file.n;

            if (from > to || to > file.n) {
                fail("the DS version's texts are not of this form");
            }
            put_ds_text(out, file.p + from, file.p + to, letters);
        }
    }
}

/* ---- the sections ---- */

/* A place behind the end of `from` is one in what has been made so far: that can be a run that goes on into itself. */
static void put_steps(Bytes *out, Reader *r, size_t bytes, const Bytes *from)
{
    while (out->n < bytes) {
        u32 step = number_of(r), n = step >> 1;

        if (n == 0 || n > bytes - out->n) {
            fail("the restored script's recipe is not of this form");
        }
        if (step & 1) {
            u32 at = number_of(r);

            if (at >= from->n && at - from->n < out->n) {
                for (at -= (u32)from->n; n != 0; n--) {
                    put_u8(out, out->p[at++]);
                }
                continue;
            }
            if (at > from->n || n > from->n - at) {
                fail("the restored script's recipe takes what is not there");
            }
            put_bytes(out, from->p + at, n);
        } else {
            if (n > r->n - r->at) {
                fail("the restored script's recipe is cut short");
            }
            put_bytes(out, r->p + r->at, n);
            r->at += n;
        }
    }
}

#ifdef CT_RESTORED_SCRIPT                       /* (this fork makes the DS version's script instead: official_build) */
static void skip_steps(Reader *r, size_t bytes)
{
    size_t done = 0;

    while (done < bytes) {
        u32 step = number_of(r);

        if (step & 1) {
            number_of(r);
        } else {
            r->at += step >> 1;
        }
        done += step >> 1;
        if (step >> 1 == 0) {
            fail("the restored script's recipe is not of this form");
        }
    }
}

void restored_build(const Pack *english, const u8 *ds, size_t ds_bytes, Pack *out)
{
    Pack *pack = (Pack *)english;               /* (it is only read) */
    Reader r = { restored_recipe, restored_recipe_bytes, 0 };
    Blocks words = pack_blocks_of(pack, "text_common_words");
    Bytes from = { 0 };
    u32 count = half_of(&r), n, i;
    size_t begins = r.at;

    /* ---- the American version's, as the sections are, and then the texts written out ---- */
    for (n = 0; n < count; n++) {
        Made m = section_of(&r);
        const Section *own = pack_section(pack, m.name);

        for (i = 0; i < own->bytes; i += m.kind == WIDE ? 2 : 1) {
            put_u8(&from, own->data[i]);
        }
        if (m.kind == TEXTS) {
            Blocks texts = pack_blocks_of(pack, m.name);
            int text;

            for (text = 0; text < texts.n; text++) {
                put_spelled(&from, texts.p[text].data, texts.p[text].n, &words);
            }
        }
        skip_steps(&r, m.bytes);
    }
    put_ds(&from, ds, ds_bytes);

    r.at = begins;
    for (n = 0; n < count; n++) {
        Made m = section_of(&r);
        Bytes data = { 0 }, wide = { 0 };

        put_steps(&data, &r, m.bytes, &from);
        if (m.kind == TEXTS) {
            char name[NAME_BYTES + 8];
            Bytes starts = { 0 };
            u32 at = 0;

            put_u32(&starts, 0);
            for (i = 0; i < m.count; i++) {
                at += le16(m.lengths + 2 * i);
                put_u32(&starts, at);
            }
            if (at != m.bytes) {
                fail("the restored script's recipe is not of this form");
            }
            snprintf(name, sizeof name, "%s.starts", m.name);
            pack_bytes(out, name, &starts, 4);
        } else if (m.kind == WIDE) {
            for (i = 0; i < data.n; i++) {
                put_u16(&wide, data.p[i] == 0xFF ? 0xFFFF : data.p[i]);
            }
            data = wide;
        }
        pack_bytes(out, m.name, &data, m.element);
    }
}
#endif

/* ---- the DS version's script ---- */

/* A whole game.dat: the dialogue, the names and the menus' words of the DS version, laid out for this game's windows. It is
 * decided in official-script/tools, and official-script/tools/setup_recipe.py writes the recipe: how many bytes the file has
 * as a word; how many of its lists say where texts begin, as a word, and for each where it lies in the file and how many
 * numbers it has; and steps until all bytes are there. Those lists come as the texts' lengths and are added up here. What is taken from is `plain`, the American version's dialogue with its common
 * words written out, and the DS version's texts, one behind the other. */
Bytes official_build(const u8 *plain, size_t plain_bytes, const Pack *english, const u8 *ds, size_t ds_bytes, Bytes *texts_of)
{
    Pack *pack = (Pack *)english;               /* (it is only read) */
    Reader r = { official_recipe, official_recipe_bytes, 0 };
    Blocks words = pack_blocks_of(pack, "text_common_words");
    Bytes from = { 0 }, out = { 0 };
    u32 bytes = word_of(&r), lists = word_of(&r), n, i;
    size_t begins = r.at;
    int list, text;

    put_bytes(&from, plain, plain_bytes);
    for (list = 0; list < DIALOGUE_LISTS; list++) {
        char name[NAME_BYTES];
        Blocks texts;

        snprintf(name, sizeof name, "dialogue_texts_%02d", list);
        texts = pack_blocks_of(pack, name);
        for (text = 0; text < texts.n; text++) {
            put_spelled(&from, texts.p[text].data, texts.p[text].n, &words);
        }
    }
    put_ds(&from, ds, ds_bytes);
    put_bytes(texts_of, from.p + plain_bytes, from.n - plain_bytes);
    r.at += 8 * (size_t)lists;
    put_steps(&out, &r, bytes, &from);
    r.at = begins;
    for (n = 0; n < lists; n++) {
        u32 at = word_of(&r), numbers = word_of(&r), sum = 0;

        if (at > out.n || numbers > (out.n - at) / 4) {
            fail("the script's recipe is not of this form");
        }
        for (i = 0; i < numbers; i++) {
            u8 *p = out.p + at + 4 * (size_t)i;

            sum += le32(p);
            p[0] = (u8)sum, p[1] = (u8)(sum >> 8), p[2] = (u8)(sum >> 16), p[3] = (u8)(sum >> 24);
        }
    }
    return out;
}

/* ---- the DS version's own places ---- */

/* A whole game.dat again. The recipe: how many bytes the file has as a word; how many of its lists have numbers that go up, as a word, and for
 * each where it lies in the file, how many numbers it has, how far apart they are, and how many bytes each has; and steps until
 * all bytes are there. Those numbers come as how much more each is than the one before, and are added up here. What is taken from is
 * `official`, the texts, and the parts of the cartridge, of which a picture's are a byte for each dot here. */
Bytes extra_build(const Bytes *official, const Bytes *texts, const u8 *extra, size_t extra_bytes)
{
    Reader r = { extra_recipe, extra_recipe_bytes, 0 };
    Bytes from = { 0 }, out = { 0 };
    u32 bytes = word_of(&r), lists = word_of(&r);
    size_t at = 0, begins = r.at, i, k;

    put_bytes(&from, official->p, official->n);
    put_bytes(&from, texts->p, texts->n);
    for (i = 0; i < ds_extra_count; at += ds_extra_parts[i++].bytes) {
        size_t n = ds_extra_parts[i].bytes;

        if (n > extra_bytes - at) {
            fail("what is there of the DS version is cut short");
        }
        if (ds_extra_parts[i].kind != DS_DOTS) {
            put_bytes(&from, extra + at, n);
            continue;
        }
        for (k = 0; k < n; k++) {
            put_u8(&from, extra[at + k] & 15);
            put_u8(&from, extra[at + k] >> 4);
        }
    }
    r.at += 16 * (size_t)lists;
    put_steps(&out, &r, bytes, &from);
    r.at = begins;
    for (i = 0; i < lists; i++) {
        u32 place = word_of(&r), numbers = word_of(&r), step = word_of(&r), width = word_of(&r), n;

        if (step == 0 || width > step || width > 4 || place < step || place > out.n || numbers > (out.n - place + step - width) / step) {
            fail("the recipe of the places is not of this form");
        }
        for (n = 0; n < numbers; n++, place += step) {
            u32 carry = 0;

            for (k = 0; k < width; k++) {
                carry += (u32)out.p[place + k] + out.p[place - step + k];
                out.p[place + k] = (u8)carry;
                carry >>= 8;
            }
        }
    }
    return out;
}
