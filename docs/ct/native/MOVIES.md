# The movies

The PlayStation version of 1999 has movies that the original does not. The native game plays them where that version does,
if the player has its disc. Without the disc it is whole without them.

Only the movies are taken from the disc, by `native/ct/tools/convert/movies.py`, sector for sector into files of their own
beside `game.dat`. The disc is the American one of Final Fantasy Chronicles (Rev 1). None of its files, and no picture from
them, is part of this repository.

| Movie (`movie/movie.h`) | On the disc | Beside game.dat | Frames | Time | What it shows |
|---|---|---|---|---|---|
| `MOVIE_OPENING` | `OP.STR` | `opening.str` | 2345 | 2:36 | the opening, up to the game's name |
| `MOVIE_ROBO` | `M1.STR` | `robo.str` | 335 | 0:22 | the dome in the future: the robot is found, Lucca takes up her tool |
| `MOVIE_REPTITES` | `M2.STR` | `reptites.str` | 545 | 0:36 | Reptites all round Crono; Ayla leaps in |
| `MOVIE_MASAMUNE` | `M3.STR` | `masamune.str` | 965 | 1:04 | Frog raises the Masamune, and the mountain splits |
| `MOVIE_MAGUS` | `M4.STR` | `magus.str` | 695 | 0:46 | Frog goes through the dark, flames light at his sides, Magus stands at the altar |
| `MOVIE_DACTYLS` | `M5.STR` | `dactyls.str` | 530 | 0:35 | the Dactyls come to the peak and carry all to the lair |
| `MOVIE_EPOCH` | `M6.STR` | `epoch.str` | 350 | 0:23 | the Epoch is boarded and takes off |
| `MOVIE_OCEAN_PALACE` | `M7.STR` | `ocean_palace.str` | 785 | 0:52 | Crono stands up against Lavos |
| `MOVIE_ENDING` | `ENOSP1.STR` | `ending.str` | 2390 | 2:39 | the wedding, what became of the others, the child in the wood |
| `MOVIE_ENDING_LAST` | `ENOSP2.STR` | `ending_last.str` | 470 | 0:31 | the year 1005: the kingdom's end, the sword taken |
| `MOVIE_ENDING_WRITTEN` | `ESP1.STR` | `ending_written.str` | 2390 | 2:39 | the wedding, with that version's staff in Japanese |
| `MOVIE_ENDING_LAST_WRITTEN` | `ESP2.STR` | `ending_last_written.str` | 470 | 0:31 | the year 1005, with what happens in Japanese |

The two of the end are on the disc with writing and without. A game in Japanese shows those with it, a game in English
those without. `ocean_palace.str` has a page of Japanese text in its pictures, on the American disc too.

## The form

All are alike: frames of 320 by 240, 15 a second, packed as the PlayStation's own decoder wants them (version 2), ten
sectors a frame at 150 sectors a second. The last of every eight sectors is sound: stereo, 37800 Hz, four bits a value. A
frame shows for four updates. The picture is on rows 30 to 207; those above and below it are black and are not drawn.

`movie_stream.c` reads a file on and tells frames from sound, `movie_frame.c` and `movie_sound.c` unpack them, and
`movie_smooth.c` takes the traces of the packing out. The disc's own data is what is played: nothing is converted
beforehand.

## Drawn larger

The picture is 320 by 178 dots. On all GPU renderers, **Pause → Cinematics** chooses how it is drawn, or
turns the movies off.
High uses a 160-channel model and Medium uses 96 channels. Original shows the decoded picture
without smoothing, neural enlargement, sharpening or grain. Off plays no movie, and the game goes on as it does without
the disc. Changes take effect when playback resumes; a movie that is turned off while it shows fades out as if skipped.
A net that the device cannot have is passed over.

**First launch with the movies installed.** The game tries High first, then Medium. It warms up on frame 60
of the opening and times frames 61 through 66, including unpacking, smoothing, inference and colour conversion.
One of the six may be late, because something else on the machine can hold up any frame. The others must take at most
50 ms, leaving a quarter of the 15 fps interval for other work. If neither passes,
the game selects Original. It saves the choice in `cinematic.sav` beside the settings. Removing just that
file repeats the test. A manual choice overrides the test and persists across launches.

