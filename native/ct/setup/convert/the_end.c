/* the_end.c: the picture of Crono and Marle by night over the words "THE END" (the_end.py).
 *
 * The Japanese cartridge has it in place $058, where the ending's last script goes, and shows it there; the American one has a
 * black room in its stead. It still has the picture's map, map tiles and colours, but other data lies over most of its dots.
 *
 * The DS version has the picture too, drawn anew: a little lower, and in brighter colours. That is the one put in, as its
 * cartridge is needed for the script anyway. Who set the game up when the Japanese cartridge was still asked for has that
 * among what the setup kept, and goes on with its picture.
 *
 * In the original the picture and the words stand 8 dots to the right of the screen's middle, as the picture is put
 * together of whole map tiles. Here its map tiles are put together anew, so that it is in the middle of the screen and of
 * the map both, and with that in the middle of a window of any shape. The words go along with it. */
#include "the_end.h"

#include "ds.h"

enum { PLACE = 0x58, SCRIPT = 0x5A, FROM_SCRIPT = 0x58 };   /* the picture's place and its script, and the one leading there */
enum { MAP_CELLS = 32, TILES = MAP_CELLS / 2 };             /* the map is so many cells of 8 dots wide and high */
enum { LEFT = 1, DOWN = 2 };                /* how far the picture goes, in cells: 16 dots down, as the view does */
enum { CELL = 6, TILE = 4 * CELL };         /* the bytes of one, and of the four of a map tile */
enum { RECORD = 14, LAYOUT = 36 };

static const u8 sheet_numbers[THE_END_SHEETS] = { 0xD3, 0xCC, 0xD4 };       /* as ground_sheet_sets has them for the set */

EndPicture the_end_of_japanese(const Rom *rom)
{
    EndPicture out = { 0 };
    int n;

    for (n = 0; n < THE_END_SHEETS; n++) {
        Bytes data = rom_unpack(rom, rom_u24(rom, 0xF62220 + 3 * (u32)sheet_numbers[n]), NULL);

        put_tiles(&out.sheets[n], data.p, data.n, 4);
    }
    return out;
}

/* The DS version counts its tiles from the first sheet on, and has two dots in a byte. */
EndPicture the_end_of_ds(const u8 *ds)
{
    enum { FIRST_TILE = 0x100, COLOURS = 16, ROWS = 7 };
    const u8 *cells = ds + THE_END_SHEETS * DS_SHEET_BYTES, *colours = cells + DS_CELLS_BYTES;
    EndPicture out = { 0 };
    int n, i;

    for (n = 0; n < THE_END_SHEETS; n++) {
        for (i = 0; i < DS_SHEET_BYTES; i++) {
            put_u8(&out.sheets[n], ds[n * DS_SHEET_BYTES + i] & 15);
            put_u8(&out.sheets[n], ds[n * DS_SHEET_BYTES + i] >> 4);
        }
    }
    for (i = 0; i < DS_CELLS_BYTES; i += 3) {
        int word = cells[i] | cells[i + 1] << 8;

        put_u16(&out.cells, (word & 0x3FF) + FIRST_TILE);
        put_u8(&out.cells, word >> 12 & 7);
        put_u8(&out.cells, cells[i + 2] & 1);
        put_u8(&out.cells, word >> 10 & 1);
        put_u8(&out.cells, word >> 11 & 1);
    }
    for (n = 1; n <= ROWS; n++) {               /* the first colour of each is none */
        put_bytes(&out.colours, colours + 2 * COLOURS * n + 2, 2 * (COLOURS - 1));
    }
    return out;
}

/* Layer 1 of the place with the picture in the middle, and the map tiles it needs for that. */
static void centre(Pack *pack)
{
    const u8 *record = pack_section(pack, "place_records")->data + PLACE * RECORD;
    int set_number = record[1], n, part;
    u32 first = le32(pack_section(pack, "place_layouts")->data + le16(record + 4) * LAYOUT);
    const u8 *numbers = pack_section(pack, "layout_tiles")->data + (size_t)first * 2;
    Blocks sets = pack_blocks_of(pack, "place_tile_sets"), made = { 0 };
    const u8 *set = sets.p[set_number].data;
    size_t room = sets.p[set_number].n;
    Bytes layer = { 0 }, tiles = { 0 };

    block_number(&made, set, TILE);         /* number 0 is empty and stays: the other layers are made of it */
    for (n = 0; n < TILES * TILES; n++) {
        u8 four[TILE];

        for (part = 0; part < 4; part++) {
            int x = mod(n % TILES * 2 + part % 2 + LEFT, MAP_CELLS), y = mod(n / TILES * 2 + part / 2 - DOWN, MAP_CELLS);
            size_t at = (le16(numbers + 2 * (y / 2 * TILES + x / 2)) * 4 + (u32)(y % 2 * 2 + x % 2)) * CELL;

            if (at + CELL > room) {
                fail("the picture of THE END has a map tile that is not there");
            }
            memcpy(four + part * CELL, set + at, CELL);
        }
        put_u16(&layer, block_number(&made, four, TILE));
    }
    for (n = 0; n < made.n; n++) {
        put_bytes(&tiles, made.p[n].data, TILE);
    }
    if (tiles.n > room) {
        fail("more map tiles than a set has");
    }
    put_zeros(&tiles, room - tiles.n);
    sets.p[set_number].data = tiles.p;
    pack_change_blocks(pack, "place_tile_sets", &sets);
    pack_put(pack, "layout_tiles", first, layer.p, layer.n);
}

