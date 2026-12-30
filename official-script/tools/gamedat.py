"""Read and rewrite the port's game.dat (format 2). The file's form is the port's tools/convert/pack.py."""
import struct
from pathlib import Path

NAME, ALIGN, FORMAT = 40, 16, 2
BOTH, ENGLISH, JAPANESE = 0, 1, 2


class GameDat:
    def __init__(self, path):
        b = Path(path).read_bytes()
        magic, fmt, none, n, size = struct.unpack_from("<8s4I", b)
        if magic.rstrip(b"\0") != b"CTDATA" or fmt != FORMAT or size != len(b):
            raise SystemExit(f"{path}: not a game.dat of format {FORMAT}; this tool does not know it")
        self.none, self.sections = none, []
        for i in range(n):
            name, lang, el, count, at, size = struct.unpack_from(f"<{NAME}s5I", b, 24 + i * (NAME + 20))
            self.sections.append([lang, name.rstrip(b"\0").decode(), el, count, b[at:at + size]])

    def languages(self):
        """Those that have sections of their own: a game.dat made without the Japanese cartridge has English alone."""
        return (ENGLISH, JAPANESE) if any(s[0] == JAPANESE for s in self.sections) else (ENGLISH,)

    def _find(self, name, lang):
        for s in self.sections:
            if s[1] == name and s[0] in (BOTH, lang): return s
        raise KeyError(name)

    def data(self, name, lang=ENGLISH): return self._find(name, lang)[4]

    def change(self, name, data, lang=ENGLISH):
        s = self._find(name, lang)
        if s[0] != lang and len(self.languages()) == 2:         # shared by both languages: from here on each has its own
            self.sections.append([JAPANESE + ENGLISH - lang] + s[1:])
            s[0] = lang
        s[3], s[4] = len(data) // s[2], bytes(data)

    def blocks(self, name, lang=ENGLISH):
        d = self.data(name + ".starts", lang); st = struct.unpack(f"<{len(d)//4}I", d); b = self.data(name, lang)
        return [b[a:e] for a, e in zip(st, st[1:])]

    def change_blocks(self, name, blocks, lang=ENGLISH):
        st = [0]
        for b in blocks: st.append(st[-1] + len(b))
        self.change(name + ".starts", struct.pack(f"<{len(st)}I", *st), lang)
        self.change(name, b"".join(blocks), lang)

    def add_blocks(self, name, blocks, lang=ENGLISH):
        """New sections, or the same ones changed."""
        if not any(s[0] == lang and s[1] == name for s in self.sections):
            self.sections += [[lang, name + ".starts", 4, 0, b""], [lang, name, 1, 0, b""]]
        self.change_blocks(name, blocks, lang)

    def to_bytes(self):
        first = (24 + (NAME + 20) * len(self.sections) + ALIGN - 1) // ALIGN * ALIGN
        table, body, at = [], [], first
        for lang, name, el, count, data in self.sections:
            table.append(struct.pack(f"<{NAME}s5I", name.encode(), lang, el, count, at, len(data)))
            body.append(data + bytes(-len(data) % ALIGN)); at += len(body[-1])
        head = struct.pack("<8s4I", b"CTDATA", FORMAT, self.none, len(self.sections), at)
        return (head + b"".join(table)).ljust(first, b"\0") + b"".join(body)
