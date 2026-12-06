"""Regenerate the stereo particle shaders from the mod's HLSL using Microsoft DXC."""
from pathlib import Path
import argparse
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dxc", default="dxc")
    args = parser.parse_args()
    directory = Path(__file__).resolve().parents[1] / "mod" / "src"
    stages = (("spark", "gs_6_0"), ("rain", "gs_6_6"))
    with tempfile.TemporaryDirectory() as temp:
        for material, target in stages:
            source = directory / f"particle_{material}_phase.hlsl"
            compiled = Path(temp) / f"{material}.dxil"
            subprocess.run([args.dxc, "-T", target, "-E", "main", "-O3", "-Ges",
                            "-Fo", str(compiled), str(source)], check=True)
            data = compiled.read_bytes()
            rows = ["    " + ", ".join(f"0x{b:02x}" for b in data[n:n + 16]) + ","
                    for n in range(0, len(data), 16)]
            content = (f"// Generated from {source.name} by tools/build_particle_shaders.py.\n"
                       f"static constexpr unsigned char {material}PhaseShader[] = {{\n"
                       + "\n".join(rows) + "\n};\n")
            source.with_suffix(".inc").write_bytes(content.encode("ascii"))


if __name__ == "__main__":
    main()