void the_end_put(Pack *pack, EndPicture *picture)
{
    /* in place_records: which map tiles, colours and map, and that the view has no bounds, as the map is one screen */
    static const struct { u8 at, is; } record[] = {
        { 1, THE_END_SET }, { 3, THE_END_COLOURS }, { 4, THE_END_LAYOUT }, { 8, 0 }, { 9, 0 }, { 10, 0 }, { 11, 0 }, { 12, 1 }
    };
    u8 row[RECORD];
    Blocks sheets = pack_blocks_of(pack, "ground_sheets"), sets = pack_blocks_of(pack, "place_tile_sets");
    int n;

    memcpy(row, pack_section(pack, "place_records")->data + PLACE * RECORD, RECORD);
    for (n = 0; n < COUNT(record); n++) {
        row[record[n].at] = record[n].is;
    }
    pack_put(pack, "place_records", PLACE, row, RECORD);
    for (n = 0; n < THE_END_SHEETS; n++) {
        sheets.p[sheet_numbers[n]].data = picture->sheets[n].p;
        sheets.p[sheet_numbers[n]].n = picture->sheets[n].n;
    }
    pack_change_blocks(pack, "ground_sheets", &sheets);
    if (picture->cells.n != 0) {
        if (picture->cells.n != sets.p[THE_END_SET].n) {
            fail("the picture of THE END has another number of map tiles");
        }
        sets.p[THE_END_SET].data = picture->cells.p;
        pack_change_blocks(pack, "place_tile_sets", &sets);
        pack_put(pack, "place_colours", THE_END_COLOURS, picture->colours.p, picture->colours.n);
    }
    centre(pack);
}

/* Where the bytes stand, which are there once. */
static size_t only_place(const u8 *data, size_t n, const u8 *of, size_t size)
{
    size_t at, found = 0;
    int times = 0;

    for (at = 0; at + size <= n; at++) {
        if (memcmp(data + at, of, size) == 0) {
            found = at;
            times++;
        }
    }
    if (times != 1) {
        fail("the script of THE END is not as it was");
    }
    return found;
}

void the_end_script(int number, Bytes *block)
{
    if (number == FROM_SCRIPT) {
        /* To tile 8, 9 instead of 8, 8: the view then begins 16 dots down, in the middle of the map. */
        static const u8 to[5] = { 0xDF, PLACE, 0x02, 8, 8 };

        block->p[only_place(block->p, block->n, to, sizeof to) + 4] = 9;
    }
    if (number == SCRIPT) {
        /* The words are object 1. Its first function comes again behind the script, with an exact place instead of the
         * tile 8, 12: 8 dots to the left of that tile's middle and 16 below its edge. */
        static const u8 at_tile[3] = { 0x8B, 0x08, 0x0C }, at_dots[5] = { 0x8D, 0x00, 0x08, 0xF0, 0x0D };
        size_t start = 1 + (size_t)le16(block->p + 1 + 32), end = start, size, place, begins = block->n - 1;
        const u8 *function;

        while (end + 2 <= block->n && !(block->p[end] == 0xB2 && block->p[end + 1] == 0)) {
            end++;
        }
        if (end + 2 > block->n) {
            fail("the script of THE END is not as it was");
        }
        size = end + 2 - start;
        function = get_copy(block->p + start, size);
        place = only_place(function, size, at_tile, sizeof at_tile);
        put_bytes(block, function, place);
        put_bytes(block, at_dots, sizeof at_dots);
        put_bytes(block, function + place + sizeof at_tile, size - place - sizeof at_tile);
        block->p[1 + 32] = (u8)begins;
        block->p[1 + 33] = (u8)(begins >> 8);
    }
}
