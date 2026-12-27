#!/bin/bash
# Build everything that changed for the PC and copy it to the run folder: pc.sh [engine] [hl] [client]   (default: all)
cd "$(dirname "$0")/.."; B=${COF_WORK:-$PWD/work}/build; R=${COF_WORK:-$PWD/work}/run; . port/vsenv.sh; w="${*:-engine hl client}"; f=0
[[ $w == *engine* ]] && { (cd third_party/xash; python waf build -j4 > $B/xash.txt 2>&1) & e=$!; }
for d in hl client; do [[ $w == *$d* ]] && { python port/build.py $d > $B/$d.txt 2>&1 || f=1; grep -v 'LNK42\|C4477\|C4312' $B/$d.txt | cut -c1-220 | head -40; }; done
[ -n "$e" ] && { wait $e || { f=1; grep -E 'error' $B/xash.txt | cut -c1-220 | head; }; tail -1 $B/xash.txt; }
[ $f = 0 ] || { echo BUILD FAILED; exit 1; }
cp $B/xash/engine/xash.dll $B/xash/game_launch/xash3d.exe $B/xash/filesystem/filesystem_stdio.dll $B/xash/ref/gl/ref_gl.dll $B/xash/3rdparty/mainui/menu.dll $B/xash/3rdparty/freevgui/vgui.dll $R/
cp $B/hl/hl.dll $R/cryoffear/cl_dlls/hl_amd64.dll; cp $B/client/client.dll $R/cryoffear/cl_dlls/client_amd64.dll; echo ready
