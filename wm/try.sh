#!/bin/bash
# compiles every game file for Windows Mobile and lists what stops it
cd "$(dirname "$0")/.."; mkdir -p obj; S=src/hhexen-master
cc="$HOME/cegcc/bin/arm-mingw32ce-gcc -O2 -mcpu=xscale -D_WIN32_WCE=0x500 -DUNDER_CE -Iwm -I$S/include -w -c"
ok=0; for f in $S/base/*.c $S/opengl/m_bams.c $S/opengl/ogl_clip.c; do
 o=obj/$(basename ${f%.c}).o; if $cc $f -o $o 2>obj/err.txt; then ok=$((ok+1)); else echo "-- $(basename $f)"; grep -E 'error' obj/err.txt | head -3; fi; done; echo "built $ok"
