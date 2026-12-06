"""Generate the checked-in hat-part allowlist from an extracted metadata inventory.

Optional research utility; ordinary builds require neither the inventory nor game
assets. Input contains category and numeric part keys, never model payloads.
"""
import argparse,json
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('inventory',type=Path)
p.add_argument('--output',type=Path,default=Path(__file__).resolve().parents[1]/'mod/src/headwear_ids.h')
a=p.parse_args();inventory=json.loads(a.inventory.read_text())
hats={int(part['key'],16) for asset in inventory['assets'] if asset['category']=='headwear' for part in asset['parts']}
hidden={int(part['key'],16) for asset in inventory['assets'] if asset['category']=='hidden_head' for part in asset['parts']}
if not hats or not hidden or hats&hidden or any(k<=0 or k>=1<<64 for k in hats|hidden):raise ValueError('Missing, ambiguous or invalid headwear identifiers')
rows=[f'    0x{k:016x}ULL,' for k in sorted(hats)]
shadow_rows=[f'    0x{k:016x}ULL,' for k in sorted(hidden)]
a.output.write_text('''#pragma once
#include <algorithm>
#include <cstdint>
// Generated numeric mesh-part identifiers; no mesh/texture/game payload.
// Unknown equipment stays on its native hidden-head binding.
namespace headwear_ids {
inline constexpr uint64_t keys[]={
'''+ '\n'.join(rows)+'''
};
inline bool contains(uint64_t key){return std::binary_search(keys,keys+sizeof(keys)/sizeof(*keys),key);}
// Face/hair/mask parts are restored only in owned shadow views, never color.
inline constexpr uint64_t shadowKeys[]={
'''+ '\n'.join(shadow_rows)+'''
};
inline bool shadowContains(uint64_t key){return std::binary_search(shadowKeys,shadowKeys+sizeof(shadowKeys)/sizeof(*shadowKeys),key);}
}
''')
print(f'Generated {len(hats)} hat part IDs and {len(hidden)} shadow-only head/hair/mask IDs.')
