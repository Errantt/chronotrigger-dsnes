"""Read the English texts of the DS version (USA, En/Fr) out of the player's own dump, with tags for its codes. The dump is
only read.

A text is UTF-8, but of the numbers of the font's glyphs, not of characters; the font has the table from one to the other. Numbers with no
character are the game's codes.
"""
import struct
from pathlib import Path

CONTROLS = {0x177 + i: f"<{n}>" for i, n in enumerate("NAME_CRO NAME_MAR NAME_LUC NAME_ROB NAME_FRO NAME_AYL NAME_MAG".split())}
CONTROLS |= {0x11: "\\", 0x17F: "<PAGE>", 0x180: "<CT>", 0x181: "<NAME_ITM>", 0x17E: "<NAME_SIL>",
             0x182: "<NAME_PT1>", 0x183: "<NAME_PT2>", 0x184: "<NAME_PT3>", 0x185: "<NAME_CNO>", 0x186: "<NAME_TEC>", 0x188: "<NICK_CRO>",
             0x18A: "<C1>", 0x18B: "</C1>", 0x18C: "<C2>", 0x18D: "</C2>", 0x18E: "<C3>", 0x18F: "</C3>", 0x190: "<C4>",
             0x191: "</C4>", 0x16F: "<NUMBER>", 0x197: "<AUTO_PAGE>", 0x198: "<AUTO_END>",
             0x192: "", 0x193: "",                              # around an answer's second line
             0x199: "<BTN_CONF>", 0x19C: "<BTN_WARP>",          # pictures of the buttons
             0x53: "<ICON_FIRE>", 0x58: "<ICON_SHADOW>", 0x5D: "<ICON_LIGHT>", 0x5E: "<ICON_WATER>",       # and of the elements
             0x3E: "", 0x6A: "★", 0x6B: "♥", 0x62: "♪", 0x72: "x", 0x6F: "↑", 0x70: "", 0x7F: "", 0x8D: "",   # 3E: a kind of item; the last three: gaps
             0x01: " ", 0x38: " ", 0x7A: " ", 0x75: "\u3000", 0x56: "—"}
WAIT, WAIT_ENDS = 0x195, 0x196


class DsTexts:
    def __init__(self, path):
        d = self.d = Path(path).read_bytes()
        if d[12:16] != b"YQUE": raise SystemExit(f"{path}: not the DS version (USA, En/Fr)")
        self.names_at, _, self.files_at, _ = struct.unpack_from("<4I", d, 0x40)
        self.files = {}
        self._folder(0xF000, "")
        self.chars = self._font("big", 'e') | CONTROLS
        self.small_chars = self._font("small") | {0x04: " ", 0x51: "", 0x52: ""}        # the last two: a heading's ends

    def _folder(self, number, path):
        start, first, _ = struct.unpack_from("<IHH", self.d, self.names_at + (number & 0xFFF) * 8)
        at = self.names_at + start
        while size := self.d[at]:
            name = path + self.d[at+1:at+1+(size & 127)].decode("latin1"); at += 1 + (size & 127)
            if size & 128: self._folder(struct.unpack_from("<H", self.d, at)[0], name + "/"); at += 2
            else: self.files[name] = first; first += 1

    def _font(self, folder, first=None):
        glyph_of = struct.unpack_from("<128H", self.read(f"msg/{folder}/msgcmn.fnt"), 12)
        return {g: chr(c) for c, g in reversed(list(enumerate(glyph_of))) if c > 0x20 and (g or chr(c) == first)}

    def read(self, name):
        a, b = struct.unpack_from("<II", self.d, self.files_at + self.files[name] * 8)
        return self.d[a:b]

    def lines(self, name, folder="big"):
        """The English texts of msg/<folder>/<name>.msg; every second one is the French."""
        b, chars = self.read(f"msg/{folder}/{name}.msg"), self.chars if folder == "big" else self.small_chars
        if b[4:8] != b"TEXT": raise SystemExit(f"{name}: not a text file of the DS version")
        count = struct.unpack_from("<H", b, 9)[0]
        places = struct.unpack_from(f"<{4*count}I", b, 16)      # for each text where the one before it ends, and where it begins
        return [self.text(b[places[i+1]:places[i+2]], chars) for i in range(0, 4 * count, 4)]

    def text(self, b, chars):
        out, wait = "", False
        for ch in b[:-1].decode("utf-8"):                         # the last one is the end of the text
            n = ord(ch)
            if n in (WAIT, WAIT_ENDS): wait = n == WAIT; out += "<WAIT>" if wait else "</WAIT>"
            else: out += chars.get(n, f"<?{n:x}>")
        return out