Original is saved before the test begins, so a test that ends the game is not run again. On Vulkan, `compute/vulkan.c` first
gives the GPU a small part of one layer, then the whole layer, and does without a net when either is far too slow. A whole
frame can take a phone's GPU seconds. Nothing else is drawn meanwhile, and the system may take the GPU from the game. The
same is done when a net is chosen on the pause screen.

**Renderer support.** Linux and Android compile the compute shader to SPIR-V with
`glslangValidator`. Windows builds embed DXIL from `dxc` for Direct3D 12 and HLSL source for
Direct3D 11. The Windows runtime follows the active renderer, including the automatic Direct3D 11
fallback. Direct3D 11 uses `d3dcompiler_47.dll` and shader model 5.0. The build embeds the models
in the executable or Android native library. No training tools are needed to play.

**What the wide nets see.** Seven layers, of 160 or 96 channels, get 48 numbers for each dot: its brightness as it was
unpacked, the same smoothed, and its colour; the same four of the two frames before and the two after, each laid over this
frame along its motion; the picture that was drawn last, laid over it too; and how many frames that picture stands for. So
what the packing did to one frame alone is outvoted by the others, and an outline is drawn where it was drawn before.
Twenty-four numbers come out: the picture.

**Why a drawing that stands is still.** What is shown is the mean of the picture just drawn and the one before, each for as
many frames as it stands for, up to sixteen. Each quarter of a dot has its own count, so a mouth moves in a face that
stands. A count goes on only while two things are alike round the dot: the frame before and this one, to about 4 of 255
levels, and the picture drawn last and the one just drawn, to about 6. The second notices a drift too slow to show between
two frames. Where the picture changes the count starts again, so nothing trails. It starts again as well where neighbouring
pieces of the picture moved differently, because the picture before has a step there; the count fades in over a few dots beside such a place, so that no square
edge shows in an even sky.

`movie_motion.c` finds the motion, down to a quarter of a dot and up to 32 dots a frame. Where nothing in the other frame
is like a piece of this one, as behind a figure that moved on or after a cut, the frame's own numbers stand in for it. So
cuts need no table. A seek, another movie or another quality starts afresh. The two frames ahead come from what the stream
has read already, so sound and picture stay together.

On Apple devices a wide net runs on the Neural Engine (`movie_neural.m`, from iOS 16 and macOS 13), so the GPU is left to draw
the picture. Without one, or when it is too slow, it runs through Metal Performance Shaders Graph. On Vulkan and Direct3D it
runs through `compute/movie.hlsl`. When the GPU fails to draw a frame, that frame is shown as the disc has it.

**From the drawn picture to the window.** `shaders/movie.shade` makes it as large as the window along its edges, after the
first pass of AMD's FidelityFX Super Resolution 1.0, and sharpens it by 0.32. In a window narrower than 1280 dots it takes
the mean over all that a dot of the window covers, because reading only the nearest twelve made lines crawl there. The
animated grain is for the CPU path alone, so a held picture stays still.

### Teaching the wide nets

The scripts in `native/ct/tools/movies` do it, with MLX on a Mac. They write to `build/ct/movie-net/vsr`, which git
ignores, because it fills with pictures from the disc. They need `parts.json` (the scenes) and the large net's weights in
`build/ct/movie-net`. The game never trains.

In this order, from `native/ct/tools/movies`:

```bash
python3.14 stills.py frames
python3.14 stills.py draw 0     # and 1, 2 and 3
python3.14 stills.py taps
python3.14 train.py 96 runs/new 5000 runs/old/last.safetensors 2.5e-4 0.3
python3.14 judge.py lessons $PWD/../../../../build/ct/movie-net/vsr/runs/new/last.safetensors:96
python3.14 judge.py scenes $PWD/../../../../build/ct/movie-net/vsr/runs/new/last.safetensors:96
```

- **The scenes** are shared out whole: about a ninth of each movie's for choosing between nets, as many for the last test, and
  the rest for teaching. The two endings with writing show the plain ones' scenes and are left out.
- **The clean pictures** come from the large net, which draws a frame from four sides. It gets the mean of all the frames on
  which the drawing stands, so it does not copy one frame's packing, and its light and colour are held to the disc's.
- **A lesson** (`lessons.c`) moves clean pictures about for eight frames, over one another too, makes them small as the disc's
  are, packs them with the disc's own tables and unpacks and smooths them as the game does. So the right answer is known for
  every frame, and with it how the picture should change from one to the next.
