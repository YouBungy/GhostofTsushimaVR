# Releases and updates

Players download one file, `GoTVRLauncher.exe`, from the repository's Releases page. It
carries the launcher UI, the mod (`xinput1_4.dll`, `GoTVRHost.exe`, the OpenXR loader),
the Cheeky patch and the licences, and unpacks them on first start. Nothing else has to
be downloaded to install GoTVR.

## How a release is made

`.github/workflows/release.yml` runs on every push to `main` that touches the mod, the
launcher or the build (pushes that only change `docs/`, Markdown files, `ui-kit/` or
`re/` do not publish). It runs `tools/ci_release.sh`, which

1. downloads the pinned llvm-mingw toolchain and checks its SHA-256,
2. builds the mod and its host (`tools/build.py`) with Ubuntu's MinGW-w64 GCC, the
   compiler the played builds are made with (needs `g++-mingw-w64-x86-64-win32`, and
   `ninja-build` for step 4),
3. takes `openxr_loader.dll` from the pinned Khronos OpenXR-SDK release (checked),
4. builds the Cheeky patch from the pinned upstream commit plus
   `mod/src/third_party/cheeky-afw/` and requires the known SHA-256 bit for bit,
5. builds the single-file launcher with all of that inside,
6. writes `latest.json` (tag, commit, size and SHA-256 of the exe),

and publishes both files as release `build-<run number>`, marked as the latest release.
The toolchain, the loader and the Cheeky patch are cached between runs.

Run it by hand from the Actions tab ("Run workflow") to publish without a new commit.
To build the same thing locally on Linux:

```sh
sh tools/ci_release.sh /tmp/gotvr-work /tmp/gotvr-out build-local "$(git rev-parse HEAD)"
```

No executable is ever committed; releases are the only place binaries live.

## How a launcher updates

On start the launcher asks GitHub for `releases/latest/download/latest.json` (one request,
nothing about the PC is sent). If the SHA-256 there differs from its own file it shows
"A new GoTVR release is out". **Update now** downloads the release's `GoTVRLauncher.exe`,
checks size and SHA-256 against `latest.json`, renames the running exe to
`GoTVRLauncher.exe.old`, puts the new one in its place and starts it; the `.old` file is
removed by the new launcher. A download that does not match is discarded and nothing changes.

The mod in the game folder is not replaced by the launcher update itself. The new
launcher sees that the game folder holds different mod files than its own and offers
**Install this launcher's mod** (previous files go to `GoTVR\backups`, settings are kept).

Only `github.com` and GitHub's release-asset hosts are contacted (`launcher/src/net.h`).
The repository must be public for this to work: release files of a private repository
cannot be downloaded without signing in, and the launcher then reports that no release
has been published. The repository the launcher reads is `update::kRepo` in
`launcher/src/update.h`.

Windows may show a SmartScreen warning for a freshly downloaded `GoTVRLauncher.exe`,
because the file is not code-signed. Updates applied by the launcher itself do not
trigger it.
