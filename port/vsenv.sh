# source this: puts the x64 Visual Studio compiler and Windows SDK into the environment
VS=$(ls -d /c/Program\ Files*/Microsoft\ Visual\ Studio/*/*/VC/Tools/MSVC/* | sort | tail -1); K="/c/Program Files (x86)/Windows Kits/10"; V=$(basename "$(ls -d "$K"/Include/10.* | sort | tail -1)"); w() { cygpath -w "$1"; }
export INCLUDE="$(w "$VS/include");$(for x in ucrt um shared winrt cppwinrt; do printf '%s;' "$(w "$K/Include/$V/$x")"; done)" LIB="$(w "$VS/lib/x64");$(w "$K/Lib/$V/ucrt/x64");$(w "$K/Lib/$V/um/x64")" PATH="$VS/bin/Hostx64/x64:$K/bin/$V/x64:$PATH" XASH_MSVC_ENV=1
