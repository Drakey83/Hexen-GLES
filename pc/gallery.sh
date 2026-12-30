#!/bin/bash
# pc/gallery.sh <name> <state:height,...>: 3D model and flat sprite next to each other, one picture a state; then python pc/gallery.py <out.png> <name...>
cd "$(dirname "$0")/.."; HX_BASE=${HX_BASE:-wadmd2} HX_NEAR=SKY HX_NTH=${HX_NTH:-0} HX_ANG=${HX_ANG:-90} HX_GAL=$2 HX_END=9000 HX_TIME=${HX_TIME:-55} HX_TAIL=2 bash pc/run.sh $1 -warp ${HX_MAP:-1} -skill 1 -nomonsters
