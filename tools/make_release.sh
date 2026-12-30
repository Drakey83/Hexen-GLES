#!/bin/bash
# the public download, out/release/HexenGLES.zip: program, readme, license, our own icon, and those XARP models whose packs give a license, with their makers' names (not in git), and the setup program (bash tools/setup/make.sh makes it first); no game data
cd "$(dirname "$0")/.."; R=out/release/HexenGLES; rm -rf out/release; mkdir -p $R
[ -e out/HexenGLES.exe ] && cp -p out/HexenGLES.exe out/release/own.exe
PUBLIC=1 bash wm/build.sh || exit 1
mv out/HexenGLES.exe $R/; [ -e out/release/own.exe ] && mv out/release/own.exe out/HexenGLES.exe
cp LICENSE $R/LICENSE.txt
mkdir -p $R/OpenGLES/md2; python3 -I tools/share_models.py out/md2 dl-xarp/x $R/OpenGLES/md2 $R/MODELS-CREDITS.txt && python3 -I tools/thin_models.py $R/OpenGLES/md2 || exit 1
{ cat <<'T'
Hexen GLES, for the Dell Axim X50v and X51v (Windows Mobile 5)

You need your own full copy of Hexen, version 1.1.

1. On your PC, open HexenGLES-Setup.exe. Choose your hexen.wad and press Build. It adds the music, skies, textures and the last 3D models.
2. Copy the whole folder HexenGLES to the Axim's memory card.
3. On the Axim, open HexenGLES.exe.

Without the setup the game runs too: just put hexen.wad next to HexenGLES.exe. It then has no music, plainer skies and textures, and is slower.
No game data comes with this. If you have the demo's hexen.wad there (4 levels), quit the game and replace it with the full game's file
(20,083,672 bytes, same name), then start a new game.

The add-on Deathkings of the Dark Citadel: put your own hexdd.wad there too, and the main menu has a line DEATHKINGS.
Its saves are kept in the folder Deathkings.

From an older version: run the setup, quit the game and copy everything in this folder over the old one, the folders OpenGLES and Music too.
Saves and settings stay.

The 3D models are in OpenGLES/md2 and are on from the start. They come from XARP, the Hexen model pack for the Doomsday engine; MODELS-CREDITS.txt
says who made each one. They are theirs, free for non-commercial use: please don't sell them. Without the folder OpenGLES everything is flat.
Monsters without a model (such as Wendigo, Stalker, Reiver, Wyvern and Heresiarch) and some items stay flat, as in the original.

T
sed -n "/^Pad: walk/,/^T\$/p" tools/make_ready.sh | sed '$d'; } | sed 's/$/\r/' > $R/readme.txt
cp out/setup/HexenGLES-Setup.exe out/release/ || exit 1
(cd out/release && python3 -c "import zipfile,os;z=zipfile.ZipFile('HexenGLES.zip','w',zipfile.ZIP_DEFLATED,compresslevel=9);z.write('HexenGLES-Setup.exe');[z.write(os.path.join(a,f)) for a,_,F in sorted(os.walk('HexenGLES')) for f in sorted(F)];z.close()"); ls -la $R out/release/HexenGLES.zip
