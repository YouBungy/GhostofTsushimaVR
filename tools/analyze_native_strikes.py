"""Validate flat native-strike evidence; never edits an INI or installs/replays attacks."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct

THRUST = {0xC558A731906F1FE0, 0x467E6367E4EE86E0}
PLAIN_HEAVY = 0x9600081C23BEC5CA


def attack_signature(record, definition, tags):
    # HitProc 0x850529..585 uses record+34 as a per-target duplicate-hit key,
    # not attack identity. The copied definition contains relocated asset
    # pointers. Compare the fields read by message construction instead:
    # 0x84B22C/248 consume definition+88/A4; 0x8513BF passes +9C onward.
    # Keep the complete original bytes in the capture for replay review.
    payload = (record[0x30:0x34] + record[0x70:0x78] + record[0x80:0x88]
               + definition[0x88:0x90] + definition[0x9C:0xA0]
               + definition[0xA4:0xA8]
               + b"".join(struct.pack("<Q", x) for x in tags))
    return hashlib.sha256(payload).hexdigest()


def analyze(rows):
    if not rows or rows[0] != dict(schema=1, record_bytes=288, definition_bytes=176, message_bytes=288):
        raise ValueError("Missing/unsupported capture header")
    previous = 0
    lost = 0
    valid = []
    rejected = []
    for row in rows[1:]:
        if "drops" in row:
            lost = max(lost, int(row["drops"]))
            continue
        seq = int(row["seq"])
        if seq != previous + 1:
            raise ValueError("Missing or reordered native events")
        previous = seq
        if row["kind"] != 3:
            continue
        reasons = []
        record, definition, message = (bytes.fromhex(row[k]) for k in ("record", "definition", "message"))
        if tuple(map(len, (record, definition, message))) != (288, 176, 288):
            raise ValueError("Incomplete native byte capture")
        tags = [int(x, 16) for x in row["tags"]]
        if not 0 <= len(tags) <= 32 or any(not 0 <= x < 2**64 for x in tags):
            raise ValueError("Invalid native tags")
        if struct.unpack_from("<i", record, 0xF8)[0] != len(tags):
            raise ValueError("Tag count does not match record")
        for key, offset in (("target", 0x48), ("hero", 0x58)):
            if int(row[key], 16) != struct.unpack_from("<Q", record, offset)[0]:
                raise ValueError("Actor identity does not match native record")
        flags = int(row["flags"])
        if row["messages"] != 1:
            reasons.append("missing or ambiguous composed message")
        elif (struct.unpack_from("<I", message, 0x90)[0] != flags
              or struct.unpack_from("<Q", message, 0x48)[0] != int(row["hero"], 16)):
            raise ValueError("Composed message does not match captured attacker/flags")
        if not row["actor_stable"] or not row["health_ok"] or not row["definition_ok"]:
            reasons.append("actor, health or definition unavailable")
        if not row["actions_ok"]:
            reasons.append("action snapshot unavailable")
        if not row["binding_ok"] or row["component_root"] != 0x408 or not 0 <= row["component_slot"] < 0x800 or row["component_slot"] % 8 or not 0 < row["record_vtable_rva"] < 0x4000000:
            reasons.append("native pointer rebinding unavailable")
        object68 = struct.unpack_from("<Q", record, 0x68)[0]
        limit = 0x1000 if row["object68_in_component"] else 0x8000
        if object68 and (not 0 <= row["object68_offset"] < limit or row["object68_offset"] % 8):
            reasons.append("native attack object cannot be rebound")
        numbers = [row[x] for x in ("health_before", "health_after", "damage")]
        if not all(math.isfinite(x) for x in numbers):
            raise ValueError("Nonfinite health/damage")
        if row["messages"] == 1 and not math.isclose(struct.unpack_from("<f", message, 0x94)[0], row["damage"], rel_tol=1e-6, abs_tol=1e-6):
            raise ValueError("Composed damage does not match native bytes")
        if flags & 0x41 != 0x41 or flags & 0x64000000 or not -5000 < row["damage"] < -.5:
            reasons.append("not an ordinary damaging native hit")
        if row["health_before"] - row["health_after"] <= .5:
            reasons.append("no independently observed health loss")
        actions = [int(a["id"], 16) for a in row["active"]]
        known = [a for a in actions if a in THRUST or a == PLAIN_HEAVY]
        if len(known) != 1:
            reasons.append("missing or ambiguous attack action at hit entry")
        if reasons:
            rejected.append(dict(seq=seq, reasons=reasons))
            continue
        attack = struct.unpack_from("<Q", record, 0x80)[0]
        if attack in (0, 2**64-1):
            rejected.append(dict(seq=seq, reasons=["invalid hit attack identifier"]))
            continue
        # Pointer/position fields change each hit. Compare semantic payload, not
        # heap addresses or contact location. Keep original capture for review.
        signature = attack_signature(record, definition, tags)
        valid.append(dict(seq=seq, category="thrust" if known[0] in THRUST else "plain_heavy",
                          action_id=f"{known[0]:016x}", attack_id=f"{attack:016x}", signature=signature,
                          component_root=row["component_root"], component_slot=row["component_slot"],
                          object68_offset=row["object68_offset"], object68_in_component=row["object68_in_component"], record_vtable_rva=row["record_vtable_rva"],
                          health_loss=row["health_before"]-row["health_after"]))
    thrust = [x for x in valid if x["category"] == "thrust"]
    controls = [x for x in valid if x["category"] == "plain_heavy"]
    groups = {}
    for x in thrust:
        groups[x["signature"]] = groups.get(x["signature"], 0) + 1
    distinct = bool(thrust and controls and any(x["signature"] not in {c["signature"] for c in controls} for x in thrust))
    complete = not lost and bool(controls) and any(n >= 2 for n in groups.values()) and distinct
    return dict(capture_complete=complete, dropped=lost, thrust_hits=len(thrust), control_hits=len(controls),
                distinct_native_payload=distinct, valid=valid, rejected=rejected,
                limit="Completeness establishes repeated native attack identity and damage, not byte-for-byte equality, replay safety or a headset pass. Review pointer rebinding and attack semantics before use.")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("capture", type=Path)
    a = p.parse_args()
    try:
        report = analyze([json.loads(line) for line in a.capture.read_text().splitlines() if line.strip()])
    except (ValueError, KeyError, TypeError, struct.error) as e:
        p.exit(2, f"Invalid capture: {e}\n")
    print(json.dumps(report, indent=2))
    return 0 if report["capture_complete"] else 2


if __name__ == "__main__":
    raise SystemExit(main())
