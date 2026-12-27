"""Guest instructions of functions, or a list of a range. usage: fn.py GEN ADDR... | fn.py GEN --range LO HI"""
import glob, re, sys
body, cur = {}, None
for p in glob.glob(sys.argv[1] + "/*_recomp.*.cpp"):
    for l in open(p, errors="replace"):
        m = re.match(r"DEFINE_REX_FUNC\(sub_([0-9A-F]{8})\)", l)
        if m: cur = body.setdefault(int(m[1], 16), []); continue
        m = re.match(r"\s*// ([a-z][\w.]*( .*)?)$", l)
        if m and cur is not None: cur.append(m[1].strip())
if sys.argv[2] == "--range":
    lo, hi = (int(x, 16) for x in sys.argv[3:5])
    for a in sorted(a for a in body if lo <= a < hi):
        b = body[a]; calls = sorted({x.split("0x")[1].upper() for x in b if x.startswith("bl 0x")})
        off = sorted({int(x) for i in b for x in re.findall(r",(\d{4,5})\(r(?:3|2[0-9]|3[01])\)", i)})
        print(f"{a:08X} {len(b):4} calls {' '.join(calls[:9])} | dev {' '.join(hex(o) for o in off[:10])}")
else:
    for a in sys.argv[2:]: print(f"\n== {a}\n" + "; ".join(body.get(int(a, 16), ["<none>"])[:260]))
