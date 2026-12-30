#!/bin/bash
# HexenGLES.exe for Windows Mobile 5 (X50v/X51v), with cegcc in WSL
cd "$(dirname "$0")/.."; mkdir -p obj out; S=src/hhexen-master; T=$HOME/cegcc/bin/arm-mingw32ce
F="-O2 -mcpu=xscale -D_WIN32_WCE=0x502 -DUNDER_CE -DHX_WM -D_WIN32_IE=0x400 -Iwm -I$S/include -w"
$T-dlltool -d wm/gles_cl.def -l obj/libgles_cl.a || exit 1
bad=0; rm -f obj/*.o obj/*.err
one(){ $T-gcc $F -c $1 -o obj/$(basename ${1%.c}).o 2>obj/$(basename ${1%.c}).err || { echo "-- $1"; grep -m6 error obj/$(basename ${1%.c}).err; }; }
export -f one; export T F
ls $S/base/*.c $S/opengl/*.c $S/unix/i_cdmus.c $S/sdl/i_sndsdl.c wm/*.c | grep -vE 'template|base/mus.c' | xargs -P 4 -I{} bash -c 'one {}'
if grep -lq ' error' obj/*.err 2>/dev/null; then echo BUILD FAILED; exit 1; fi
# the icon: out/icon/game.ico (your own, kept out of git) or else wm/hexengles.ico; PUBLIC=1 always takes the second
I=wm/hexengles.ico; [ -z "$PUBLIC" ] && [ -e out/icon/game.ico ] && I=out/icon/game.ico; echo "1 ICON \"$I\"" > obj/icon.rc; $T-windres obj/icon.rc obj/icon.res.o || exit 1
$T-gcc -o out/HexenGLES.exe obj/*.o obj/libgles_cl.a -Wl,--major-subsystem-version,5,--minor-subsystem-version,1 -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free -laygshell -lm 2>obj/link.err || { grep -oE "undefined reference to .*|multiple definition.*|cannot find.*" obj/link.err | sort | uniq -c | sort -rn | head -40; exit 1; }
cp out/HexenGLES.exe out/HexenGLES.sym.exe; $T-strip out/HexenGLES.exe; ls -la out/HexenGLES.exe
