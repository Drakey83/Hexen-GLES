# Hexen GLES

[![Downloads](https://img.shields.io/github/downloads/Drakey83/Hexen-GLES/total)](https://drakey83.github.io/Hexen-GLES/)

![Title page](docs/title.png)

Hexen in 3D for the Dell Axim X50v and X51v (Windows Mobile 5).

A spiritual successor to the Pocket PC GLES ports of Kokak (Michaël Ryssen): DoomGLES and HereticGLES. He released a Hexen
port for Android only; this project brings Hexen to Windows Mobile 5 devices with a 2700G graphics chip (Dell Axim X50v and
X51v), drawn the way his ports were: prepared levels, compressed textures, sky boxes, sprite pages, glows, moving lights and 3D models.
It is not his release and he has not taken part in it.

**Tested on an Axim X51v.** The X50v has the same 3D chip and should work too, but it has not been tried yet. It needs the Windows Mobile 5 upgrade: the game does not start on Windows Mobile 2003.

**The download has the game program, the 3D models and a setup program for your PC. It does not include Hexen itself, neither the free demo nor the full game.** You add the game file, `hexen.wad`, yourself; the setup then adds the music, skies, textures and prepared levels.

The 3D models come from XARP, the Hexen model pack for the Doomsday engine, and belong to [the people who made them](#the-3d-models).

## Screenshots
| | |
|---|---|
| ![Main menu](docs/menu.png) | ![Choosing a class](docs/class.png) |
| ![An Ettin as a 3D model](docs/ettin.png) | ![A Centaur as a 3D model](docs/centaur.png) |
| ![A Chaos Serpent as a 3D model](docs/serpent.png) | ![A hall lit by torches](docs/hall.png) |

These show the game as it is after the setup, with 3D models, prepared levels, skies and textures.

Monsters without a model stay flat, as in the original. With 3D models turned off, all of them do:

![An Ettin drawn from the game file](docs/wad-only.png)

### Deathkings of the Dark Citadel
| | |
|---|---|
| ![Deathkings title page](docs/dk-title.png) | ![A fight with an Ettin](docs/dk-fight.png) |
| ![A hall lit by torches](docs/dk-torches.png) | ![A hall full of lava](docs/dk-lava.png) |

These need your own `hexdd.wad`. The 3D models in them are in the download.

The pictures were taken at 640 x 480 in the PC test build, which runs the same game code.

## How it runs
Picture, sound, buttons, saving and loading all work on a real Axim X51v, at the full 640 x 480.

Frames a second in real play on an Axim X51v, with prepared levels, compressed textures, glows, moving lights and 3D models all on (averages over 10 seconds each):

| Level | Frames a second |
|---|---|
| 1, Winnowing Hall | 21 to 29 |
| 2 | 23 to 29 |
| 4 | 24 to 32, down to 19 in a big fight |

- The game itself runs at 35 steps a second, so 35 is the most it can show.
- The slowest moments are fights with many monsters in view. There are also short hitches of up to about 0.3 seconds.
- If it is too slow for you, `hexengles.cfg` can turn off moving lights, glows and 3D models one by one; the download's `readme.txt` explains each setting.
- The screen stays on while you play; your own backlight times are put back when you quit.
- Deathkings of the Dark Citadel: 13 to 22 frames a second in its first level in a busy stretch of play, about 30 in a quiet one.
- Starting the game takes about 3 seconds from its second start on. In version 1.0 it took 9 to 10.
- All 31 levels of Hexen and all 26 of Deathkings start and run in the PC test build. On the Axim, only the first few of Hexen and the first of Deathkings have been played.
- These numbers are for the game after the setup. Without the setup it is slower, by how much has not been measured.

## Play
1. Get `HexenGLES.zip` from the Releases page and unpack it on your PC.
2. Open `HexenGLES-Setup.exe`, choose your `hexen.wad` and press **Build**. It takes a few minutes.
3. Copy the whole `HexenGLES` folder to the Axim's memory card and open `HexenGLES.exe` there.

![The setup program](docs/setup.png)

### What the setup does
It downloads two free packs, about 50 MB, from where their makers put them, and turns them into files the Axim can use:

- **Kokak's Hexen pack**, from [Kokak's own page](http://kokak.free.fr/android/HexenGLES.htm): music, prepared levels, skies, sprites and textures.
- **XARP**, the Hexen model pack: the last nine 3D models (the barrel and eight items).

Neither is part of this download. The setup needs the full game, version 1.1, and Windows 10 or 11. Windows may warn about it because it is not signed: choose "More info", then "Run anyway". Its source is in `tools/setup/`.

**Without the setup** the game runs too: copy `hexen.wad` next to `HexenGLES.exe`. It then has sound but no music, plainer skies and textures, and is slower. This is also the way for the free demo.

### The game file: full game or free demo
All of Hexen's levels, pictures and sounds are in one file, `hexen.wad`. **It is not included, so the game will not start until you add one.** Use either of these:

- **The full game (recommended):** `hexen.wad` from a copy of Hexen you own, from the original CD or from the folder where a store version is installed on your PC.
  Version 1.1 is 20,083,672 bytes (about 20 MB). Version 1.0 can cause problems: use the 1.1 patch on it first.
- **The free demo, 4 levels:** get `hexen_demo_wad_1.1.tgz` from the [HHexen project's files](https://sourceforge.net/projects/hhexen/files/shareware%20wad/) and unpack it.
  The `hexen.wad` in it is 13,596,228 bytes. The demo has only been tried in the PC test build so far.

Both files have the same name. If you start with the demo and get the full game later: quit the game, copy the full game's `hexen.wad` over the demo's, and start a new game.
Don't count on saves made with the demo.

### The add-on: Deathkings of the Dark Citadel
Works from version 1.1 of this port on, together with the full game. The add-on is not included either: copy `hexdd.wad` from a copy you own next to `hexen.wad`.
The main menu then has a line DEATHKINGS, and in Deathkings a line HEXEN to go back. Without that file the line is not there. Its saves are kept apart, in the folder `Deathkings`.

### From an older version
Run the setup, quit the game and copy everything in the new `HexenGLES` folder over the old one, the folders `OpenGLES` and `Music` too. Your saves and settings stay.

### Buttons
Pad: walk and turn. Pad's middle: fire, OK in menus. Button 1: jump. Button 2: use, open. Button 3: menu. Button 4: map. Side buttons: items.
Stylus: drag to turn; tap the status bar for weapons 1 to 4. To save: Button 3, GAME FILES, SAVE GAME.

## Layout
- `wm/`: the Windows Mobile side. `glfix.c` (HHexen's OpenGL on `libGLES_CL.dll`), `i_wm.c` (window, keys, stylus, clock), `snd_wm.c` (sound),
  `hx_lvl.c` (levels), `hx_tex.c` (textures), `hx_fx.c` (skies, sprites, glows, lights), `hx_md2.c` (3D models), `hx_again.c` (changing between Hexen and Deathkings).
- `src/hhexen-master/`: the game code, HHexen, changed where needed.
- `pc/`: the same game on the PC without a window, for tests that save pictures.
- `tools/`: converters for levels, textures, sprites and models. `xarp_to_ppc.py` turns the models of XARP 0.13 (Doomsday's Hexen pack)
  into small MD2 files the Axim can draw, `share_models.py` picks those for the download. The models themselves are in the download only, not in this source code.

## Build
In WSL with cegcc: `bash wm/build.sh` makes `out/HexenGLES.exe`; `bash pc/build.sh` makes the PC test build. On Windows, `bash tools/setup/make.sh` makes the setup program; after it, `bash tools/make_release.sh` makes the download.

## Credits
Hexen by Raven Software. Game code through HHexen (GPL-2.0). Inspired by, and its data kinds worked out from, Kokak's GLES ports. The music recordings, prepared levels, skies, sprites and textures the setup fetches are Kokak's.

### The 3D models
The 3D models are not our work. They come from XARP 0.13, the Hexen model pack for the [Doomsday engine](https://dengine.net), and belong to the people who made them:
Cain, deus-ex, veirdo, Jonathan Jensen (Psychikon), Slyrr, Jaquboss, Chilvence, Citereh, Kazashi, Devin Beals, Kinkyfrien85, Yoalieh, edorien, David_Osu, Brian "EvilBastard" Collins, J J, Midnightcoast, skyJake. Thank you to all of them.

- `MODELS-CREDITS.txt` in the download names the makers and the license of every model.
- They are free for non-commercial use, and those by Jonathan Jensen are under [CC BY-NC-SA 3.0](https://creativecommons.org/licenses/by-nc-sa/3.0/). Please don't sell them. The GPL of the program does not cover them.
- They were made simpler for the Axim: fewer triangles, smaller pictures. The makers have not taken part in this project.
- Did you make one of them and want it changed, credited differently or taken out? Please [open an issue](https://github.com/Drakey83/Hexen-GLES/issues).
