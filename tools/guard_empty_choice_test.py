"""Exercise the installed reaction hook's exact forwarding and no-match branch."""
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
source = (root / "mod/src/gotvr.cpp").read_text(encoding="utf-8")
begin = source.index("static void resolvePreparedChoice(")
hook = source[begin:source.index("\n}", begin) + 2]
header = r"""
#include <atomic>
#include <cassert>
#include <cstdint>
#include "game_layout.h"
using u8 = unsigned char;
static u8 game[GV_RVA(0xB1869E) + 2];
static u8 *g_base=game, *callSite;
static unsigned notices, calls;
static void logf(const char *) { ++notices; }
#define __builtin_return_address(index) callSite
struct Slots { int before, result[3], after; };
static Slots slots{135, {-1,-1,-1}, 246};
static u8 table, context, selected, scratch;
static bool expectChoice;
static void originalResolveChoice(u8 *t,void *c,u8 *r,void *out,void *s) {
    assert(t==&table && c==&context && s==&scratch && out==slots.result);
    assert(r==(expectChoice ? &selected : nullptr));
    ++calls;
    slots.result[2]=73;
}
"""
main = r"""
int main() {
    callSite=game+GV_RVA(0xB1869E);
    for(int pass=0;pass<2;pass++)
        resolvePreparedChoice(&table,&context,nullptr,slots.result,&scratch);
    assert(calls==0 && notices==1 && slots.result[0]==-1 && slots.result[1]==-1 && slots.result[2]==-1);
    expectChoice=true;
    resolvePreparedChoice(&table,&context,&selected,slots.result,&scratch);
    assert(calls==1 && slots.result[2]==73);
    callSite=game+GV_RVA(0xB1869E)-1;
    expectChoice=false;
    resolvePreparedChoice(&table,&context,nullptr,slots.result,&scratch);
    expectChoice=true;
    resolvePreparedChoice(&table,&context,&selected,slots.result,&scratch);
    assert(calls==3 && notices==1 && slots.before==135 && slots.after==246);
}
"""
with tempfile.TemporaryDirectory() as directory:
    source_path = Path(directory) / "guard_empty_choice.cpp"
    exe = source_path.with_suffix(".exe")
    source_path.write_text(header + hook + main, encoding="utf-8")
    subprocess.run([sys.argv[1], "-std=c++17", "-static", "-I", root / "mod/src", source_path, "-o", exe], check=True)
    subprocess.run([exe], check=True)
print("PASS: native guard selection preserves empty slots, valid guards and unrelated calls.")
