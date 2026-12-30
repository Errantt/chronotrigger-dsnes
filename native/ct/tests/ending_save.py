#!/usr/bin/env python3
"""ending_save.py: every way out of the save screen behind an ending, and that the game can be saved after each.

    ending_save.py PROGRAM RESOURCES SAVED_GAME

PROGRAM is the game with the DS version's places, RESOURCES the folder with its game.dat and shaders, and SAVED_GAME one of its
saved games, of which only copies are used. Place 1 gets that game on the world map, with 111 G, and place 2 the same one at the
last picture of an ending, with 222 G; place 3 is empty. Each case plays both without a window, by keys, and then looks at what
the files hold. A saving that was heard of has to be there, and is of the game that was played.
"""
import concurrent.futures
import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

HEAD, GAME = 12, 2352                                       # a saved game's file (menu/save_files.c), of version 2
MONEY, TIMES_SAVED, ARRIVALS, STORY = 1416, 1358, (1458, 1464, 1470), 1532     # in Game (system/game.h)
VORTEXES = STORY + 0x1FB
QUICK_PROGRAM = 16 + GAME                                   # a quick save's print of the build (system/quick_save.c)
KEYS = dict(X=0x58, Z=0x5A, S=0x53, U=0x26, D=0x28, R=0x27, E=0x1B)


def summed(data):
    value = 2166136261
    for byte in data: value = (value ^ byte) * 16777619 & 0xFFFFFFFF
    return value


def make(source, path, place, x, y, money, times):
    game = bytearray(source.read_bytes()[HEAD:])
    if len(game) != GAME: raise SystemExit(f"{source} is not a saved game of this version")
    struct.pack_into("<I", game, MONEY, money)
    struct.pack_into("<H", game, TIMES_SAVED, times)
    for at in ARRIVALS: struct.pack_into("<H3B", game, at, place, x, y, 0)
    game[VORTEXES] = 1                                      # so the scene in which they appear does not come first
    path.write_bytes(struct.pack("<3I", 2, GAME, summed(game)) + game)


def held(path):
    """What a place holds: the money, how often it was saved, and the vortexes that are open."""
    if not path.is_file(): return None
    data = path.read_bytes()
    if len(data) != HEAD + GAME or struct.unpack_from("<I", data, 8)[0] != summed(data[HEAD:]): return "damaged"
    game = data[HEAD:]
    return struct.unpack_from("<I", game, MONEY)[0], struct.unpack_from("<H", game, TIMES_SAVED)[0], game[VORTEXES]


class Keys:
    """Keys one after another, each with the frames to wait after it."""
    def __init__(self): self.at, self.lines = 150, ["0"]

    def press(self, keys, wait=40):
        for key in keys:
            self.lines += [f"{self.at} key={KEYS[key]:X}", f"{self.at + 5}"]
            self.at += wait
        return self

    def wait(self, frames):
        self.at += frames
        return self

    # The hand is on the place that was used last.
    def load(self, keys=""): return self.press("XX" + keys + "X").wait(200)
    def ending(self): return self.load("D").wait(600).press("X").wait(100)              # and on to its save screen
    def title(self): return self.press("EUXX").wait(200)
    def quick_save(self): return self.press("EDX").wait(60)
    def quick_load(self): return self.press("EDDXX").wait(200)
    def save(self, keys): return self.press("S", 80).press("RRRRR", 15).press("X" + keys).wait(60)


FIRST, ENDING = (111, 10, 1), (222, 20, 1)
SAVED, NOTED = (111, 11, 1), (222, 21, 0x45)                # the first game saved once more, and the finished one noted
OVER, EMPTY = "DXX", "DDX"                                  # in place 2 over the old game, and in place 3


def other_build(folder):
    """The quick save is another build's: its place is loaded, not its state."""
    path = folder / "quick.sav"
    data = bytearray(path.read_bytes())
    data[QUICK_PROGRAM] ^= 0xFF
    path.write_bytes(data)


