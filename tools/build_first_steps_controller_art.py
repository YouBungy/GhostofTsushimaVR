"""Build the textured Oculus/Meta controller meshes from the same pinned WebXR package.

Usage: python tools/build_first_steps_controller_art.py assets-1.0.20.tgz
Requires NumPy and Pillow with the DDS writer. Normal game builds use the generated file.
"""
import base64
import hashlib
import io
import json
from pathlib import Path
import struct
import sys
import tarfile
import zlib

import numpy as np
from PIL import Image

from build_first_steps_models import DIGEST, NAMES, ROOT, transform

PROFILES = ("oculus-touch-v3", "meta-quest-touch-plus", "meta-quest-touch-pro",
            "oculus-touch", "oculus-touch-v2", "meta-quest-touch-plus-v2")
PARTS = {"thumbstick": 1, "touchpad": 1, "trigger": 2, "squeeze": 3, "grip_button": 3,
         "a_button": 4, "x_button": 4, "b_button": 5, "y_button": 5, "menu": 6}


def read_model(glb):
    length = struct.unpack_from("<I", glb, 12)[0]
    doc = json.loads(glb[20:20 + length])
    binary = glb[28 + length:]

    def accessor(index):
        a = doc["accessors"][index]
        view = doc["bufferViews"][a["bufferView"]]
        dtype = np.dtype({5121: "u1", 5123: "<u2", 5125: "<u4", 5126: "<f4"}[a["componentType"]])
        count = {"SCALAR": 1, "VEC2": 2, "VEC3": 3}[a["type"]]
        return np.ndarray((a["count"], count), dtype=dtype, buffer=binary,
                          offset=view.get("byteOffset", 0) + a.get("byteOffset", 0),
                          strides=(view.get("byteStride", dtype.itemsize * count), dtype.itemsize))

    vertices, triangles, materials = [], [], set()
    vertex_count = 0
    dtype = np.dtype([("position_part", "<i2", 4), ("normal", "i1", 4), ("uv", "<f2", 2)])
    assert dtype.itemsize == 16

    def walk(index, parent, part):
        nonlocal vertex_count
        node = doc["nodes"][index]
        world = parent @ transform(node)
        name = node.get("name", "").lower().replace("-", "_")
        part = next((value for key, value in PARTS.items() if name.startswith(key)), part)
        for primitive in doc["meshes"][node["mesh"]]["primitives"] if "mesh" in node else ():
            assert primitive.get("mode", 4) == 4
            attrs = primitive["attributes"]
            pos = accessor(attrs["POSITION"]) @ world[:3, :3].T + world[:3, 3]
            norm = accessor(attrs["NORMAL"]) @ np.linalg.inv(world[:3, :3])
            norm /= np.maximum(1e-10, np.linalg.norm(norm, axis=1, keepdims=True))
            packed = np.zeros(len(pos), dtype=dtype)
            coords = np.rint(pos * 10000)
            assert np.max(np.abs(coords)) < 32768
            packed["position_part"][:, :3] = coords
            packed["position_part"][:, 3] = part
            packed["normal"][:, :3] = np.rint(127 * norm)
            packed["uv"] = accessor(attrs["TEXCOORD_0"])
            vertices.append(packed.tobytes())
            faces = accessor(primitive["indices"]).reshape(-1).astype(np.uint32) + vertex_count
            assert len(faces) % 3 == 0 and faces.max() < 65536
            triangles.append(faces.astype("<u2").tobytes())
            vertex_count += len(pos)
            materials.add(primitive["material"])
        for child in node.get("children", ()):
            walk(child, world, part)

    for node in doc["scenes"][doc.get("scene", 0)]["nodes"]:
        walk(node, np.eye(4), 0)
    paints = set()
    for material in materials:
        mat = doc["materials"][material]["pbrMetallicRoughness"]
        texture = doc["textures"][mat["baseColorTexture"]["index"]]
        view = doc["bufferViews"][doc["images"][texture["source"]]["bufferView"]]
        start = view.get("byteOffset", 0)
        paints.add(binary[start:start + view["byteLength"]])
        assert mat.get("baseColorFactor", [1., 1., 1., 1.]) == [1., 1., 1., 1.]
    # The original left Rift has two differently named materials using exactly the same atlas.
    assert len(paints) == 1
    pixel_data = paints.pop()
    indices = b"".join(triangles)
    return b"".join(vertices) + indices, vertex_count, len(indices) // 2, pixel_data


def texture_mips(png):
    image = Image.open(io.BytesIO(png)).convert("RGB")
    width, height = image.size
    assert width == height and width & (width - 1) == 0
    levels = []
    while True:
        stream = io.BytesIO()
        image.save(stream, format="DDS", pixel_format="DXT1")
        dds = stream.getvalue()
        assert dds[84:88] == b"DXT1"
        pixels = dds[128:]
        assert len(pixels) == max(1, (image.width + 3)//4) * max(1, (image.height + 3)//4) * 8
        levels.append(pixels)
        if image.width == 1:
            break
        image = image.resize((image.width//2, image.height//2), Image.Resampling.LANCZOS)
    return width, len(levels), b"".join(levels)


def encode(name, data, lines):
    packed = zlib.compress(data, 9)
    encoded = base64.b64encode(packed).decode("ascii")
    lines.append(f"static constexpr const char *{name}[] = {{")
    for i in range(0, len(encoded), 1024):
        lines.append(f'"{encoded[i:i+1024]}",')
    lines.append("};")
    return f"{{{len(data)}, {len(packed)}, {name}, {len(range(0,len(encoded),1024))}}}"


def main(path):
    assert base64.b64encode(hashlib.sha512(Path(path).read_bytes()).digest()).decode() == DIGEST
    lines = ["// Generated from the original WebXR controller geometry, authored normals, UVs and base-color maps.",
             "// See mod/licenses/WebXR-Input-Profiles-LICENSE.txt.", "#pragma once", "namespace first_steps_controller_art {",
             "struct Block {unsigned raw, packed; const char *const *chunks; unsigned count;};",
             "struct Skin {unsigned width, levels; Block data;};",
             "struct Mesh {unsigned model, hand, vertices, indices, skin; Block data;};"]
    textures, skins, meshes = {}, [], []
    with tarfile.open(path) as archive:
        def get(name):
            return archive.extractfile("package/dist/profiles/" + name).read()
        for profile in PROFILES:
            doc = json.loads(get(profile + "/profile.json"))
            for hand, side in enumerate(("left","right")):
                layout = doc["layouts"][side]
                geo, nvertices, nindices, png = read_model(get(profile + "/" + layout["assetPath"]))
                key = hashlib.sha256(png).digest()
                if key not in textures:
                    textures[key] = len(skins)
                    w, levels, pixels = texture_mips(png)
                    block = encode("skin" + str(len(skins)), pixels, lines)
                    skins.append(f"{{{w},{levels},{block}}}")
                block = encode("mesh" + str(len(meshes)), geo, lines)
                meshes.append(f"{{{NAMES.index(profile)},{hand},{nvertices},{nindices},{textures[key]},{block}}}")
    lines += ["static constexpr Skin skins[] = {", ",\n".join(skins), "};",
              "static constexpr Mesh meshes[] = {", ",\n".join(meshes), "};", "}"]
    out = ROOT/"mod/src/first_steps_controller_art.inc"
    out.write_text("\n".join(lines)+"\n", encoding="ascii")
    print(f"{len(meshes)} native controller meshes, {len(skins)} distinct full-resolution skins, {out.stat().st_size} source bytes.")


if __name__ == "__main__":
    main(sys.argv[1])
