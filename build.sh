#!/bin/bash
# Builds the engine, the game code and the Xbox package work/build/Cof.msix. Run setup.sh once before.
set -e; cd "$(dirname "$0")"; export COF_WORK="$(cygpath -m "${COF_WORK:-$PWD/work}")"; . port/vsenv.sh; export MSYS_NO_PATHCONV=1
bash port/pc.sh; python port/uwp/build.py
