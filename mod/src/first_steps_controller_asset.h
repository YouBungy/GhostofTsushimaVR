#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
#include <wrl/client.h>
#include "first_steps_controller_art.inc"
// This MIT-licensed inflater is already used by the launcher.
#include "../../launcher/third_party/miniz/miniz_tinfl.c"

namespace first_steps_controller_art {
inline const Mesh *find(unsigned model, unsigned hand) {
    for (const Mesh &mesh : meshes)
        if (mesh.model == model && mesh.hand == hand) return &mesh;
    return nullptr;
}
inline bool decode(const Block &block, std::vector<uint8_t> &raw) {
    std::vector<uint8_t> compressed;
    compressed.reserve(block.packed);
    uint32_t bits=0;
    unsigned available=0;
    for (unsigned chunk=0;chunk<block.count;++chunk) {
        for (const char *p=block.chunks[chunk];*p && *p!='=';++p) {
            const char c=*p;
            const int v=c>='A'&&c<='Z'?c-'A':c>='a'&&c<='z'?c-'a'+26:
                        c>='0'&&c<='9'?c-'0'+52:c=='+'?62:c=='/'?63:-1;
            if (v<0) return false;
            bits=(bits<<6)|static_cast<unsigned>(v);
            available+=6;
            if (available>=8) {
                available-=8;
                compressed.push_back(static_cast<uint8_t>(bits>>available));
            }
        }
    }
    if (compressed.size()!=block.packed) return false;
    raw.resize(block.raw);
    return tinfl_decompress_mem_to_mem(raw.data(),raw.size(),compressed.data(),compressed.size(),
                                      TINFL_FLAG_PARSE_ZLIB_HEADER)==raw.size();
}
}
