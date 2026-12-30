#!/bin/bash
# pc/look.sh <sheet name> <columns> <pack...>: refreshes the table and makes one sheet of those packs' models (Git Bash on Windows; three short runs at a time)
cd "$(dirname "$0")/.."; n=$1; c=$2; shift 2; mkdir -p out/table out/pc wadmd2/OpenGLES/md2; rm -rf out/pc/v-$n-*
TABLE=1 python -I tools/xarp_to_ppc.py dl-xarp/x wadfull/hexen.wad src/hhexen-master out/table >/dev/null || exit 1
cp -ru out/md2/. wadmd2/OpenGLES/md2/; cp out/table/hexen.txt wadmd2/OpenGLES/md2/
python pc/looks.py out/table/hexen.txt "$@" | tr -d '\r' | tr ',' '\n' | awk -v n=$n 'NR%12==1{if(NR>1)print"";printf"v-%s-%02d ",n,NR/12}{printf"%s,",$0}END{print""}' > out/pc/$n.lst
wsl -e bash -c "xargs -a out/pc/$n.lst -P 3 -L 1 bash pc/gallery.sh" | grep "^exit [1-9]"
python pc/gallery.py out/pc/$n.png $c $(cd out/pc; ls -d v-$n-*); grep -h "wm/.*runtime\|Sanit\|I_Error\|^model \|^picture" out/pc/v-$n-*/log.txt | sort | uniq -c
