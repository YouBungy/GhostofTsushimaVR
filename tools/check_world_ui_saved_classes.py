"""Check saved custom world-UI rows against both retail images without starting the game."""
import argparse
from pathlib import Path
import struct
import subprocess

from retail_game_profile import RetailGameProfile
import importlib.util

root = Path(__file__).resolve().parents[1]


def export_classes(executable, output):
    # Extract class IDs and addresses alone. No native instructions are executed.
    spec = importlib.util.spec_from_file_location("gotvr_pe", root / "tools/re/pe.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    image = module.PE(executable)
    table = next(s for s in image.sections if s["name"] == ".rdata")
    code = next(s for s in image.sections if s["name"] == ".text")
    image_data = image.d

    def code_offset(pointer):
        pos = pointer - image.imagebase - code["va"]
        return code["rptr"] + pos if 0 <= pos < code["rsz"] - 5 else None

    with output.open("w", encoding="ascii") as listing:
        for pos in range(32, table["rsz"] - 7, 8):
            raw = table["rptr"] + pos
            pointer = struct.unpack_from("<Q", image_data, raw)[0]
            method = code_offset(pointer)
            if method is None or image_data[method] != 0xb8 or image_data[method + 5] != 0xc3:
                continue
            class_id = struct.unpack_from("<I", image_data, method + 1)[0]
            if class_id >= 1352:
                continue
            table_shape = all(code_offset(p) is not None for p in struct.unpack_from("<5Q", image_data, raw - 32))
            print(table["va"] + pos - 32, class_id, int(table_shape), file=listing)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("june", type=Path)
    parser.add_argument("november", type=Path)
    parser.add_argument("--compiler", type=Path, required=True)
    parser.add_argument("--output", type=Path, default=root / "build/world-ui-saved-classes")
    args = parser.parse_args()
    if RetailGameProfile(args.june).updated or not RetailGameProfile(args.november).updated:
        parser.error("Provide the June executable first and the November executable second.")
    folder = args.output.absolute()
    folder.mkdir(parents=True, exist_ok=True)
    june, november = folder / "june.txt", folder / "november.txt"
    export_classes(args.june, june)
    export_classes(args.november, november)
    exe = folder / "world_ui_saved_class_test.exe"
    subprocess.run([args.compiler / "clang++.exe", "-std=c++17", "-O2", "-static",
                    root / "tools/world_ui_saved_class_test.cpp", "-o", exe], check=True)
    subprocess.run([exe, june, november], check=True)


if __name__ == "__main__":
    main()
