# Source dependencies

MinHook source and headers are distributed under their retained BSD license.
OpenXR headers are distributed under the retained Apache-2.0 license (their
headers also offer MIT). This small subset is sufficient to compile the mod
and host; no private handoff checkout or runtime binaries are required.
Upstream projects: https://github.com/TsudaKageyu/minhook and
https://github.com/KhronosGroup/OpenXR-SDK.

The launcher WebView2 loader is fetched separately with
`python tools/fetch_webview2.py`. The exact package URL, pinned version and
SHA-256 check are in that script. See docs/BUILDING.md for build commands.
