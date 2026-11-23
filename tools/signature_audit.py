import re,sys,glob,pefile
"""Check every code signature in mod/src against the game executable's real bytes.
Run from the repository root:  python tools/signature_audit.py <path to GhostOfTsushima.exe>   (needs: pip install pefile)
Two wrong signatures (a missing REX prefix byte each) kept the frozen-lesson hooks from installing on 22 Nov 2026."""
EXE=sys.argv[1] if len(sys.argv)>1 else "GhostOfTsushima.exe"
pe=pefile.PE(EXE,fast_load=True); img=pe.get_memory_mapped_image()
files=sorted(glob.glob('mod/src/*.cpp')+glob.glob('mod/src/*.h')+glob.glob('mod/src/*.inc'))
src={f:open(f,'rb').read().decode('latin1') for f in files if 'afw_shader_cache' not in f}
consts={}
for f,s in src.items():
    for m in re.finditer(r'\b([A-Za-z_][A-Za-z0-9_]*)\s*=\s*(0x[0-9A-Fa-f]{4,8})\b',s): consts.setdefault(m.group(1),int(m.group(2),16))
def val(tok):
    tok=tok.strip()
    if tok.startswith('0x'): return int(tok,16)
    tok=tok.split('::')[-1]
    return consts.get(tok)
ok=bad=unk=0; bads=[]
# style A: {"name", rva, "hex"}
for f,s in src.items():
    for m in re.finditer(r'\{\s*"([^"]{2,90})"\s*,\s*([A-Za-z_:0-9x]+)\s*,\s*"((?:[0-9A-Fa-f?]{2} ?){4,})"\s*\}',s):
        rva=val(m.group(2));
        if rva is None or rva<0x1000 or rva>=len(img): unk+=1; continue
        toks=m.group(3).split(); good=all(t=='??' or img[rva+i]==int(t,16) for i,t in enumerate(toks))
        if good: ok+=1
        else: bad+=1; bads.append((f.split('/')[-1],m.group(1)[:50],hex(rva),' '.join('%02X'%b for b in img[rva:rva+len(toks)]),m.group(3)[:80]))
# style B: const u8 name[]={0x..,...}; ... memcmp(g_base+0xRVA, name
nb=0
for f,s in src.items():
    arrs=[(m.start(),m.group(1),[int(x,0) for x in re.findall(r'(0x[0-9A-Fa-f]{1,2}|\b\d{1,3}\b)',m.group(2))]) for m in re.finditer(r'(?:const\s+)?(?:u8|uint8_t|unsigned char)\s+([A-Za-z_][A-Za-z0-9_]*)\s*\[\s*\d*\s*\]\s*=\s*\{([^}]{8,600})\}',s)]
    for m in re.finditer(r'memcmp\(\s*(?:\(const void\s*\*\)\s*)?\(?\s*g_base\s*\+\s*([A-Za-z_:0-9x]+)\s*\)?\s*,\s*([A-Za-z_][A-Za-z0-9_]*)\s*,',s):
        rva=val(m.group(1)); cand=[x for x in arrs if x[1]==m.group(2) and x[0]<m.start()]
        if rva is None or not cand: unk+=1; continue
        arr=cand[-1][2]; nb+=1
        if bytes(img[rva:rva+len(arr)])==bytes(arr): ok+=1
        else: bad+=1; bads.append((f.split('/')[-1],'memcmp '+m.group(2),hex(rva),' '.join('%02X'%b for b in img[rva:rva+len(arr)]),' '.join('%02X'%b for b in arr)))
print('signatures matching the game exe:',ok,'| NOT matching:',bad,'| not resolvable by this script:',unk,'| memcmp-style checked:',nb)
for b in bads: print('BAD',b)
sys.exit(1 if bad else 0)
