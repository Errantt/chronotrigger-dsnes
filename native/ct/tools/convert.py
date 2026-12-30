#!/usr/bin/env python3
"""convert.py: makes assets/game.dat, the game's data, from the player's own American cartridge.

    python3 native/ct/tools/convert.py      (from the repository's root)

Each part's tables are described in convert/<part>.py by a function
build(rom, pack): it reads the cartridge through `rom` (convert/cartridge.py)
and adds sections to `pack` (convert/pack.py). The cartridge's places are
written there and nowhere else. Data the game would unpack is unpacked here.
The parts are those of src/data/parts.h.

The Japanese cartridge is not asked for, and the game is in English only. What the parts would read of it is still here, as the
original project has it.

With the disc of the PlayStation version its movies are put beside game.dat
(convert/movies.py). With the cartridge of the DS version the restored script is
in it as a third language (convert/restored, docs/ct/native/RESTORED.md).
"""
import concurrent.futures
import importlib
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

from convert import movies
from convert.cartridge import Cartridge
from convert.pack import SHARED, SHARED_JAPANESE, Pack, write
from convert.restored import build as restored
from convert.restored import ds

ALONE = 'field_sides'


def parts():
    with open(os.path.join(os.path.dirname(HERE), 'src', 'data', 'parts.h')) as f:
        return re.findall(r'^(?:SOUND_)?PART\((\w+)\)$', f.read(), re.M)


def convert(version, of):
    """The sections of some parts, by part, and what they say that the versions share."""
    rom, pack, made = Cartridge(version), Pack(), {}
    for part in of:
        before = len(pack.sections)
        importlib.import_module('convert.' + part).build(rom, pack)
        made[part] = len(pack.sections) - before
    sections = iter(pack.sections)
    return {part: [next(sections) for _ in range(count)] for part, count in made.items()}, SHARED, SHARED_JAPANESE


def american():
    """The scenery beside the places takes longest and needs no other part, nor another it: it is made meanwhile."""
    names = parts()
    rest = [part for part in names if part != ALONE]
    with concurrent.futures.ProcessPoolExecutor(2) as pool:
        made = {}
        for job in [pool.submit(convert, 'us', of) for of in ([ALONE], rest)]:
            sections, shared, shared_japanese = job.result()
            made.update(sections)
            SHARED.update(shared)
            SHARED_JAPANESE.update(shared_japanese)
    pack = Pack()
    pack.sections = [section for part in names for section in made[part]]
    pack.names = {section[0] for section in pack.sections}
    return pack


def main(argv):
    if argv:
        sys.exit(__doc__)
    out = os.path.join(os.path.dirname(HERE), 'assets', 'game.dat')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    english = american()
    script = restored.build(english) if ds.there() else None
    sections = write(out, english, Pack(), script)
    print('%s: %d sections, %d bytes' % (out, sections, os.path.getsize(out)))
    print('with the restored script' if script else 'without the restored script: %s is not there' % ds.PATH)
    if movies.take(os.path.dirname(out)):
        print('with the movies')


if __name__ == '__main__':
    main(sys.argv[1:])
