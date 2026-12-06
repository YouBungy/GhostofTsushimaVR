#include <cassert>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <unordered_map>
#include <vector>
#include "../mod/src/world_ui_saved_class.h"

using Address = std::uint32_t;
struct Rows {
    std::unordered_map<Address, int> ids;
    std::vector<Address> concrete;
    explicit Rows(const char *file) {
        std::ifstream in(file);
        Address address;
        int id, isTable;
        while (in >> address >> id >> isTable) {
            assert(ids.emplace(address, id).second);
            if (isTable) concrete.push_back(address);
        }
        assert(in.eof() && !concrete.empty());
    }
    int at(Address rva) const {
        const auto i = ids.find(rva);
        return i == ids.end() ? -1 : i->second;
    }
};
static void check(const Rows &saved, const Rows &active, bool november) {
    using namespace world_ui_saved_class;
    const auto validate = [&](Address rva, int id) -> std::uint64_t {
        return id >= 0 && active.at(rva) == id ? rva : 0;
    };
    std::unordered_map<Address, Address> distinct;
    for (Address rva : saved.concrete) {
        const int id = saved.at(rva);
        const Address other = otherBuild(rva, november);
        assert(other && active.at(other) == id);
        assert(otherBuild(other, !november) == rva);
        assert(distinct.emplace(other, rva).second);
        assert(resolve(rva, id, november, validate) == (validate(rva, id) ? rva : other));
        assert(!resolve(rva, 1352, november, validate));
        assert(!resolve(rva + 1, id, november, validate));
    }
    for (Address rva : active.concrete)
        assert(resolve(rva, active.at(rva), november, validate) == rva);
    unsigned positions = 0;
    for (const auto &r : spans) {
        for (Address offset = 0; offset <= r.end - r.june; offset += 8) {
            const auto a = (november ? r.june : r.november) + offset;
            const auto b = (november ? r.november : r.june) + offset;
            assert(saved.at(a) == active.at(b));
            ++positions;
        }
    }
    assert(!resolve(0xffffffff, 54, november, validate));
    assert(!resolve(0, 54, november, validate));
    assert(!resolve(0x12345u, -1, november, validate));
    std::printf("%s: %zu distinct custom-class tables, %u aligned slots, original and current input, wrong-ID, unaligned and unmapped negatives PASS\n",
                november ? "November" : "June", distinct.size(), positions);
}
int main(int argc, char **argv) {
    if (argc != 3) return 2;
    const Rows june(argv[1]), november(argv[2]);
    check(june, november, true);
    check(november, june, false);
}
