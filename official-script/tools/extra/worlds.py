"""The DS version's ways from the worlds to its own places: the vortexes and the ways to the Lost Sanctum, with the scenes in
which they first appear. The worlds' scripts are the SNES game's, with the DS version's additions put in where they are there."""
import struct
from convert import world_script
from extra.places import PLACES

STEP, EXIT, RECORD, PART, PICTURE, PICTURE_STEP = "<BBHii", "<4BH4B", "<22B3H", "<bb??H", "<HH", "<BBHH"
STORED, UNPACKED, LAST = 0x0400, 0x7F, 0x52
NAMES = (91, 92)
IN_DS_DEPTH, MAP_DEPTH = 0x80, 0xA0     # the vortex would lie behind the ground otherwise
OLD_ROUTINES = 0x6400                   # from here on the DS version's routines are this much nearer to the front
NEARER = 0xAC
# its pictures of the vortex, and the ones they are here: behind the era map's; tiles behind the long names' (world_map.h)
VORTEX_PICTURES, FIRST_PICTURE, VORTEX_TILES, FRAMES = (0xA6, 0xA7), 169, 768, 6
SIGN_BELOW = (0x08, 0x00, 0xA8, 0x00), (0x08, 0x00, 0xC0, 0x00)     # its screen is lower
# world: the flag's bit, the step of the world's own script before which they come, where the DS version asks for the flags,
# the scene that shows the way for the first time, the way itself, and where the world's own script goes on
WAYS = {0: (0x01, 7, 0x0477, 0x0480, 0x0416), 1: (0x02, 12, 0x048C, 0x0491, 0x042E), 2: (0x04, 11, 0x044E, 0x0458, 0x0487),
        3: (0x08, 12, 0x0455, 0x045A, 0x042B), 6: (0x40, 15, 0x0465, 0x0473, 0x04A2)}
SCENE_FLAGS, WAY_FLAGS = 10, 11         # of the worlds' bytes of the story
MAPS = 0, 3, 6                          # the maps with the ground for them; it changed others for other reasons


class Script(world_script.Script):
    """One of the DS version's: a place has a byte of its own for the way the party looks."""

    def convert(self, ahead, at):
        name, data, _ = ahead[0]
        if name == "OpenMap":
            place = data[1] | data[2] << 8
            if place >= PLACES: raise SystemExit("a world's script leads to a place that is not there")
            return [self.step("OPEN_MAP", data[3] >> 1, place, data[4], data[5])], 1
        return super().convert(ahead, at)


def command_sizes():
    """The commands' forms as the DS version has them."""
    commands = [list(c) for c in world_script.COMMANDS]
    for c in commands:
        if c[0] == "OpenMap": c[1] = "6"
    return commands


