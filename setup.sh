#!/bin/bash
# Fetches everything this port builds on and prepares it. Run once in Git Bash: bash setup.sh
# Needs git, Python 3, PowerShell 7 and the Visual Studio C++ build tools.
set -e; cd "$(dirname "$0")"; export COF_WORK="${COF_WORK:-$PWD/work}"; W=$COF_WORK; mkdir -p "$W/dl" "$W/build/hl" "$W/build/client" "$W/build/uwp" "$W/run/cryoffear/cl_dlls"
repo() { # folder, address, version
  [ -d "$W/$1/.git" ] || git init -q "$W/$1"; git -C "$W/$1" config core.autocrlf false
  git -C "$W/$1" cat-file -e "$3^{commit}" 2>/dev/null || { echo "fetching $1"; git -C "$W/$1" fetch -q --depth 1 "$2" "$3"; }; git -C "$W/$1" checkout -q -f "$3"; }
get() { # file, address, sha256
  [ -f "$W/dl/$1" ] || { echo "downloading $1"; curl -fsSL --retry 3 -o "$W/dl/$1" "$2"; }; echo "$3  $W/dl/$1" | sha256sum -c --quiet || { echo "$1 is not the expected file"; exit 1; }; }
# the game code: ReCoF, at the version this port was made for
repo recof https://github.com/caixax/ReCoF 6d1113b4674977be63ec3a6023dc34ac97150d68
rm -rf src; mkdir -p src; for d in dlls cl_dll engine common pm_shared game_shared public mathlib external utils; do cp -r "$W/recof/src/$d" src/; done; cp "$W/recof/tools/units.json" port/
git apply --unidiff-zero --ignore-whitespace --whitespace=nowarn patches/recof.patch
# the engine: Xash3D FWGS
repo xash https://github.com/FWGS/xash3d-fwgs 2ff75a9b7d9e5afc5c7f9593fc3ca6f89c6d4df4
git -C "$W/xash" submodule update -q --init --recursive --depth 1 --jobs 8 $(for s in MultiEmulator bzip2/bzip2 extras/xash-extras freevgui libbacktrace/libbacktrace libogg/libogg library_suffix mainui mbedtls/mbedtls mpg123/mpg123 opus/opus opusfile/opusfile vorbis/vorbis-src; do echo 3rdparty/$s; done)
rm -rf third_party; mkdir -p third_party/{stb,miniaudio,rapidjson}; cp -r "$W/xash" third_party/xash; find third_party/xash -name .git -prune -exec rm -rf {} +
git apply --unidiff-zero --ignore-whitespace --whitespace=nowarn --directory=third_party/xash patches/xash3d.patch
# small libraries
repo rapidjson https://github.com/Tencent/rapidjson 297637bc0a0f00dc504dbc1a47ebdaa577f8ae19; cp -r "$W/rapidjson/include" "$W/rapidjson/license.txt" third_party/rapidjson/
get stb_image.h https://raw.githubusercontent.com/nothings/stb/1da9ade1e66195252114f5da497f244704a6c58d/stb_image.h dfc2aadda6295f67f677587773f25e5bf8c8ad427ed0db7c518525c91e72e020; cp "$W/dl/stb_image.h" third_party/stb/
get miniaudio.h https://raw.githubusercontent.com/mackron/miniaudio/0.11.22/miniaudio.h 9019743287e443c55e5737a7297f38e5e358561701d6db2d905afb114390c410; cp "$W/dl/miniaudio.h" third_party/miniaudio/
get sdl2.zip https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-devel-2.32.10-VC.zip af347939395a58b365846aaea27391e69f9ec9d4dd650d6ac40802159b418a6e; [ -d "$W/sdl2" ] || python -m zipfile -e "$W/dl/sdl2.zip" "$W/sdl2"
. port/vsenv.sh; X=$(cygpath -m "$W"); cd third_party/xash; python waf configure -T release -8 --sdl2="$X/sdl2/SDL2-2.32.10" --disable-werror -o "$X/build/xash" --prefix="$X/build/xash-out" > "$W/build/configure.txt" 2>&1 || { tail -20 "$W/build/configure.txt"; exit 1; }
echo "ready: now run  bash build.sh"
