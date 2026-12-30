#!/bin/bash
# pc/run.sh <name> <game arguments>; settings from HX_*
cd "$(dirname "$0")/.."; n=$1; shift; export HX_OUT=out/pc/$n ASAN_OPTIONS=detect_leaks=0 EGL_PLATFORM=surfaceless; mkdir -p $HX_OUT; rm -f $HX_OUT/*.ppm
nice timeout ${HX_TIME:-90} out/pc/hexen "$@" > $HX_OUT/log.txt 2>&1; echo "exit $?"; tail -${HX_TAIL:-25} $HX_OUT/log.txt | cut -c1-220