class Worlds:
    def __init__(self, game, program):
        self.game, self.program, self.number = game, program, world_script.enums()

    def rows(self, name, form, lang=0): return [list(r) for r in struct.iter_unpack(form, self.game.data(name, lang))]
    def put(self, name, form, rows, lang=0): self.game.change(name, b"".join(struct.pack(form, *r) for r in rows), lang)

    def add(self, texts):
        own = world_script.COMMANDS
        world_script.COMMANDS = command_sizes()
        try: self.scripts()
        finally: world_script.COMMANDS = own
        self.exits(); self.maps(); self.vortex()
        words = texts.read("w_map")
        texts.put("world_place_names", {n: words[n] for n in NAMES}, 128)

    def scripts(self):
        steps, first = self.rows("world_steps", STEP), struct.unpack("<8H", self.game.data("world_first_steps", 0))
        number, count = self.number, len(steps)
        for world, (bit, before, scene, way, back) in WAYS.items():
            stored = self.program.unpacked(f"WorldMap/Event_{world:04}.dat")
            begin = first[world] + before
            def get(at):
                data = bytearray(stored[at - STORED:at - STORED + 10])
                if at == back: return bytes([LAST])
                if world_script.COMMANDS[data[0]][0] in ("Run", "StartObject"):
                    routine = data[1] | data[2] << 8
                    if routine >= OLD_ROUTINES - NEARER: data[1:3] = (routine + NEARER).to_bytes(2, "little")
                if world_script.COMMANDS[data[0]][0] == "SetPlace" and tuple(data[1:5]) == SIGN_BELOW[0]: data[1:5] = bytes(SIGN_BELOW[1])
                if world_script.COMMANDS[data[0]][0] == "SetPicture" and data[1] in VORTEX_PICTURES:
                    data[1] = FIRST_PICTURE + VORTEX_PICTURES.index(data[1])
                if world_script.COMMANDS[data[0]][0] == "Depth" and data[1] == IN_DS_DEPTH: data[1] = MAP_DEPTH
                return bytes(data)
            script = Script(get, UNPACKED, number, world); script.copies = []
            script.follow(scene); script.follow(way)
            made, begins = script.steps(), {}
            if script.copies: raise SystemExit("a new script copies tiles")
            # in place of the world's own step: one that leads to the new ones, which end with it
            old = steps[begin]; asks = len(steps); steps[begin] = script.step("GO_TO", 0, asks)
            at = asks + 4
            for place, some in made: begins[place] = at; at += len(some)
            begins[back] = asks + 2
            flags = number["VALUE_EVENT_FLAGS"]
            steps += [script.step("IF_BITS", flags + SCENE_FLAGS, begins[scene], bit), script.step("IF_BITS", flags + WAY_FLAGS, begins[way], bit),
                      old, script.step("GO_TO", 0, begin + 1)]
            for _, some in made:
                for s in some:
                    if isinstance(s[2], tuple): s[2] = begins[s[2][1]]
                    steps.append(s)
        self.put("world_steps", STEP, steps)
        print("steps of the worlds' scripts:", len(steps) - count, "new")

    def exits(self):
        records, old, new = self.rows("world_records", RECORD), self.rows("world_exits", EXIT), []
        for world, record in enumerate(records):
            some = old[record[22]:record[22] + record[19]]
            data = self.program.unpacked(f"WorldMap/EventTable_{world:04}.dat")
            if data[0] < len(some): raise SystemExit("a world has fewer exits in the DS version")
            for n in range(len(some), data[0]):
                x, y, name, low, high, way, to_x, to_y = data[1 + 8 * n:9 + 8 * n]
                some.append([x >> 7, x & 0x7F, y, name, low | high << 8, way >> 1, to_x, to_y, 0])
            record[22], record[19] = len(new), len(some); new += some
        self.put("world_records", RECORD, records); self.put("world_exits", EXIT, new)

    def maps(self):
        size = 12288; data = bytearray(self.game.data("world_maps", 0)); plain = b""
        for n in MAPS:
            wanted = self.program.unpacked(f"WorldMap/Map_{n:04}.dat")
            changed = [(at // 6144, at % 96, at % 6144 // 96) for at in range(size) if data[size * n + at] != wanted[at]]
            print("  ground changed on the map", n, changed)
            if len(changed) > 4: raise SystemExit("a world's map is not as expected")
            plain += b"".join(struct.pack("<6B", n, layer, x, y, data[size * n + 6144 * layer + 96 * y + x], 0) for layer, x, y in changed)
            data[size * n:size * (n + 1)] = wanted[:size]
        self.game.change("world_maps", data, 0)
        self.game.sections.append([0, "world_plain_tiles", 6, len(plain) // 6, plain])    # the ground without those ways

    def vortex(self):
        data = self.program.unpacked("WorldMap/WorldObj_0007.NCGR")
        at = data.index(b"RAHC") + 8
        size, offset = struct.unpack_from("<II", data, at + 16)
        dots = bytes(v for b in data[at + offset:at + offset + size] for v in (b & 15, b >> 4))
        tiles = bytearray(64 * 32)
        for frame in range(FRAMES):
            for part in range(4):       # a sprite's four tiles lie one behind the other there
                to = 2 * frame + part % 2 + 16 * (part // 2)
                tiles[64 * to:64 * to + 64] = dots[64 * (96 + 4 * frame + part):][:64]
        blocks = self.game.blocks("world_sprite_blocks")
        for lang in self.game.languages(): self.game.change_blocks("world_sprite_blocks", self.game.blocks("world_sprite_blocks", lang) + [bytes(tiles)], lang)
        table = self.program.file("PS_BIN/shapeSeqTbl.bin")
        steps = self.rows("world_picture_steps", PICTURE_STEP); first = list(struct.unpack("<169H", self.game.data("world_picture_scripts", 0)))
        pictures = len(self.game.data("world_pictures")) // 4
        for number in VORTEX_PICTURES:
            at, = struct.unpack_from("<H", table, 2 * number); at -= 0xE000; begin = len(steps); first.append(begin)
            while table[at] == 4:
                shape = struct.unpack_from("<H", table, at + 1)[0] - 0xE000
                count, x, y, cell = struct.unpack_from("<BbbH", table, shape)
                frame = ((cell & 0x1FF) - 0x1E0) // 2
                if count != 1 or not 0 <= frame < FRAMES or (x, y) != (0, -8): raise SystemExit(f"a picture of the vortex is not as expected: {count} {x} {y} {cell:x}")
                steps.append([self.number["PICTURE_SHOW"], 0, pictures + frame, table[at + 3]]); at += 4
            steps.append([self.number["PICTURE_GO_TO"], 0, begin, 0])
        self.put("world_picture_steps", PICTURE_STEP, steps); self.game.change("world_picture_scripts", struct.pack(f"<{len(first)}H", *first), 0)
        for lang in self.game.languages():
            parts, shown = self.rows("world_parts", PART, lang), self.rows("world_pictures", PICTURE, lang)
            for frame in range(FRAMES): shown.append([len(parts), 1]); parts.append([0, -8, False, False, VORTEX_TILES + 2 * frame])
            self.put("world_parts", PART, parts, lang); self.put("world_pictures", PICTURE, shown, lang)
