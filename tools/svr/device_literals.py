"""The device offsets device_layout.py does not reach: literals in code. Range map proven from SvR's code
(821E4838, 821E4AA8, 821E5338, 821DD940, 821DD640, 821DDC78, 821E5148, 821EAB50, 821EB100).
Fields SvR's XDK does not have (tiling's, exports') go past the end of its 0x5000-byte device.
usage: device_literals.py SRC [--apply]"""
import re, sys, pathlib
R = [(0x480,0x2AAB,-0x80),(0x2AB0,0x2ABF,-0x84),(0x2E24,0x2E27,-0x104),(0x2E28,0x2E3F,-0x100),(0x2E40,0x317B,-0xF8),
     (0x317C,0x336F,-0xFC),(0x3370,0x3373,0x5010-0x3370),(0x3374,0x33A3,-0x100),(0x3474,0x3477,-0x150),
     (0x34A8,0x34B3,0x5018-0x34A8),(0x34B4,0x35BB,-0x14C),(0x39D0,0x3A47,-0x560),(0x3A48,0x4083,-0x55C),
     (0x4098,0x409B,0x4E6C-0x4098),(0x412C,0x412F,0x5014-0x412C),(0x4140,0x4143,0x3B48-0x4140),
     (0x5404,0x541B,-0x5F8),(0x541C,0x5423,-0x5F4),(0x5438,0x543F,-0x5F0),(0x54A8,0x554B,0x5030-0x54A8),
     (0x56E4,0x56EB,0x50E0-0x56E4),(0x56F8,0x56FB,0x4FD8-0x56F8)]
def mv(v):
    for a,b,d in R:
        if a <= v <= b: return v+d
NOT = {0x1010,0x1300,0x2300,0x2320,0x12C0,0x3FFF,0x4000,0x3C00,0x3800,0x2000,0x3000,0x1000,0x5700,0x4C00}
FILES = sys.argv[3:] if len(sys.argv) > 3 else ["d3d/d3d_native_state.cpp","d3d/d3d_native.h","d3d/d3d.h","d3d/hooks/state.cpp","d3d/hooks/draw.cpp","d3d/hooks/device.cpp"]
src, apply = pathlib.Path(sys.argv[1]), sys.argv[2] == "--apply"
tok = re.compile(r"\b(0x[0-9A-F]{4}|1[0-9]{4}|2[0-3][0-9]{3})\b(?!u?\s*\))|\b(0x[0-9A-F]{4})\b(?=\))")
tok = re.compile(r"(?<![\w.])(0x[0-9A-F]{4}|1[0-9]{4}|2[0-3][0-9]{3})(?![\w.])")
for f in FILES:
    p = src/f; out=[]
    for n,l in enumerate(p.read_text().split("\n"),1):
        if "SvR 2007 (Katamari" in l or l.lstrip().startswith(("//","*","/*")): out.append(l); continue
        code, sep, com = l.partition("//")
        if '"' in code or "Dirty(" in code or "u64" in code and "SetQ" not in code: 
            if tok.search(code) and any(mv(int(t,0)) for t in tok.findall(code)): print(f"  SKIP {f}:{n}: {l.strip()[:120]}")
            out.append(l); continue
        ch=[]
        def s(m):
            v=int(m[1],0); r=None if v in NOT else mv(v)
            if r is None: return m[0]
            ch.append(f"{v:04X}->{r:04X}"); return f"0x{r:04X}"
        new=tok.sub(s,code)
        if ch: com=f" SvR 2007 (Katamari {', '.join(ch)})"+(";"+com if com and "katamari-nx:" not in com else ""); sep="//"; new=new.rstrip()+"  " if new.strip() else new; print(f"{f}:{n}: {' '.join(ch)} | {new.strip()[:90]}")
        out.append(new+sep+com)
    if apply: p.write_text("\n".join(out))