- **Three lessons in ten are the disc's own frames** of drawings that stand. What is asked for is the clean picture of them all.
- **The net draws the eight frames one after the other**, each with its own last picture, as in the game. Counted are light,
  colour, their slopes, and, twice as much, how all of it changes between frames, up to four times as much along lines.
- **The start** was the net that drew one frame alone. It was made by `movie_sequence.py`, `movie_reference.py` and
  `movie_temporal.py` in `tools`, the last once more with `--contours`. They need `movie_temporal.c`, which commit 479a7c7
  still has.
- **What was run:** Medium's last run was 5000 steps from an earlier net of the same kind, High's 7500 from the start above. High
  took 45 minutes of teaching.

`train.py` goes on where it stopped when it is started again. Another program's fault can reset the GPU and end it.

**What did not work.** Without the counted mean, nets that see five frames drew every frame better and still drawings worse. A
net that was let decide how far the mean holds learnt to let go of it everywhere. A mean that went on across pieces that had
moved differently left steps along moving outlines.

### How well they draw

`judge.py scenes` draws 23 scenes of ten movies that were neither taught nor used for choosing. The numbers are levels of 255,
and lower is better but for sharpness. "Before" is the version of commit 479a7c7.

| | High before | High | Medium before | Medium |
|---|---:|---:|---:|---:|
| Wobble of dark lines that stand, far from movement | 0.457 | 0.219 | 0.455 | 0.212 |
| The same beside movement | 1.042 | 0.876 | 1.041 | 0.857 |
| Lines in a moving picture | 8.850 | 6.882 | 8.829 | 6.871 |
| In a window 3840 wide, far from movement | 0.474 | 0.295 | 0.469 | 0.278 |
| In a window 3840 wide, beside movement | 1.119 | 0.944 | 1.115 | 0.916 |
| Sharpness of lines (higher is better) | 25.802 | 26.879 | 25.644 | 26.960 |
| Steps at the borders of moved pieces, % over those between | 68.975 | 8.503 | 65.085 | 8.592 |
| How far a change is from the disc's | 3.288 | 2.181 | 3.267 | 2.261 |
| How far a drawing that stands is from the disc's | 1.594 | 0.990 | 1.573 | 1.007 |

`judge.py lessons` draws 60 made ones, whose right pictures are known. High is 2.447 levels off and Medium 2.392.

**High is no better than Medium.** The scores are level, and Medium's are a little ahead in most rows. High was taught for
7500 steps from the older large net. Medium had 5000 after several forerunners. More teaching may part them.

**Seen by eye**, in frames one after the other: faces, eyes, a talking mouth, a turning head, pans, a dissolve and flashes have
no trails and no double lines. Two things are left. A very thin line may break for a moment in a slow drift, and the fine
grain of a wall in torchlight moves a little more than before.

**Time for a frame**, on an M4 Pro with macOS 27, from unpacking to colour, over 120 frames of two movies. A frame shows for
66.7 ms. Other programs were busy, so these are from the quietest of four rounds. In the others single frames of the old
version and the new took over 100 ms.

| Metal | Before, median | Now, median | Now, 95 of 100 within |
|---|---:|---:|---:|
| High | 24.4 ms | 30.3 ms | 34.4 ms |
| Medium | 20.4 ms | 22.0 ms | 30.8 ms |

Through MoltenVK on the same Mac, Vulkan took 48.9 ms for High and 27.2 ms for Medium (medians of all twelve movies). High is so near the
limit of 50 ms there that the first launch may choose Medium.

**Where it has run.** The final nets played parts of all twelve movies on Metal, on Vulkan through MoltenVK, and on Direct3D 12
through Wine, all on that Mac, with the same measured results to within a ten-thousandth. Direct3D 11 is only compiled: Wine
offers no feature level 11 here. The game is built for macOS, iOS, Linux (x86-64 and arm64), Android (arm64 and x86-64) and
Windows. Only the macOS game was started. No phone, no Linux or Windows computer and no graphics card of another maker has
run it, so its speed there is not known.

## CPU playback in builds without a GPU renderer

