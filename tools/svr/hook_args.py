"""Each bound hook's C++ parameters against the argument registers SvR's own function reads before writing them (its callees'
reads through tail calls and first calls followed one level). usage: hook_args.py GEN HOOKS_DIR"""
import re, sys, glob, pathlib
gen, hooks = sys.argv[1], pathlib.Path(sys.argv[2])
bound = {}
src = "\n".join(p.read_text() for p in sorted(hooks.glob("*.cpp")))
for a, f in re.findall(r"^BANJO_RENUT_HOOK\(sub_(\w+), (\w+)\)", src, re.M): bound[a] = f
body = {}
for p in glob.glob(gen + "/*_recomp.*.cpp"):
    name = None
    for l in open(p, errors="replace"):
        m = re.match(r"DEFINE_REX_FUNC\(sub_(\w+)\)", l)
        if m: name = m[1]; body[name] = []
        elif name: body[name].append(l)
sys.path.insert(0, str(pathlib.Path(__file__).parent))
def asm(n):
    for l in body.get(n, []):
        m = re.match(r"\s*// ([a-z][\w.]*)(?: (.*))?$", l)
        if m: yield m[1], (m[2] or "").strip()
def reads(n, depth=0):
    """registers live on entry, straight line until the first call that is not a register-save helper"""
    seen, written = set(), set()
    for op, args in asm(n):
        regs = re.findall(r"\b([rf]\d+)\b", args)
        if op in ("b", "bl", "bctr", "bctrl"):
            t = re.search(r"0x82([0-9a-f]{6})", args)
            t = "82" + t[1].upper() if t else None
            if t and t.startswith("8255F3") or t and t.startswith("8255F2"): continue
            if t in body and depth < 2 and t != n: seen |= {r for r in reads(t, depth + 1) if r not in written}
            if op != "b" or t in body: written |= {f"r{i}" for i in range(3, 13)} | {f"f{i}" for i in range(14)}
            continue
        store = op.startswith("st") or op.startswith("cmp") or op.startswith("fcmp") or op in ("mtctr", "mtlr", "dcbt", "dcbf", "dcbst")
        src_r = regs if store else regs[1:]
        if op.startswith("rlwimi") or op.startswith("rldimi"): src_r = regs
        if op == "stwu" or op == "std" or op == "stfd":  # home-area spills of varargs do count as reads
            pass
        seen |= {r for r in src_r if r not in written}
        if not store and regs: written.add(regs[0])
    return {r for r in seen if (r[0] == "r" and 3 <= int(r[1:]) <= 10) or (r[0] == "f" and 1 <= int(r[1:]) <= 13)}
bad = 0
for a, f in sorted(bound.items()):
    m = re.search(r"\b" + f + r"\(([^;{]*?)\)\s*\{", src, re.S)
    if not m: continue
    ps = [re.sub(r"/\*.*?\*/", "", x).strip() for x in re.sub(r"//.*", "", m[1]).split(",") if x.strip()]
    want, g, fl = set(), 3, 1
    for x in ps:
        if re.match(r"(double|float|f32|f64)\b", x): want.add(f"f{fl}"); fl += 1
        else:
            if g <= 10: want.add(f"r{g}")
            g += 1
    got = reads(a)
    extra = sorted(got - want, key=lambda r: (r[0], int(r[1:])))
    miss = sorted(want - got, key=lambda r: (r[0], int(r[1:])))
    if extra or miss: bad += 1; print(f"{a} {f}: SvR reads {' '.join(extra) or '-'} that the hook does not take; hook takes {' '.join(miss) or '-'} not seen read")
print(len(bound), "bound,", bad, "to look at")
