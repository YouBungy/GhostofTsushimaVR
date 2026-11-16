"""Build and run offline combat checks; optionally compile an uninstalled candidate DLL.

Requires llvm-mingw and the handoff's MinHook/OpenXR headers. Never loads the game,
starts a simulator, edits settings, or copies a binary into the game directory.
"""
import argparse
import os
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--compiler", type=Path, required=True, help="llvm-mingw bin directory")
parser.add_argument("--deps", type=Path, required=True, help="handoff deps directory")
parser.add_argument("--candidate", action="store_true", help="also compile production DLL into build only")
parser.add_argument("--candidate-output", type=Path, help="separate candidate path; keeps the current test build intact")
args = parser.parse_args()
compiler, deps = args.compiler.resolve(), args.deps.resolve()
build = root / "build"
build.mkdir(exist_ok=True)
env = os.environ.copy()
env["TEMP"] = env["TMP"] = str(build)
cc, cxx = compiler / "clang.exe", compiler / "clang++.exe"
mh = deps / "minhook"
includes = [f"-I{mh / 'include'}", f"-I{deps / 'openxr' / 'include'}"]


def run(*command, cwd=root):
    subprocess.run([str(x) for x in command], cwd=cwd, env=env, check=True)


run(cxx, "-std=c++17", "-static", root / "tools/scene_transition_test.cpp", "-o", build / "scene_transition_test.exe")
run(build / "scene_transition_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/bow_reach_test.cpp", "-o", build / "bow_reach_test.exe")
run(build / "bow_reach_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/host_image_leases_test.cpp", "-o", build / "host_image_leases_test.exe")
run(build / "host_image_leases_test.exe", cwd=build)
run(sys.executable, root / "tools/cinematic_composition_test.py", "--compiler", args.compiler)
run(cxx, "-std=c++17", "-static", root / "tools/scripted_activity_test.cpp", "-o", build / "scripted_activity_test.exe")
run(build / "scripted_activity_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/world_ui_frame_test.cpp", "-o", build / "world_ui_frame_test.exe")
run(build / "world_ui_frame_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/particle_basis_test.cpp", "-o", build / "particle_basis_test.exe")
run(build / "particle_basis_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/celestial_projection_test.cpp", "-o", build / "celestial_projection_test.exe")
run(build / "celestial_projection_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/native_motion_history_test.cpp", "-o", build / "native_motion_history_test.exe")
run(build / "native_motion_history_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/shadow_pair_policy_test.cpp", "-o", build / "shadow_pair_policy_test.exe")
run(build / "shadow_pair_policy_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/native_glyph_probe_test.cpp", "-o", build / "native_glyph_probe_test.exe")
run(build / "native_glyph_probe_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/gesture_test.cpp", "-o", build / "gesture_test.exe")
run(build / "gesture_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/activity_diagnostics_test.cpp", "-o", build / "activity_diagnostics_test.exe")
run(build / "activity_diagnostics_test.exe", cwd=build)
run(cxx, "-std=c++17", "-O2", "-static", includes[1], root / "tools/xr_pose_menu_test.cpp",
    "-ld3d12", "-ldxgi", "-ldxguid", "-luuid", "-lshell32", "-ladvapi32", "-lgdi32", "-lgdiplus",
    "-o", build / "xr_pose_menu_test.exe")
run(build / "xr_pose_menu_test.exe", cwd=build)

objects = []
for source in ("buffer", "hook", "trampoline", "hde/hde64"):
    obj = build / (Path(source).name + ".o")
    run(cc, "-O2", "-c", mh / "src" / (source + ".c"), includes[0], "-o", obj)
    objects.append(obj)