**What the net has learnt.** It began as ArtCNN C4F16 DS, which draws clean lines, by way of the net that the Final Fantasy
VII port's films were taught with, and was then taught on these movies by the example of a net a hundred times as large
(Real-ESRGAN's realesr-general-x4v3), which cannot keep up in a game. That was done once, beforehand: neither the converter
nor the game does any of it. The large net shifts light and colour a little, so its examples were held to the disc's where
the picture is even. There are 19 tables of numbers, each for the scenes it draws best. They change at the cuts; where one
scene turns into another without a cut the two are mixed over ten frames. The frames with Japanese writing were taught too;
where there is none, the movies with writing use the tables of those without.

**How near it comes.** 330 frames were kept out of the teaching and drawn by the game's own code. All of them are nearer to
the large net's than evenly enlarged ones: 34.1 dB on the average against 27.4 for the brightness, 42.4 against 39.3 for the
colour. Over all 12,270 frames of the twelve movies a picture is never more than 1.5 of 255 shades lighter or darker than
the disc's.

**What it costs.** A frame is 20 ms of work on an M4 Pro, shared by two threads, of the 67 it shows. The game's own thread
spends about half a millisecond on a picture. When frames have to be waited for too long, ten more than not, the net rests,
and the GPU makes the first step too, a little softer. The net is then tried on a frame now and then that is not shown, and
comes back when three in a row were quick. With one core alone it is never used, nor in a window no wider than 640.

## Showing one

`Flow MoviePlay(Movie movie)` is all that the rest of the game calls. The picture that is there goes dark, a step a
frame, the sound is held, the movie plays, and then picture and sound are as they were. The A button, or a touch, skips
it: it fades out in half a second. The touch controls show the arrow that goes on with a dialogue meanwhile. The pause
screen stops a movie, and a quick save goes on in the middle of it.

It is over at once, in the same frame, when the movie's file is not there, when Cinematics is Off, and in the scenes that
the title runs by itself while nobody touches it (story byte 0x62 counts those), except for the opening.

## Where each belongs

Every movie comes just before the scene of the original that shows the same, and that scene plays after it as ever. The
places are given by the event script's number, the place, the object and its function, and the command in front of which
the call belongs, by its address in work RAM (`script_data` is $7F:2001) and its bytes. They are the same in both
languages.

| Movie | Script, place | Object, function | In front of | What is there |
|---|---|---|---|---|
| `MOVIE_OPENING` | $046, $1B1 | 0, 0 | $7F:2060 `FF 02` | the title scene, when it comes by itself; behind `EA 00` |
| `MOVIE_ROBO` | $15B, $0E2 | 8, 3 | $7F:2C68 `02 04 36` | the function's first command: all go to the robot, "Lucca: Let me get to work now, okay?" |
| `MOVIE_REPTITES` | $16C, $111 | 6, 4 | $7F:2528 `EB 20 00` | the function's first command: the music goes, Ayla comes |
| `MOVIE_MASAMUNE` | $025, $0A3 | 0, 0 | $7F:2438 `02 0A 38` | behind Frog's vow (`04 0A 37`): he raises the sword |
| `MOVIE_MAGUS` | $0FD, $0AC | 9, 1 | $7F:24E9 `87 01` | the function's first command: "Frog: Magus!!" |
| `MOVIE_DACTYLS` | $17E, $127 | 1, 1 | $7F:22D8 `5A 93` | all have mounted, the picture has gone (`F0 04`), and the flight over the world follows |
| `MOVIE_EPOCH` | $0A3, $0F3 | 16, 4 | $7F:278D `56 09 CD 00` | the picture is dark (`F0 01`); this way is gone on the first flight alone |
| `MOVIE_OCEAN_PALACE` | $0E3 to $0E6, $1A3 to $1A7 | 22, 3 | $7F:3116 `E3 00` | the function's first command: Crono steps out before Lavos |
| `MOVIE_ENDING`, then `MOVIE_ENDING_LAST` | none | scenes 10 and 14 | $7E:9314 (Japanese: $7E:92A4) `FD` | the ending flight's own script, where it stands still for good behind the staff roll |

What the record says for certain is what each scene shows, and so which movie belongs to it. The very frame at which the
PlayStation version changes to a movie is in its program, not in the record. For most the scene has one place that fits.
For three it has more than one: `MOVIE_ROBO` could also come as the dome is entered for the first time, `MOVIE_MAGUS` as
his dark hall is, and `MOVIE_ENDING_LAST` by itself elsewhere behind the end.


## Testing the quality setting

From `native/ct`, run the simulated timing and preference checks without a GPU.

```sh
cc -DCT_MOVIE_GPU -Isrc -I../../../nativeshvc/include tests/movie_quality.c src/movie/movie_quality.c -o build/test-quality
build/test-quality
```
