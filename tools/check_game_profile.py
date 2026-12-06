"""Check a GoTVR self-test DLL against a local retail image without starting the game."""
import argparse
import ctypes
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile


def image_stamp(path):
    with path.open("rb") as image:
        if image.read(2) != b"MZ":
            raise ValueError("Expected a Windows executable")
        image.seek(60)
        header = struct.unpack("<I", image.read(4))[0]
        image.seek(header)
        if image.read(4) != b"PE\0\0":
            raise ValueError("Invalid PE header")
        image.seek(header + 8)
        return struct.unpack("<I", image.read(4))[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dll", type=Path, help="DLL compiled with GOTVR_SELFTEST")
    parser.add_argument("game", type=Path, help="GhostOfTsushima.exe to map as data")
    parser.add_argument("--ini", type=Path, help="also verify a copy of the saved combat records")
    parser.add_argument("--child", action="store_true", help=argparse.SUPPRESS)
    args = parser.parse_args()
    if os.name != "nt":
        parser.error("The retail image check runs on Windows.")
    dll = args.dll.absolute()
    image = args.game.absolute()
    if args.child:
        module = ctypes.CDLL(str(dll))
        check = module.GoTVR_CheckGameImage
        check.argtypes = [ctypes.c_wchar_p]
        check.restype = ctypes.c_int
        return check(str(image))
    with tempfile.TemporaryDirectory(prefix="gotvr-image-check-") as folder:
        if args.ini:
            shutil.copyfile(args.ini, Path(folder) / "gotvr.ini")
        env = dict(os.environ, GOTVR_TEST_IMAGE_STAMP=str(image_stamp(image)))
        cmd = [sys.executable, str(Path(__file__).resolve()), str(dll), str(image), "--child"]
        proc = subprocess.run(cmd, cwd=folder, env=env, check=False)
        log = Path(folder) / "selftest.log"
        if log.is_file():
            for line in log.read_text(encoding="utf-8", errors="replace").splitlines():
                if "GAME PROFILE" in line or "mapped base=" in line or "FAIL" in line:
                    print(line)
        return proc.returncode


if __name__ == "__main__":
    sys.exit(main())
