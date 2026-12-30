"""The picture of Crono and Marle over the words "THE END", which the American cartridge has not (native/ct/setup/convert/the_end.c).

The DS version has it, drawn anew. For a ready-made download the setup's own converter puts it in, so there it is in the data already.
"""
import struct
from convert import the_end
from extra.ds_program import unpack

SHEETS, SHEET_BYTES, HEAD, FIRST_TILE = (0xD3, 0xCC, 0xD4), 0x1000, 8, 0x100
RECORD, NO_BOUNDS = 14, bytes([0, 0, 0, 0, 1])


class Places:
    """The sections as the_end.py asks for them."""
    def __init__(self, game): self.game = game
    def data(self, name): return self.game.data(name, 0)
    def blocks_of(self, name): return self.game.blocks(name, 0)
    def change_blocks(self, name, blocks): self.game.change_blocks(name, blocks, 0)
    def put(self, name, number, data):
        section = bytearray(self.data(name)); at = number * self.game._find(name, 0)[2]
        section[at:at + len(data)] = data
        self.game.change(name, section, 0)


def there(places): return places.data("place_records")[the_end.PLACE * RECORD + 1] == the_end.SET


def add(game, ds):
    """`ds` is a DsTexts, which has the files."""
    places = Places(game)
    if there(places): return
    sheets = places.blocks_of("ground_sheets")
    for number in SHEETS:
        art = unpack(ds.read(f"Map/Bg/Bg_{number:04d}_ncg.bin"))[HEAD:][:SHEET_BYTES].ljust(SHEET_BYTES, b"\0")
        sheets[number] = bytes(dot for two in art for dot in (two & 15, two >> 4))
    places.change_blocks("ground_sheets", sheets)
    cells, chips = b"", ds.read(f"PS_BIN/ChipTable/ChipTable_{the_end.SET:04d}.dat")
    for at in range(0, len(chips), 3):
        word = chips[at] | chips[at + 1] << 8
        cells += struct.pack("<H4B", (word & 0x3FF) + FIRST_TILE, word >> 12 & 7, chips[at + 2] & 1, word >> 10 & 1, word >> 11 & 1)
    sets = places.blocks_of("place_tile_sets")
    if len(cells) != len(sets[the_end.SET]): raise SystemExit("the picture of THE END has another number of map tiles")
    sets[the_end.SET] = cells
    places.change_blocks("place_tile_sets", sets)
    colours = unpack(ds.read(f"Map/Bg/BgPlt_{the_end.COLOURS:04d}_ncl.bin"))[HEAD:]
    places.put("place_colours", the_end.COLOURS, b"".join(colours[32 * row + 2:32 * row + 32] for row in range(1, 8)))
    record = bytearray(places.data("place_records")[the_end.PLACE * RECORD:][:RECORD])
    record[1], record[3], record[4], record[8:13] = the_end.SET, the_end.COLOURS, the_end.LAYOUT, NO_BOUNDS
    places.put("place_records", the_end.PLACE, record)
    the_end.centre(places)
