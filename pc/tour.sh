#!/bin/bash
# longer runs, side by side: walking, using doors, fighting, falling; the title's own demo; upright screen
cd "$(dirname "$0")/.."; export HX_TAIL=2 HX_TIME=55 HX_END=900 HX_SHOTS=100,300,500,700,880
U=173;D=175;L=172;R=174
HX_KEYS="20:$U+70,95:194+3,110:$U+60,180:$R+25,210:$U+90,300:194+3,310:$U+80,400:134+60,470:$L+30,500:$U+120,630:194+3,650:$U+90,750:$R+40,800:$U+80" bash pc/run.sh t2 -warp 2 -skill 3 &
HX_KEYS="20:$U+120,150:194+3,170:$U+60,240:134+80,330:$L+20,355:$U+130,490:194+3,500:$R+30,540:$U+150,700:193+5,710:$U+150" bash pc/run.sh t3 -warp 3 -skill 3 -class 1 &
HX_KEYS="20:$U+100,130:194+3,140:$R+25,170:$U+130,310:194+3,320:$L+40,370:$U+150,530:134+80,620:$U+200" bash pc/run.sh t4 -warp 4 -skill 3 -class 2 &
HX_KEYS="20:$R+25,50:$U+140,200:194+3,220:$L+20,250:$U+200,460:$R+30,500:$U+200,710:197+3,730:197+3,760:49+3,800:134+40" bash pc/run.sh t1 -warp 1 -skill 3 & 
HX_ORIENT=0 HX_SHOTS=300,890 bash pc/run.sh t0 & wait
grep -h 'levels:\|runtime\|ERROR\|Sanit' out/pc/t?/log.txt | cut -c1-200 | sort | uniq -c
