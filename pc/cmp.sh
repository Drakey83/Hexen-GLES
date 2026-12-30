#!/bin/bash
# the same walk with the game's own drawing (a) and with the converted levels (b)
cd "$(dirname "$0")/.."; export HX_TAIL=5 HX_TIME=50 HX_END=${HX_END:-260} HX_SHOTS=${HX_SHOTS:-30,80,150,250}
export HX_KEYS=${HX_KEYS:-"40:174+20,70:173+60,150:134+20,180:172+15,200:173+40"}
for m in 1 2 3; do HX_LEVELS=0 HX_TEX=0 bash pc/run.sh a$m -warp $m -skill 1 >/dev/null & HX_LEVELS=1 bash pc/run.sh b$m -warp $m -skill 1 & done; wait
grep -h 'levels:\|runtime\|ERROR' out/pc/b?/log.txt | sort | uniq -c
