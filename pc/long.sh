#!/bin/bash
# saving and loading, going back and forth between levels, fights: five short runs side by side, with the 3D models
cd "$(dirname "$0")/.."; export HX_BASE=${HX_BASE:-wadmd2} HX_TAIL=2 HX_TIME=100
say(){ local t=$1 i; for((i=0;i<${#2};i++));do printf '%d:%d+2,' $((t+i*4)) "'${2:i:1}";done; }
U=173;R=174
HX_END=520 HX_SHOTS=60,108,170,238,330,510 HX_KEYS="20:$U+30,80:236+2,95:13+2,120:13+2,175:$U+40,230:237+2,245:13+2,380:$U+40" bash pc/run.sh long-save -warp 2 -skill 3 &
HX_END=900 HX_SHOTS=60,190,340,490,640,790,890 HX_KEYS="20:$U+30,$(say 100 visit03)$(say 250 visit04)$(say 400 visit02)$(say 550 visit08)$(say 700 visit02)" bash pc/run.sh long-maps -warp 2 -skill 3 &
for m in "ettin ETTN 8" "bishop BISH 18" "serpent DEMN 13";do set -- $m	# next to monsters, not hurt, hitting; they chase, attack and die
HX_NEAR=$2 HX_DIST=70 HX_END=700 HX_SHOTS=40,120,250,400,550,690 HX_KEYS="$(say 20 satan)45:134+640" bash pc/run.sh long-$1 -warp $3 -skill 4 & done; wait
ls out/pc/long-save/*.hxs; grep -h '^end\|ERROR\|Sanit\|wm/.*runtime' out/pc/long-*/log.txt | cut -c1-200 | sort | uniq -c; grep -h "^\[shot" out/pc/long-*/log.txt | grep -o "^.shot [0-9]*\|gl error 0x[0-9a-f]*\|map [0-9]*, state [0-9]*\|in 3D.*" | paste - - - -
