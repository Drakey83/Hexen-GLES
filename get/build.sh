#!/bin/bash
# out/HexenGet.exe, the installer; HOSTS = the PC's addresses, in quotes with commas: HOSTS='"10.0.0.2","169.254.2.2"' bash get/build.sh
cd "$(dirname "$0")/.."; T=$HOME/cegcc/bin/arm-mingw32ce; mkdir -p out
$T-gcc -O2 -mcpu=xscale -D_WIN32_WCE=0x502 -DUNDER_CE -D_WIN32_IE=0x400 -DUNICODE "-DHOSTS=$HOSTS" -o out/HexenGet.exe get/get.c -Wl,--major-subsystem-version,5,--minor-subsystem-version,1 -lws2 2>&1 | grep -E "error|undefined|cannot find|warning: impl" ; $T-strip out/HexenGet.exe && ls -l out/HexenGet.exe