def blocked(folder):
    (folder / "game3.sav").mkdir()                          # nothing can be written there


# What is done before, and the keys of each run, then what the three places have to hold.
CASES = {
    "nothing is noted": ([Keys().ending()], (FIRST, ENDING, None)),
    "it is noted": ([Keys().ending().press("XX").wait(200)], (FIRST, NOTED, None)),
    "noted, then another game": ([Keys().ending().press("XX").wait(300).load("U").save(OVER)], (FIRST, SAVED, None)),
    "closed": ([Keys().ending().press("Z").wait(300).load().save(OVER)], (FIRST, SAVED, None)),
    "to the title": ([Keys().ending().title().load().save(OVER)], (FIRST, SAVED, None)),
    "to the title from the question": ([Keys().ending().press("X").title().load().save(OVER)], (FIRST, SAVED, None)),
    "to the title, an empty place": ([Keys().ending().title().load().save(EMPTY)], (FIRST, ENDING, SAVED)),
    "to the title, a new game": ([Keys().ending().title().press("XXUX").wait(300).title().load().save(OVER)],
                                 (FIRST, SAVED, None)),
    "to the title, the ending again": ([Keys().ending().title().ending().press("XX").wait(200)], (FIRST, NOTED, None)),
    "a quick save": ([Keys().load().quick_save().title().ending().quick_load().save(OVER)], (FIRST, SAVED, None)),
    "another build's quick save": ([Keys().load().quick_save(), other_build, Keys().ending().quick_load().save(OVER)],
                                   (FIRST, SAVED, None)),
    "started anew": ([Keys().ending(), Keys().load().save(OVER)], (FIRST, SAVED, None)),
    "started anew, back by a quick save": ([Keys().ending().quick_save(), Keys().load().quick_load().press("XX").wait(200)],
                                           (FIRST, NOTED, None)),
    "back by a quick save, to the title": ([Keys().ending().quick_save(), Keys().load().quick_load().title().load().save(OVER)],
                                           (FIRST, SAVED, None)),
    "a place that cannot be written": ([blocked, Keys().ending().title().load().save(EMPTY + "XUXX")], (FIRST, SAVED, None)),
}


def run(name, program, resources, source):
    steps, wanted = CASES[name]
    with tempfile.TemporaryDirectory() as top:
        folder = Path(top) / "save"
        folder.mkdir()
        make(source, folder / "game1.sav", 496, 61, 32, *FIRST[:2])
        make(source, folder / "game2.sav", 88, 8, 8, *ENDING[:2])
        environment = dict(os.environ, PORT_SAVEDIR=str(folder), PORT_RESDIR=str(resources), CT_HOMEDIR=top, RR_STEADY="1",
                           PORT_NOACTIVATE="1")
        for step in steps:
            if not isinstance(step, Keys):
                step(folder)
                continue
            keys = Path(top) / "keys.txt"
            keys.write_text("\n".join(step.lines) + "\n")
            done = subprocess.run([str(program), "--headless", "--updates", str(step.at), "--input", str(keys)], env=environment,
                                  cwd=top, capture_output=True, text=True, timeout=300)
            if done.returncode: return name, f"the program ended with {done.returncode}: {done.stderr[-200:]}"
        found = tuple(held(folder / f"game{n}.sav") for n in (1, 2, 3))
    return name, None if found == wanted else f"the places hold {found}, and not {wanted}"


def main(arguments):
    if len(arguments) != 3: raise SystemExit(__doc__)
    program, resources, source = (Path(a).resolve() for a in arguments)
    failed = 0
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        for name, wrong in pool.map(lambda name: run(name, program, resources, source), CASES):
            failed += wrong is not None
            print(f"{name}: {wrong or 'as it should be'}", flush=True)
    raise SystemExit(f"{failed} of {len(CASES)} are wrong" if failed else 0)


if __name__ == "__main__": main(sys.argv[1:])
