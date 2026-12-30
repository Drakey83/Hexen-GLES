#!/bin/bash
# the public download, out/release/HexenGLES.zip: program, readme and license only; no game data, nobody else's files, our own icon
cd "$(dirname "$0")/.."; R=out/release/HexenGLES; rm -rf out/release; mkdir -p $R
[ -e out/HexenGLES.exe ] && cp -p out/HexenGLES.exe out/release/own.exe
PUBLIC=1 bash wm/build.sh || exit 1
mv out/HexenGLES.exe $R/; [ -e out/release/own.exe ] && mv out/release/own.exe out/HexenGLES.exe
cp LICENSE $R/LICENSE.txt
{ cat <<'T'
Hexen GLES, for the Dell Axim X50v and X51v (Windows Mobile 5)

You need your own full copy of Hexen, version 1.1. Put its hexen.wad next to HexenGLES.exe on a memory card and open HexenGLES.exe.
No game data comes with this. If you have the demo's hexen.wad there (4 levels), quit the game and replace it with the full game's file
(20,083,672 bytes, same name), then start a new game.

The add-on Deathkings of the Dark Citadel: put your own hexdd.wad there too, and the main menu has a line DEATHKINGS.
Its saves are kept in the folder Deathkings.

From version 1.0: quit the game and copy the new HexenGLES.exe over the old one. Saves and settings stay.

With only hexen.wad everything is drawn from the game file: monsters and things are flat, and there are no 3D models.

T
sed -n "/^Pad: walk/,/^T\$/p" tools/make_ready.sh | sed '$d'; } | sed 's/$/\r/' > $R/readme.txt
(cd out/release && python3 -c "import shutil;shutil.make_archive('HexenGLES','zip','.','HexenGLES')"); ls -la $R out/release/HexenGLES.zip
