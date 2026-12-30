# Hexen GLES

[![Downloads](https://img.shields.io/github/downloads/Drakey83/Hexen-GLES/total)](https://drakey83.github.io/Hexen-GLES/)

![Title page](docs/title.png)

**Hexen in 3D, with music and 3D monsters, for the Dell Axim X50v and X51v.**

## [Download Hexen GLES](https://github.com/Drakey83/Hexen-GLES/releases/latest/download/HexenGLES.zip)

You need three things:
- a **Dell Axim X51v**, or an **X50v** with the Windows Mobile 5 upgrade
- a **memory card** with about 200 MB free
- **your own copy of Hexen**, for its game file `hexen.wad` (it is not in the download)

## Set it up in 4 steps
**1. Unpack the download on your PC.** Right-click `HexenGLES.zip` and choose **Extract All**. You get a folder called `HexenGLES` and a program called `HexenGLES-Setup`. Keep them next to each other.

**2. Open `HexenGLES-Setup` and press Build.** It looks for your `hexen.wad` by itself. If it doesn't find it, press **Choose** and pick it. It takes a few minutes.

![The setup: choose hexen.wad, then press Build](docs/setup.png)

> Windows may say it protected your PC, because the setup is not signed. Choose **More info**, then **Run anyway**.

**3. When it says Finished, press "Open the finished folder"** and copy the whole `HexenGLES` folder to your memory card. A card reader is the fastest way.

![The setup when it is finished](docs/setup-done.png)

**4. Put the card in the Axim, open the `HexenGLES` folder in File Explorer and tap `HexenGLES`.** That's it.

The first start takes longer than the later ones.

## Where do I find hexen.wad?
It is one file of about 20 MB with all of Hexen's levels, pictures and sounds. It is in the folder where Hexen is installed on your PC, or on the original CD. In Windows Search, type `hexen.wad`.

It must be the full game, **version 1.1** (20,083,672 bytes). The setup checks this and tells you if it is a different one.

**Deathkings of the Dark Citadel:** if you own the add-on, put its `hexdd.wad` in the same folder as `hexen.wad` before you press Build. The game's main menu then has a line DEATHKINGS, and in Deathkings a line HEXEN to go back. Its saves are kept apart.

## Buttons
| On the Axim | In the game |
|---|---|
| Pad | walk and turn |
| Middle of the pad | fire; OK in menus |
| Button 1 | jump |
| Button 2 | use, open doors |
| Button 3 | menu |
| Button 4 | map |
| Side buttons | choose an item |
| Stylus | drag to turn; tap the status bar for weapons 1 to 4 |

**To save:** Button 3, GAME FILES, SAVE GAME.

## If something goes wrong
| What you see | What to do |
|---|---|
| Setup: "The folder HexenGLES must be next to this program" | Unpack the whole zip first, then open the setup from the unpacked folder. |
| Setup: "This is not the full Hexen, version 1.1" | You picked another version. Version 1.0 needs the 1.1 patch first. |
| Setup: "Kokak's page did not give the pack" | Check that you are online and press Build again. Or get [`_hexen_PVR.zip`](http://kokak.free.fr/HexenGLES/_hexen_PVR.zip) in your browser: the setup then lets you choose it. |
| Setup: a file is in use, or the folder cannot be written to | Move the whole unpacked folder to your Desktop and try again. |
| Setup: the barrel and 8 items stay flat | The XARP page did not answer. Everything else is ready; run the setup again later to add them. |
| No music, plain walls and skies | The setup was not run, or not all of the folder was copied. Copy the whole `HexenGLES` folder again, with `Music` and `OpenGLES` in it. |
| The game does not start | `hexen.wad` must be in the same folder as `HexenGLES.exe`. Windows Mobile 2003 does not work: the X50v needs the Windows Mobile 5 upgrade. |
| It is too slow | See [Settings](#settings) and turn off the moving lights first. |

**Still stuck, or found a bug?** Please [open an issue](https://github.com/Drakey83/Hexen-GLES/issues). Say which Axim you have, what you did and in which level, and add the file `hexengles.log` from the game's folder (or `setup-error.txt` if it was the setup).

## Updating from an older version
Do the 4 steps again with the new download, and copy the new folder over the old one. Your saves and settings stay.

## Settings
The game makes a file `hexengles.cfg` in its folder the first time you quit. Open it with a text editor to change:

| Setting | What it does |
|---|---|
| `dynamiclighting` | moving lights: 2 on, 1 only the nearest four, 0 off (**try 0 first if it is slow**) |
| `useMD2` | 1 for 3D monsters and things, 0 for flat ones |
| `usecoronas` | 1 for glows round flames, 0 without |
| `Orientation` | 0 upright, 1 on its side with the pad under your left thumb, 2 under your right |

The `readme.txt` in the game's folder explains the rest.

## What the setup does
It downloads two free packs, about 50 MB, from where they are posted, and turns them into files the Axim can use:

- **Kokak's Hexen pack**, from [Kokak's own page](http://kokak.free.fr/android/HexenGLES.htm): the music, prepared levels, skies, sprites and textures.
- **XARP**, the [Hexen model pack](https://talk.dengine.net/discussion/1491/xarp-hexen-authentic-resource-pack-jxccp-maintained): the last nine 3D models. The others are already in the download.

Your `hexen.wad` stays on your PC and in your game's folder; it is not sent anywhere. The setup needs Windows 10 or 11, and its source is in `tools/setup/`.

**Without the setup** the game runs too: copy `hexen.wad` next to `HexenGLES.exe`. It then has sound but no music, plainer skies and textures, and is slower. This is also the way to play the free demo (4 levels): get `hexen_demo_wad_1.1.tgz` from the [HHexen project's files](https://sourceforge.net/projects/hhexen/files/shareware%20wad/). The demo has only been tried in the PC test build.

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

These need your own `hexdd.wad`.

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
- If it is too slow for you, `hexengles.cfg` can turn off moving lights, glows and 3D models one by one; see [Settings](#settings).
- The screen stays on while you play; your own backlight times are put back when you quit.
- Deathkings of the Dark Citadel: 13 to 22 frames a second in its first level in a busy stretch of play, about 30 in a quiet one.
- Starting the game takes about 3 seconds from its second start on. In version 1.0 it took 9 to 10.
- All 31 levels of Hexen and all 26 of Deathkings start and run in the PC test build. On the Axim, only the first few of Hexen and the first of Deathkings have been played.
- These numbers are for the game after the setup. Without the setup it is slower, by how much has not been measured.

## About
A spiritual successor to the Pocket PC GLES ports of Kokak (Michaël Ryssen): DoomGLES and HereticGLES. Kokak released a Hexen port for Android only; this project brings Hexen to the Windows Mobile 5 devices with a 2700G graphics chip, drawn the way those ports were. It is not Kokak's release, and Kokak has not taken part in it.

**The game is tested on an Axim X51v.** The X50v has the same 3D chip and should work too, but it has not been tried yet.

# For developers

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
- The nine models the setup fetches (barrel, amulet, armor, books, boots, bracers, Defender, helm, Krater) are marked in XARP as Raven Software's own, converted by the Korax' Heritage team. They are not in the download.
- They were made simpler for the Axim: fewer triangles, smaller pictures. The makers have not taken part in this project.
- Did you make one of them and want it changed, credited differently or taken out? Please [open an issue](https://github.com/Drakey83/Hexen-GLES/issues).
