#!/bin/sh
# Build what a GoTVR release publishes, from a clean checkout on Linux:
#   <out>/GoTVRLauncher.exe   the single-file launcher (UI, mod, Cheeky patch, licences inside)
#   <out>/latest.json         its tag, commit, size and SHA-256 - what a launcher reads to learn about an update
# Usage: sh tools/ci_release.sh <work dir> <out dir> <tag> <commit> [title]
# Every download is checked against a pinned SHA-256. Nothing is installed or started. <work dir> can be kept between runs (a cache).
set -eu
WORK=$(mkdir -p "$1" && cd "$1" && pwd); OUT=$(mkdir -p "$2" && cd "$2" && pwd); TAG=$3; COMMIT=$4; TITLE=${5:-}
ROOT=$(cd "$(dirname "$0")/.." && pwd)

TC_NAME=llvm-mingw-20240619-ucrt-ubuntu-20.04-x86_64
TC_SHA=27d33157cc252c29ad6f777a96a0d94176fea1b534ff09b5071485def143b90e
OXR_VER=1.1.49
OXR_ZIP_SHA=21f0d7f24a993e68570def689afef65632df257c16b77fbe5f30596dafa4e4c4
OXR_DLL_SHA=a78dd17c2e6d723cb02b2a44a751b52b2050fdcc7f8e3fc203a7b9e5e3952622
CHEEKY_COMMIT=39bfc96214498e5e21cf861f0eb21f875697b428
CHEEKY_SHA=29e3a9e733cde730290d3056bc05fd6fe21e53965cd75e81476ec2c9dcc9d39c

sha() { sha256sum "$1" | cut -d' ' -f1; }
need() { [ "$(sha "$1")" = "$2" ] || { echo "::error::$1 does not match its pinned SHA-256"; exit 1; }; }
fetch() { curl -fsSL --retry 3 -o "$2" "$1"; }

# 1 compiler
TC="$WORK/$TC_NAME"
if [ ! -x "$TC/bin/x86_64-w64-mingw32-clang++" ]; then
    echo "== toolchain"
    fetch "https://github.com/mstorsjo/llvm-mingw/releases/download/20240619/$TC_NAME.tar.xz" "$WORK/tc.tar.xz"
    need "$WORK/tc.tar.xz" "$TC_SHA"
    tar -xJf "$WORK/tc.tar.xz" -C "$WORK" && rm "$WORK/tc.tar.xz"
fi

# 2 the mod and its host, with the distribution's MinGW-w64 GCC (win32 threads): the compiler the played builds are made with.
#   The llvm-mingw toolchain above builds the launcher and the Cheeky patch.
echo "== mod"
rm -rf "$WORK/mod" "$WORK/payload"
CC=x86_64-w64-mingw32-gcc-win32 CXX=x86_64-w64-mingw32-g++-win32 python3 "$ROOT/tools/build.py" --output "$WORK/mod"
mkdir -p "$WORK/payload/GoTVR"
cp "$WORK/mod/xinput1_4.dll" "$WORK/payload/"
cp "$WORK/mod/GoTVRHost.exe" "$WORK/payload/GoTVR/"
cp -r "$ROOT/mod/install/GoTVR/fonts" "$WORK/payload/GoTVR/"

# 3 the OpenXR loader, from the Khronos release
if [ ! -f "$WORK/openxr_loader.dll" ] || [ "$(sha "$WORK/openxr_loader.dll")" != "$OXR_DLL_SHA" ]; then
    echo "== OpenXR loader"
    fetch "https://github.com/KhronosGroup/OpenXR-SDK-Source/releases/download/release-$OXR_VER/openxr_loader_windows-$OXR_VER.zip" "$WORK/oxr.zip"
    need "$WORK/oxr.zip" "$OXR_ZIP_SHA"
    unzip -p "$WORK/oxr.zip" x64/bin/openxr_loader.dll > "$WORK/openxr_loader.dll" && rm "$WORK/oxr.zip"
fi
need "$WORK/openxr_loader.dll" "$OXR_DLL_SHA"
cp "$WORK/openxr_loader.dll" "$WORK/payload/GoTVR/"

