"""Use the mod's reviewed native addresses for read-only retail-image fixtures."""
import hashlib
from pathlib import Path
import re
import struct


class RetailGameProfile:
    def __init__(self, executable):
        sources = Path(__file__).resolve().parents[1] / "mod" / "src"
        data = Path(executable).read_bytes()
        if len(data) < 64 or data[:2] != b"MZ":
            raise ValueError("Expected a Windows retail executable")
        header = struct.unpack_from("<I", data, 60)[0]
        if header + 12 > len(data) or data[header:header + 4] != b"PE\0\0":
            raise ValueError("Invalid PE header")
        self.stamp = struct.unpack_from("<I", data, header + 8)[0]
        self.sha256 = hashlib.sha256(data).hexdigest()
        profiles = re.findall(
            r'\bProfile\s+(\w+)\s*\{\s*(\d+)u,\s*"([^"]+)",\s*"([0-9a-f]{64})"\s*\}',
            (sources / "game_builds.h").read_text(encoding="utf-8"),
        )
        matches = [(name, version) for name, stamp, version, digest in profiles
                   if int(stamp) == self.stamp and digest == self.sha256]
        if len(matches) != 1 or matches[0][0] not in {"june2026", "november2026"}:
            raise ValueError("Executable is not one of the reviewed retail images")
        name, self.version = matches[0]
        self.updated = name == "november2026"
        pairs = re.findall(r'case\s+(0x[0-9a-fA-F]+):\s*return\s+(0x[0-9a-fA-F]+);',
                           (sources / "game_rvas.h").read_text(encoding="utf-8"))
        self._new = {int(old, 16): int(new, 16) for old, new in pairs}

    def rva(self, june_rva):
        if june_rva not in self._new:
            raise ValueError(f"Unreviewed native address 0x{june_rva:X}")
        return self._new[june_rva] if self.updated else june_rva
