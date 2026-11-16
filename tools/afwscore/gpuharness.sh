#!/bin/sh
# The host's capture + today's GPU warp on a synthetic stereo pair, run on a software D3D12 (Wine's vkd3d over Mesa lavapipe), then scored.
# Proves: the capture file is complete, and afwref.h (the CPU mirror) reproduces the shader (afwscore: "CPU vs GPU ... within 3 LSB").
# Needs: mingw-w64, wine (64-bit) with d3dcompiler_47.dll in the run directory, mesa-vulkan-drivers (lavapipe), xvfb. Usage: gpuharness.sh <mod/src> <workdir> [size]
set -e
SRC=$(cd "$1" && pwd); WD=$2; N=${3:-256}; HERE=$(cd "$(dirname "$0")" && pwd); OXR=${OXR:-"$HERE/../../deps/openxr/include"}
mkdir -p "$WD"; cd "$WD"
L=$(grep -n '#include "xrafwcap.h"' "$SRC/host.cpp" | cut -d: -f1)
sed -n "1,${L}p" "$SRC/host.cpp" | sed "s|#include \"\([a-z_]*\.h\)\"|#include \"$SRC/\1\"|" > caph.cpp; cat "$HERE/gpuharness.inc" >> caph.cpp
x86_64-w64-mingw32-g++ -O2 -std=c++17 -w -fno-exceptions -fno-rtti -I"$OXR" -I"$SRC" caph.cpp -o caph.exe -static -static-libgcc -static-libstdc++ -ld3d12 -ldxgi -ldxguid -luuid -lshell32 -ladvapi32 -lgdi32
g++ -O2 -std=c++17 -w -I"$SRC" "$HERE/afwscore.cpp" -o afwscore
rm -f afwcap_*.bin
VKD3D_CONFIG=virtual_heaps VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.json WINEDEBUG=-all timeout 300 xvfb-run -a wine caph.exe "$N" 2>&1 | grep -v "^\s*$" || true
AFW_PYR=7 AFW_EAA=1 AFW_TRFIX=1 AFW_TROCC=1 AFW_FRINGEB=7 AFW_FRINGEB_NEAR=2 ./afwscore afwcap_0.bin
