# GoTVR launcher runtime

The launcher packages this NVIDIA DLSS Super Resolution component for local VR use. The **Latest DLSS override** switch selects the version bundled with GoTVR. This build pins **310.9.1**. It does not follow the newest upstream SDK automatically.

The launcher verifies the bundled bytes before installing them. It backs up the existing game runtime before replacement. Switch the override off and launch again to restore the backup. Flat launch and total uninstall also restore it. A file that already matched the bundle before first use is left alone. The override does not enable upscaling, change the game’s graphics settings or replace frame generation.

This component is distributed as part of GoTVR under the [NVIDIA license](NVIDIA-LICENSE.txt). It is excluded from any open-source license covering the mod. NVIDIA DLSS and the associated marks belong to NVIDIA Corporation.

[Upstream release](https://github.com/NVIDIA/DLSS/releases/tag/v310.9.1) · Windows x64 production runtime · SHA-256 `3975567b8943c53acce397f2b72380092f84f162d00b0d2c7d08a1025c563983`
