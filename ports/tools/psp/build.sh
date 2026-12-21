#!/bin/bash
# usage: tools/psp/build.sh [DECOMP]   (in WSL, with pspdev in /usr/local/pspdev)
# The PSP's EBOOT.PBPs in build-psp/psp_NAME (the four programs). DECOMP: the decompilation, WSL's path (default:
# the tree around this one); CFJ_RENDER: the renderer (native, or exact; docs/NATIVE.md). From Windows, in this
# folder (WSL starts in Windows' current folder):
#   wsl.exe -d Debian -- bash tools/psp/build.sh
export PSPDEV=/usr/local/pspdev PATH=/usr/local/pspdev/bin:/usr/bin:/bin
port=$(cd "$(dirname "$0")/../.." && pwd)
decomp=$(cd "${1:-$port/..}" && pwd)
cd "$port" || exit 1
render=${CFJ_RENDER:-native}
# configured the first time, and again when the cache names another decomp or renderer
had=$(sed -n 's/^CFJ_DECOMP:PATH=//p' build-psp/CMakeCache.txt 2> /dev/null)
had_render=$(sed -n 's/^CFJ_RENDER:STRING=//p' build-psp/CMakeCache.txt 2> /dev/null)
if [ -z "$had" ] || [ "${had%/}" != "${decomp%/}" ] || [ "$had_render" != "$render" ]; then
    [ -z "$had" ] || echo "build-psp: configured for $had ($had_render), now for $decomp ($render)"
    mkdir -p build-psp
    psp-cmake -G Ninja -B build-psp -DCFJ_DECOMP="$decomp" -DCFJ_RENDER="$render" > build-psp/cfg.log 2>&1 ||
        { tail -20 build-psp/cfg.log; exit 1; }
fi
ninja -C build-psp > build-psp/ninja.log 2>&1 || { grep -E "error|FAILED" build-psp/ninja.log | head -30; exit 1; }
# a warning fails it too
if grep -q "warning:" build-psp/ninja.log; then
    grep "warning:" build-psp/ninja.log | head -20
    exit 1
fi
ls -l build-psp/psp_*/EBOOT.PBP
