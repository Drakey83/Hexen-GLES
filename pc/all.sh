#!/bin/bash
# every level of the full game, a short walk each, three at a time (HX_JOBS); one line a level; HX_BASE=wadmd2 for the 3D models
cd "$(dirname "$0")/.."; export HX_BASE=${HX_BASE:-wadfull} HX_END=${HX_END:-130} HX_SHOTS=${HX_SHOTS:-12,70,120} HX_TIME=110 HX_TAIL=1 HX_KEYS=${HX_KEYS:-"20:173+45,60:174+12,75:173+40"}
seq ${1:-1} ${2:-31} | xargs -P ${HX_JOBS:-3} -I{} bash -c 'bash pc/run.sh all{} -warp {} -skill 3 >/dev/null; f=out/pc/all{}/log.txt; echo "warp {}: $(grep -o "map[0-9]* from its files: [0-9]* of [0-9]* lines" $f | head -1); $(grep -o "level.s pictures.*" $f | head -1); $(grep -c "gl error 0x0" $f) shots good; $(grep "^end:" $f | cut -c1-80); $(grep -o "ERROR: AddressSanitizer.*\|wm/.*runtime error.*\|I_Error.*" $f | sort -u | head -3 | tr "\n" " ")"'
