# Chrono Trigger: Modern Script

The SNES version of Chrono Trigger, running natively on PC, with the newer English translation from the DS.

This is a work in progress unofficial variant of [jeff-strutb/chronotrigger](https://github.com/jeff-strutb/chronotrigger). It isn't affiliated with or endorsed
by that project or by Square Enix, and it contains no game files. You need your own copies of the games.
It's based on version 1.3 of the original.

## Thank you

None of this would exist without Jeffrey Wilbur's work. Jeffrey decompiled the whole game, built a native port on top of it, and wrote the engine it
runs on. Everything that makes this a great way to play Chrono Trigger comes from there. All I did was change the words and make room for them.

If you want the game as it was in 1995, go play [the original project](https://github.com/jeff-strutb/chronotrigger). Preserving the original release is that project's goal, and it does a stellar job. **If something breaks here, please report it here and not there.**

## Why?

Put simply: I wanted to play the game this way. Above all else, this is a **personal project for my own use** shared in case it's useful to anyone else.

The original project now has a Restored script, which is a fuller take on the 1995 translation. This one uses the full, official DS translation instead.

The SNES script is the version I grew up with and the one I reach to for most playthroughs...but the official modern translation is a take on the game I also enjoy. As good as the DS version is, the SNES graphics and menus are just what I see in my head when I think "Chrono Trigger" and the changes there were always a little pointy for me. I had been researching ways to make something like this happen for a little while. When I saw Jeff's project, I had to jump on it. The result isn't perfect, but as far as I know, this is the only way to play Chrono Trigger in this very specific way I had wanted to try. 

## What's changed

- **The dialogue.** All of it is the newer script, re-wrapped to fit the SNES text box. Pickups, chests and other notices are centered, like on the DS.
- **The names.** Every item, tech and enemy has its full official name, on every screen.
- **Everything else you read.** Places, descriptions, battle messages, chapter titles and most of the menus.
- **The menu font.** More on that below.
- **CRT Output.** An option for playing on a real CRT. More on that below too.

The SNES version is the north star. I tried to stick to two rules: 
- All words should come from an official release
- Everything should look like the SNES game unless there was no way around it.

### The font

SNES menu letters are all the same width, and the item list only has room for 10 of them. The newer names go up to 17. Shortening them would
have defeated the point a bit and gone against the rule about everything coming from an official source. Making the font narrower was the best compromise I could come up with.

Wherever an original letter still fit, it's the original letter, dot for dot. That covers most of the capitals. The other 34 characters,
mostly lowercase letters and numbers, were redrawn by hand to match the originals as closely as possible: the same stroke width, and the sam black and grey shadow. The hope is that you don't notice. If you do, the secondary goal is that it blends into the vanilla game well enough not to bother you.

### CRT Output

This is for playing on a real CRT TV or monitor, from a computer set to **256x224**, the resolution of the SNES picture. Every line of the game gets
its own line on the screen, so nothing is unevenly scaled. It's in the pause screen and it's off by default.

- **It only shows up when the screen or window is 224 to 300 lines high.** On anything taller it isn't in the menu and does nothing, even if you
  turned it on before, because it would stretch the picture on a normal flat screen.
- That also means it isn't there for a CRT running at 480 lines.
- If you want a flat screen to look like a CRT, that's the original project's "Cathode Ray" option, under Filter. A lot of effort has been put into that feature and it looks excellent.
- 256x240 works just as well, with a few black lines above and below. So should 512, 1280 or 2560 wide at 240 lines. At other widths, like 320
  or 640, the shape is right but some columns come out wider than others.

I've tried it at 256x224 on a Sony KV-27V42 from a Batocera PC. Other setups are untested.

## Compromises

Some things had to give:

- The windows on the equipment and shop screens are divided in a slightly different place, so the long names fit.
- A few long battle messages use a two-line box instead of one.
- Six item descriptions use the DS version's own shorter wording, because the full one doesn't fit. The Race Recorder keeps its SNES
  description, because the DS one is too long and has no short version.
- Attack and combo are still "Att." and "Comb" in battle, like on the SNES. The full words didn't fit.
- "STR." and "ACC." are my own abbreviations. No official version has short ones.
- Crono's magic is called "Light" in this translation, so his badge on the equipment screen was remade to fit that. No official version has
  that badge, so the letters were redrawn based on the original "Lightning" badge. I did my best to match its proportions and the relationship between the
  shading on the letters and the background.
- A few small labels are still the SNES ones, because the DS version has no match, the match didn't fit, or the SNES label already did the job:
  - Didn't fit: "Erase old save?" and "Can't do that!".
  - No real match: "Stereo", "Save Skill/Item Cursor?", "Battle Gauge Speed" and "Who'll you replace?".
  - Already did the job: the button names in the control settings ("Confirm", "Cancel", "Menu", "Dash", "Map", "Warp"), "Standard", "Use/Move",
    and the short stat names ("SPD.", "EV.", "MAG.", "STAM.", "NEXT").

The full list is in [official-script/README.md](official-script/README.md).

**Known issues:** nobody has played this from start to finish yet (I'm playing it myself now, but I'm still early on), so expect the odd strange line break. Some of the formatting is still being massaged. Some lines about controls
come out garbled if you use touch controls.

If you run into an issue or something looks odd, feel free to open an issue with a screenshot and perhaps a save. I'll take a look and see what we can do!

## What's next?

- Polish based on my own play and feedback from others. Some choices had to be made here, and while I tried to consider things as best I could some were made broadly. There may be and probably are better solutions in certain spots.
- The DS version also added new areas and an extra ending. I'd love to see those running with the SNES game someday. I've looked into it
  and it seems possible, but nothing is built yet, so no promises.

## Download

The downloads for Windows and Linux (with instructions for Batocera) are on the [releases page](https://github.com/Errantt/chronotrigger-modernscript/releases).
They have no game data in them. The first start asks for your own copies of the games below and makes the data from them.
**The Linux download is untested so far.** If you try it, please tell me how it goes.

Your saves are kept apart from the original project's. This is an early version, so please **keep a copy of your saves folder** anyway.

## What you need

There are no ROMs, script text or game data in here. You need your own copies of:

| | |
|---|---|
| Chrono Trigger (USA), SNES ROM | needed |
| Chrono Trigger (Japan), Super Famicom ROM | needed: one program has both languages |
| Chrono Trigger DS (USA) (En,Fr) ROM | needed: it has the script |
| *Final Fantasy Chronicles* (USA) (Rev 1), PlayStation disc image (`.bin`) | optional: it adds the PlayStation cutscenes, and the game is complete without them |

Perhaps we find a way to use the Steam release as well and complete the Chrono Trigger Tower Of Power. 
Never share a `game.dat` you made: it holds the games' data.

## Building it (Windows)

You only need this if you want to build it yourself. You need Git, Python 3, CMake, Ninja, a MinGW-w64 GCC, and Microsoft's shader compiler `dxc.exe` (it comes with the
Windows SDK). Run this in Git Bash.

```bash
# the engine, in the version this was built with
git clone https://github.com/jeff-strutb/nativeshvc.git
git -C nativeshvc checkout a5c4d56

# from here on in this repository's folder, beside nativeshvc
# 1. the port's data, from the two ROMs in references/ (names and checksums: docs/ct/native/BUILD.md)
#    for the cutscenes, put the PlayStation disc image there too
python native/ct/tools/convert.py

# 2. the DS version's script put into it
python -I official-script/tools/patch_script.py "<the .nds file>" native/ct/assets/game.dat official.dat

# 3. the program
cmake -S native/ct -B build/windows -G Ninja -DCMAKE_BUILD_TYPE=Release -DNSHVC_ROOT="$PWD/../nativeshvc" \
      -DNSHVC_HOST=windows -DNSHVC_RENDER=d3d12 -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc
cmake --build build/windows          # ends with an error at the shaders, after ct.exe is made: the next line makes them
DXC="<path to dxc.exe>" python ../nativeshvc/tools/nshvc-shaders native/ct/shaders build/windows/shaders d3d12

# 4. the data put beside it
cp official.dat build/windows/game.dat
cp native/ct/assets/*.str build/windows/          # the cutscenes, if you have the PlayStation disc
```

On Linux the engine's part is the same, with `linux` and `vulkan` in place of `windows` and `d3d12`, and Clang as the compiler
([docs/ct/native/BUILD.md](docs/ct/native/BUILD.md)). I play it on Batocera 43.

Leave the DS ROM out of `references/`: the port would make its own restored script of it as well, and start in that.
Then start `build/windows/ct.exe`. How the script is converted, and what is not official in it, is in
[official-script/README.md](official-script/README.md).

## Credits

- **Jeffrey Wilbur**: the decompilation, the port and the [nativeshvc](https://github.com/jeff-strutb/nativeshvc) engine. The port's own README is
  [README.upstream.md](README.upstream.md).
- **y86**: fixes in the port.
- **Claude**: wrote most of the code here with my direction.
- **Headman's Scythe**: for being one of the longest names in the game, and testing every single menu.
- *Chrono Trigger*, its code, art, music and text belong to Square Enix and its other rights holders.

## Licence

As in the port: no claim is made to the game or to the code reconstructed from it, and nobody here can license those. What is new in this
repository is dedicated to the public domain under [CC0 1.0](LICENSE). The engine is not in here. It is under the AGPL-3.0, so whoever passes on
a built program also has to offer the complete source of it.
