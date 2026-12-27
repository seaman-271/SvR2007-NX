"""Lists SvR 2007's D3D render/sampler state table with each setter's guest instructions.
usage: state_setters.py IMAGE GEN_DIR"""
import glob, re, struct, sys
img = open(sys.argv[1], "rb").read(); BASE = 0x82000000
TABLE, RENDER, SAMPLER = 0x8274DF78, 86, 20
body, cur = {}, None
for p in glob.glob(sys.argv[2] + "/*_recomp.*.cpp"):
    for line in open(p, errors="replace"):
        m = re.match(r"DEFINE_REX_FUNC\(sub_([0-9A-F]{8})\)", line)
        if m: cur = body.setdefault(int(m[1], 16), []); continue
        m = re.match(r"\s*// ([a-z][\w.]*( .*)?)$", line)
        if m and cur is not None: cur.append(m[1].strip())
for i in range(RENDER + SAMPLER):
    g, s, d = struct.unpack_from(">III", img, TABLE - BASE + 12 * i)
    kind, n = ("R", i) if i < RENDER else ("S", i - RENDER)
    print(f"{kind}{n:<3} {g:08X} {s:08X} {d:08X} | " + "; ".join(body.get(s, ["<no function>"])[:34]))
