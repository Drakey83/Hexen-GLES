# Hexen GLES

Hexen in 3D for the Dell Axim X50v and X51v (Windows Mobile 5).

A spiritual successor to the Pocket PC GLES ports of Kokak (Michaël Ryssen): DoomGLES and HereticGLES. He released a Hexen
port for Android only; this project brings Hexen to Windows Mobile 5 devices with a 2700G graphics chip (Dell Axim X50v and
X51v), drawn the way his ports were: prepared levels, compressed textures, sky boxes, sprite pages, glows, moving lights and 3D models.
It is not his release and he has not taken part in it.

**State: it runs on a real Axim** with picture, sound, buttons, saving and loading. With prepared levels, textures and 3D models, levels 1, 2 and 4
ran mostly at 23 to 32 frames a second in real play, with dips to about 19 in busy fights. All 31 levels run in the PC test build; not all have been played on the Axim.

You need your own full copy of Hexen (`hexen.wad`, version 1.1). No game data is included.

## Play
1. Get `HexenGLES.zip` from the Releases page and unpack it. Copy the `HexenGLES` folder to a memory card.
2. Copy `hexen.wad` from your own Hexen into that folder, next to `HexenGLES.exe`.
3. Open `HexenGLES.exe` on the Axim.

### The game file: demo and full game
All of Hexen's levels, pictures and sounds are in one file, `hexen.wad`. The free demo's file has the same name but only the first 4 levels.
To go from the demo to the full game, replace the file:

1. Quit the game.
2. Find `hexen.wad` in the folder of the full game you own: the original CD, or where a store version is installed on your PC.
   The full version 1.1 file is 20,083,672 bytes (about 20 MB); a demo's file is smaller. Version 1.0 can cause problems: use the 1.1 patch on it first.
3. Copy it into the `HexenGLES` folder on the memory card and say yes to replacing the old one. The name must stay `hexen.wad`.
4. Start a new game. Don't count on saves made with the demo.

Only `hexen.wad` is needed. The add-on *Deathkings of the Dark Citadel* (`hexdd.wad`) has not been tried.

With only `hexen.wad`, everything is drawn from the game file: things are flat and there are no 3D models. That way has only been tried in the PC test build so far,
so its speed on the Axim is not known. The prepared levels, textures and models used for the speeds above belong to other people and are not included.

Pad: walk and turn. Pad's middle: fire, OK in menus. Button 1: jump. Button 2: use, open. Button 3: menu. Button 4: map. Side buttons: items.
Stylus: drag to turn; tap the status bar for weapons 1 to 4. To save: Button 3, GAME FILES, SAVE GAME.

## Layout
- `wm/`: the Windows Mobile side. `glfix.c` (HHexen's OpenGL on `libGLES_CL.dll`), `i_wm.c` (window, keys, stylus, clock), `snd_wm.c` (sound),
  `hx_lvl.c` (levels), `hx_tex.c` (textures), `hx_fx.c` (skies, sprites, glows, lights), `hx_md2.c` (3D models).
- `src/hhexen-master/`: the game code, HHexen, changed where needed.
- `pc/`: the same game on the PC without a window, for tests that save pictures.
- `tools/`: converters for levels, textures, sprites and models. `xarp_to_ppc.py` turns the models of XARP 0.13 (Doomsday's Hexen pack,
  not included) into small MD2 files the Axim can draw.

## Build
In WSL with cegcc: `bash wm/build.sh` makes `out/HexenGLES.exe`; `bash pc/build.sh` makes the PC test build; `bash tools/make_release.sh` makes the download.

## Credits
Hexen by Raven Software. Game code through HHexen (GPL-2.0). Inspired by, and its data kinds worked out from, Kokak's GLES ports. The 3D models are read from XARP, made by
Cain, deus-ex, veirdo, Jonathan Jensen, Slyrr, Jaquboss, Chilvence and others at dengine.net; they are theirs, free for non-commercial use, and not part of this project.
