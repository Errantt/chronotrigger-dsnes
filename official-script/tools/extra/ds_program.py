"""The DS version's program and files, read out of the player's own dump: the ARM9 part, the overlays, and what is packed."""
import struct


def unpack_backwards(d):
    """The program's own packing: from the end to the front, with a part at the front that is left as it is."""
    size_and_head, more = struct.unpack("<II", d[-8:])
    if not more: return d[:-4]
    size, head = size_and_head & 0xFFFFFF, size_and_head >> 24
    kept, packed = d[:len(d) - size], d[len(d) - size:len(d) - head][::-1]
    out, i, wanted = bytearray(), 0, size + more
    while len(out) < wanted:
        flags = packed[i]; i += 1
        for bit in range(8):
            if len(out) >= wanted: break
            if flags & 0x80 >> bit:
                pair = packed[i] << 8 | packed[i + 1]; i += 2
                for _ in range((pair >> 12) + 3): out.append(out[-(pair & 0xFFF) - 3])
            else: out.append(packed[i]); i += 1
    return kept + bytes(out[:wanted][::-1])


def unpack(d):
    """The packing of the files (LZ, type 0x10)."""
    if d[0] != 0x10: return d
    wanted, out, i = int.from_bytes(d[1:4], "little"), bytearray(), 4
    while len(out) < wanted:
        flags = d[i]; i += 1
        for bit in range(8):
            if len(out) >= wanted: break
            if flags & 0x80 >> bit:
                pair = d[i] << 8 | d[i + 1]; i += 2
                for _ in range((pair >> 12) + 3): out.append(out[-(pair & 0xFFF) - 1])
            else: out.append(d[i]); i += 1
    return bytes(out)


class DsProgram:
    def __init__(self, ds):
        """`ds` is a DsTexts, which has the files."""
        self.ds, d = ds, ds.d
        at, _, _, size = struct.unpack_from("<4I", d, 0x20)
        self.arm9 = unpack_backwards(d[at:at + size])
        self.table, self.kept = struct.unpack_from("<I", d, 0x50)[0], {}

    def overlay(self, number):
        if number not in self.kept:
            row = struct.unpack_from("<8I", self.ds.d, self.table + 32 * number)
            a, b = struct.unpack_from("<II", self.ds.d, self.ds.files_at + 8 * row[6])
            data = self.ds.d[a:b]
            self.kept[number] = unpack_backwards(data) if row[7] >> 24 & 1 else data
        return self.kept[number]

    def has(self, name): return name in self.ds.files
    def file(self, name): return self.ds.read(name)
    def unpacked(self, name): return unpack(self.ds.read(name))
