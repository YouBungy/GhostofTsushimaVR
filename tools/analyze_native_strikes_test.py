import copy
import struct
from analyze_native_strikes import analyze, PLAIN_HEAVY


def hit(seq, action, attack):
    record, definition, message = bytearray(288), bytearray(176), bytearray(288)
    struct.pack_into("<Q", record, 0x48, 0x2000)
    struct.pack_into("<Q", record, 0x58, 0x1000)
    struct.pack_into("<Q", record, 0x80, attack)
    struct.pack_into("<Q", definition, 0x88, attack)
    struct.pack_into("<Q", message, 0x48, 0x1000)
    struct.pack_into("<I", message, 0x90, 0x41)
    struct.pack_into("<f", message, 0x94, -20)
    return dict(kind=3, seq=seq, hero="1000", target="2000", messages=1, flags=0x41, damage=-20,
                binding_ok=True, component_root=0x408, component_slot=0x238, object68_offset=-1,
                object68_in_component=False, record_vtable_rva=0x1234,
                actor_stable=True, health_ok=True, definition_ok=True, actions_ok=True,
                health_before=100, health_after=80, record=record.hex(), definition=definition.hex(),
                message=message.hex(), tags=[], active=[dict(action="123", id=f"{action:016x}")])


header = dict(schema=1, record_bytes=288, definition_bytes=176, message_bytes=288)
rows = [header, hit(1, PLAIN_HEAVY, 5), hit(2, 0xC558A731906F1FE0, 7), hit(3, 0xC558A731906F1FE0, 7)]
assert analyze(rows)["capture_complete"]
# Repeated real blows use different de-duplication keys and asset allocations.
# Neither difference makes a different attack. Gameplay fields still must match.
relocated = copy.deepcopy(rows)
r, d = bytearray.fromhex(relocated[3]["record"]), bytearray.fromhex(relocated[3]["definition"])
struct.pack_into("<I", r, 0x34, 7)
for offset in (0x18, 0x20, 0x28, 0x30, 0x38, 0x40, 0x78):
    struct.pack_into("<Q", d, offset, 0x1ED1CA332A0 + offset)
relocated[3]["record"], relocated[3]["definition"] = r.hex(), d.hex()
assert analyze(relocated)["capture_complete"]
for field, offset in (("record", 0x30), ("record", 0x70), ("record", 0x80),
                      ("definition", 0x88), ("definition", 0x9C), ("definition", 0xA4)):
    changed = copy.deepcopy(relocated)
    data = bytearray.fromhex(changed[3][field]); data[offset] ^= 1
    changed[3][field] = data.hex()
    assert not analyze(changed)["capture_complete"], (field, offset)
for field, value in (("messages", 2), ("actor_stable", False), ("health_after", 100),
                     ("definition_ok", False), ("actions_ok", False), ("binding_ok", False), ("active", [])):
    bad = copy.deepcopy(rows)
    bad[2][field] = value
    assert not analyze(bad)["capture_complete"], field
bad = copy.deepcopy(rows)
bad[2]["active"].append(dict(action="999", id=f"{PLAIN_HEAVY:016x}"))
assert not analyze(bad)["capture_complete"]
assert not analyze(rows + [dict(drops=1)])["capture_complete"]
assert not analyze([header, hit(1, PLAIN_HEAVY, 7), hit(2, 0xC558A731906F1FE0, 7), hit(3, 0xC558A731906F1FE0, 7)])["capture_complete"]
for field, value in (("record", "00"), ("message", "00"), ("tags", ["aa"]), ("hero", "4000"), ("seq", 5), ("damage", -30)):
    bad = copy.deepcopy(rows)
    bad[2][field] = value
    try:
        analyze(bad)
        raise AssertionError(field)
    except ValueError:
        pass
print("native strike analyzer: complete control/thrust evidence, ambiguity/overflow/health/identity/byte rejection PASS")
