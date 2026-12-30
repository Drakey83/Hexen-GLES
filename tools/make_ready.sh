#!/bin/bash
# the folder to copy to the memory card: out/ready/HexenGLES
cd "$(dirname "$0")/.."; R=out/ready/HexenGLES; mkdir -p $R/OpenGLES/hexen
rm -rf $R/OpenGLES/hexen; mkdir -p $R/OpenGLES/hexen; cp -r wadfull/OpenGLES/hexen/. $R/OpenGLES/hexen/; rm -f $R/OpenGLES/hexen/{all_spr*,font*,screen*,*_up}.pvr
rm -rf $R/OpenGLES/md2; [ -e out/md2/hexen.txt ] && cp -r out/md2 $R/OpenGLES/md2
cp wadfull/hexen.wad $R/hexen.wad; for i in wad/hexdd.wad wad/HEXDD.WAD; do [ -e $i ] && { cp $i $R/hexdd.wad; break; }; done; cp out/HexenGLES.exe $R/; mkdir -p $R/Music; cp -r out/Music/. $R/Music/
cat > $R/readme.txt <<'T'
Hexen GLES (Axim X50v/X51v, Windows Mobile 5): private test build
Levels, skies, sprites and textures: Kokak (M. Ryssen), converted. 3D models: XARP 0.13 (dengine.net), converted. Game code: Hexen by Raven Software, through HHexen (GPL-2.0).

Copy this whole folder to a memory card and open HexenGLES.exe. hexen.wad is your own full game (version 1.1): don't pass it on.
Deathkings of the Dark Citadel: with your own hexdd.wad in the same folder, the menu offers DEATHKINGS. Its saves are kept in the folder Deathkings.

Pad: walk and turn          Pad's middle: fire, OK in menus (uses the item while the items show)
Button 1: jump              Button 2: use, open      Button 3: menu     Button 4: map
Side buttons: items left and right
Stylus: drag to turn; tap the status bar's left to right for weapons 1 to 4

hexengles.cfg (made on the first exit) holds the settings, with HereticGLES's names:
  Orientation      0 upright, 1 on the side with the pad under your left thumb, 2 under your right
  usecoronas       1 glows round flames and shots, 0 off
  dynamiclighting  2 lights on walls and floors, 1 only the nearest four, 0 off (try 0 first if it is slow)
  MaxSceneLights   how many of them at once (10)
  monsterlighting, playerlighting   1 lights shine on monsters and on your weapon
  useMD2           1 draws monsters and things in 3D where there is a model, 0 all flat (try 0 if it is slow)
  MD2lighting      1 shades the models, 0 not (faster)
  MD2distance      things farther than this stay flat (700; lower is faster, 0 always 3D)
  MD2simpler       things farther than this are drawn a little simpler, twice as far simpler still (250; lower is faster, 0 never)
  MD2interpolated  1 moves them smoothly between their poses, 0 not (faster)
hexengles.log says what happened if it does not start, and every 10 seconds of play how fast it ran.
T
du -sh $R; ls $R $R/OpenGLES/hexen | wc -l