# 4 the Cheeky patch (mod/src/third_party/cheeky-afw/BUILD.txt): the pinned upstream source with GoTVR's extension, checked bit for bit
if [ ! -f "$WORK/CheekyFoveatedDLSSRuntime.dll" ] || [ "$(sha "$WORK/CheekyFoveatedDLSSRuntime.dll")" != "$CHEEKY_SHA" ]; then
    echo "== Cheeky patch"
    C="$WORK/cheeky"; rm -rf "$C"; mkdir -p "$C/include"
    git init -q "$C/src"
    git -C "$C/src" fetch -q --depth 1 https://github.com/ClarkCheekyKent/CheekyFoveatedDLSS "$CHEEKY_COMMIT"
    git -C "$C/src" checkout -q FETCH_HEAD
    P="$ROOT/mod/src/third_party/cheeky-afw"
    git -C "$C/src" apply "$P/v0.6.3-gotvr-afw2.patch"
    cp "$P/host_afw_api.hpp" "$C/src/shared/host_afw_api.hpp"
    cp "$P/host_afw_context.hpp" "$C/src/src/host_afw_context.hpp"
    for h in Psapi Unknwn Windows Winternl; do ln -s "$TC/x86_64-w64-mingw32/include/$(echo $h | tr A-Z a-z).h" "$C/include/$h.h"; done   # upstream spells them the Windows way
    cat > "$C/tc.cmake" <<TCEOF
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_C_COMPILER $TC/bin/x86_64-w64-mingw32-clang)
set(CMAKE_CXX_COMPILER $TC/bin/x86_64-w64-mingw32-clang++)
set(CMAKE_RC_COMPILER $TC/bin/x86_64-w64-mingw32-windres)
set(CMAKE_FIND_ROOT_PATH $TC/x86_64-w64-mingw32)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
TCEOF
    cmake -S "$C/src" -B "$C/build" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$C/tc.cmake" -DCMAKE_BUILD_TYPE=Release \
        -DCHEEKY_BUILD_UEVR=ON -DCHEEKY_BUILD_STANDALONE=OFF \
        "-DCMAKE_CXX_FLAGS=-fms-extensions -isystem $C/include" "-DCMAKE_MODULE_LINKER_FLAGS=-static -Wl,--no-insert-timestamp" > "$C/configure.log" 2>&1 \
        || { tail -40 "$C/configure.log"; echo "::error::The Cheeky patch did not configure"; exit 1; }
    cmake --build "$C/build" --target CheekyFoveatedDLSSRuntime > "$C/build.log" 2>&1 \
        || { tail -60 "$C/build.log"; echo "::error::The Cheeky patch did not build"; exit 1; }
    cp "$(find "$C/build" -name CheekyFoveatedDLSSRuntime.dll | head -1)" "$WORK/CheekyFoveatedDLSSRuntime.dll"
    rm -rf "$C"
fi
need "$WORK/CheekyFoveatedDLSSRuntime.dll" "$CHEEKY_SHA"

# 5 the launcher, with everything above inside one exe
echo "== launcher"
[ -f "$ROOT/launcher/third_party/webview2/x64/WebView2Loader.dll" ] || python3 "$ROOT/tools/fetch_webview2.py"
rm -rf "$WORK/package"
python3 "$ROOT/tools/build_launcher.py" --compiler "$TC/bin" --output "$WORK/package" --payload "$WORK/payload" \
    --cheeky-runtime "$WORK/CheekyFoveatedDLSSRuntime.dll" --release-tag "$TAG" --release-commit "$COMMIT" --single-exe "$OUT/GoTVRLauncher.exe"

# 6 what the launchers already out there read
python3 - "$OUT" "$TAG" "$COMMIT" "$TITLE" <<'PYEOF'
import hashlib, json, sys, time
from pathlib import Path
out, tag, commit, title = Path(sys.argv[1]), sys.argv[2], sys.argv[3], sys.argv[4]
exe = (out / 'GoTVRLauncher.exe').read_bytes()
assert exe[:2] == b'MZ'
manifest = {'schema': 1, 'tag': tag, 'commit': commit, 'published': time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime()),
            'title': title[:200], 'asset': 'GoTVRLauncher.exe', 'size': len(exe), 'sha256': hashlib.sha256(exe).hexdigest()}
(out / 'latest.json').write_text(json.dumps(manifest, indent=1) + '\n', encoding='utf-8')
print(json.dumps(manifest, indent=1))
PYEOF
