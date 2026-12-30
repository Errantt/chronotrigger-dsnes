"""the_end.py: the picture of Crono and Marle by night over the words "THE END".

The Japanese cartridge has it in place $058, where the ending's last script goes, and shows it there; the American one has a
black room in its stead. It still has the picture's map, map tiles and colours, but other data lies over most of its dots.
official-script/tools/end_picture.py puts in the DS version's (setup/convert/the_end.c).

In the original the picture and the words stand 8 dots to the right of the screen's middle, as the picture is put together of
whole map tiles. Here its map tiles are put together anew, so that it is in the middle of the screen and of the map both, and
with that in the middle of a window of any shape. The words go along with it.
"""
import struct

PLACE, SCRIPT, FROM_SCRIPT = 0x58, 0x5A, 0x58       # the picture's place and its script, and the script that leads there
MAP_CELLS = 32                                      # the map is so many cells of 8 dots wide and high
LAYOUT, SET, COLOURS = 0x1E, 0x36, 0x58            # what the picture's place is made of
LEFT, DOWN = 1, 2                                   # how far the picture goes, in cells: 16 dots down, as the view does
CELL = 6                                            # the bytes of one


def centre(pack):
    """Layer 1 of the place with the picture in the middle, and the map tiles it needs for that."""
    record = struct.unpack_from('<4B2H5Bx', pack.data('place_records'), PLACE * 14)
    set_number, layout = record[1], record[4]
    first = struct.unpack_from('<4I', pack.data('place_layouts'), layout * 36)[0]
    tiles = MAP_CELLS // 2
    numbers = struct.unpack_from('<%dH' % tiles ** 2, pack.data('layout_tiles'), first * 2)
    sets = pack.blocks_of('place_tile_sets')

    def cell(x, y):
        x, y = (x + LEFT) % MAP_CELLS, (y - DOWN) % MAP_CELLS
        at = (numbers[y // 2 * tiles + x // 2] * 4 + y % 2 * 2 + x % 2) * CELL
        return sets[set_number][at:at + CELL]

    made = {sets[set_number][:4 * CELL]: 0}         # number 0 is empty and stays: the other layers are made of it
    layer = []
    for n in range(tiles ** 2):
        x, y = n % tiles * 2, n // tiles * 2
        four = b''.join(cell(x + part % 2, y + part // 2) for part in range(4))
        layer.append(made.setdefault(four, len(made)))
    room = len(sets[set_number])
    sets[set_number] = b''.join(made).ljust(room, b'\0')
    if len(sets[set_number]) != room:
        raise ValueError('more map tiles than a set has')
    pack.change_blocks('place_tile_sets', sets)
    pack.put('layout_tiles', first, struct.pack('<%dH' % len(layer), *layer))


def _changed(data, old, new):
    if data.count(old) != 1:
        raise ValueError('the script of THE END is not as it was')
    return data.replace(old, new)


def script(number, block):
    """An unpacked script, the byte before it included: the two that have to do with the picture changed, others as they are."""
    if number == FROM_SCRIPT:
        # To tile 8, 9 instead of 8, 8: the view then begins 16 dots down, in the middle of the map.
        return _changed(block, bytes([0xDF, PLACE, 0x02, 8, 8]), bytes([0xDF, PLACE, 0x02, 8, 9]))
    if number == SCRIPT:
        # The words are object 1. Its first function comes again behind the script, with an exact place instead of the tile
        # 8, 12: 8 dots to the left of that tile's middle and 16 below its edge.
        start = 1 + struct.unpack_from('<H', block, 1 + 32)[0]
        end = block.index(b'\xB2\0', start) + 2
        block += _changed(block[start:end], bytes([0x8B, 0x08, 0x0C]), struct.pack('<B2H', 0x8D, 0x0800, 0x0DF0))
        struct.pack_into('<H', block, 1 + 32, len(block) - 1 - (end - start + 2))
    return block