run(cxx, "-std=c++17", root / "tools/combat_policy_test.cpp", "-o", build / "combat_policy_test.exe")
run(build / "combat_policy_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/locomotion_action_test.cpp", "-o", build / "locomotion_action_test.exe")
run(build / "locomotion_action_test.exe", cwd=build)
run(cxx, "-std=c++17", root / "tools/movement_policy_test.cpp", "-o", build / "movement_policy_test.exe")
run(build / "movement_policy_test.exe", cwd=build)
run(cxx, "-std=c++17", root / "tools/presentation_policy_test.cpp", "-o", build / "presentation_policy_test.exe")
run(build / "presentation_policy_test.exe", cwd=build)
run(cxx, "-std=c++17", root / "tools/body_policy_test.cpp", "-o", build / "body_policy_test.exe")
run(build / "body_policy_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/camera_height_test.cpp", "-o", build / "camera_height_test.exe")
run(build / "camera_height_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/hud_overlay_policy_test.cpp", "-o", build / "hud_overlay_policy_test.exe")
run(build / "hud_overlay_policy_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/letterbox_policy_test.cpp", "-o", build / "letterbox_policy_test.exe")
run(build / "letterbox_policy_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/spine_follow_test.cpp", "-o", build / "spine_follow_test.exe")
run(build / "spine_follow_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/posture_level_test.cpp", "-o", build / "posture_level_test.exe")
run(build / "posture_level_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/roll_body_test.cpp", "-o", build / "roll_body_test.exe")
run(build / "roll_body_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/planted_body_test.cpp", "-o", build / "planted_body_test.exe")
run(build / "planted_body_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", "-I" + str(root / "mod/src"), root / "tools/shared_open_retry_test.cpp", "-o", build / "shared_open_retry_test.exe")
run(build / "shared_open_retry_test.exe", cwd=build)
run(cxx, "-std=c++17", "-O2", "-static", "-I" + str(root / "mod/src"), root / "tools/afw_palm_rescue_test.cpp", "-o", build / "afw_palm_rescue_test.exe")
run(build / "afw_palm_rescue_test.exe", cwd=build)
run(cxx, "-std=c++17", "-O2", "-static", "-I" + str(root / "mod/src"), root / "tools/afw_fresh_hand_test.cpp", "-o", build / "afw_fresh_hand_test.exe")
run(build / "afw_fresh_hand_test.exe", cwd=build)
run(cxx, "-std=c++17", "-O2", "-static", "-I" + str(root / "mod/src"), root / "tools/afw_stale_test.cpp", "-o", build / "afw_stale_test.exe")
run(build / "afw_stale_test.exe", cwd=build)
run(cxx, "-std=c++17", "-O2", "-static", "-I" + str(root / "mod/src"), root / "tools/afw_live_policy_test.cpp", "-o", build / "afw_live_policy_test.exe")
run(build / "afw_live_policy_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/body_render_trace_test.cpp", "-o", build / "body_render_trace_test.exe")
run(build / "body_render_trace_test.exe", cwd=build)
run(cxx, "-std=c++17", root / "tools/hand_ik_test.cpp", "-o", build / "hand_ik_test.exe")
run(build / "hand_ik_test.exe", cwd=build)
run(cxx, "-std=c++17", root / "tools/pose_blend_test.cpp", "-o", build / "pose_blend_test.exe")
run(build / "pose_blend_test.exe", cwd=build)
run(cxx, "-std=c++17", "-O2", "-static", root / "tools/pose_hierarchy_test.cpp", "-o", build / "pose_hierarchy_test.exe")
run(build / "pose_hierarchy_test.exe", cwd=build)
run(cxx, "-std=c++17", root / "tools/grip_relative_test.cpp", "-o", build / "grip_relative_test.exe")
run(build / "grip_relative_test.exe", cwd=build)
run(cxx, "-std=c++17", root / "tools/sword_tracking_test.cpp", "-o", build / "sword_tracking_test.exe")
run(build / "sword_tracking_test.exe", cwd=build)
run(cxx, "-std=c++17", root / "tools/tracking_sample_test.cpp", "-o", build / "tracking_sample_test.exe")
run(build / "tracking_sample_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/render_tracking_test.cpp", "-o", build / "render_tracking_test.exe")
run(build / "render_tracking_test.exe", cwd=build)
run(cxx, "-std=c++17", "-static", root / "tools/blow_grip_test.cpp", "-o", build / "blow_grip_test.exe")
run(build / "blow_grip_test.exe", cwd=build)
run(cxx, "-std=c++17", root / "tools/render_bridge_test.cpp", "-ladvapi32", "-o", build / "render_bridge_test.exe")
run(build / "render_bridge_test.exe", cwd=build)
common = ["-std=c++17", "-w", "-fno-exceptions", "-fno-rtti", *includes,
          "-shared", "-static", root / "mod/src/gotvr.cpp", *objects,
          "-lbcrypt", "-ldxgi", "-ldxguid", "-luuid"]
run(cxx, "-O1", "-DGOTVR_SELFTEST", *common, "-o", build / "gotvr_selftest.dll")
run(cc, root / "tools/combat_checks.c", "-o", build / "combat_checks.exe")
run(build / "combat_checks.exe", cwd=build)
# Profile-specific A/B defaults can silently disable accepted input repairs.
# Exercise the actual isolated mapper too, using a separate DLL/log directory.
isolated_checks = build / "isolated_combat_checks"
isolated_checks.mkdir(exist_ok=True)
run(cxx, "-O1", "-DGOTVR_SELFTEST", "-DGOTVR_ISOLATED_VR_TEST", *common,
    "-o", isolated_checks / "gotvr_selftest.dll")
run(build / "combat_checks.exe", cwd=isolated_checks)
if args.candidate:
    output = args.candidate_output.resolve() if args.candidate_output else build / "xinput1_4.dll"
    output.parent.mkdir(parents=True, exist_ok=True)
    run(cxx, "-O2", *common, root / "mod/src/exports.def", "-o", output)
    print(f"Candidate compiled into {output}; NOT installed.")
