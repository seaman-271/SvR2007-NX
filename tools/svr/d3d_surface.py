"""Which functions in [LO,HI) are called from outside it, by whom; which device-ish offsets each touches.
usage: d3d_surface.py GEN LO HI [HOOKS.txt]   (HOOKS: hex addresses already hooked, one a line)
Prints: entry points with outside callers, then the closure of unhooked library code they reach."""
import re, sys, pathlib, collections
gen, lo, hi = pathlib.Path(sys.argv[1]), int(sys.argv[2],16), int(sys.argv[3],16)
hooked = {int(x,16) for x in open(sys.argv[4]).read().split()} if len(sys.argv) > 4 else set()
fn = re.compile(r"^(?:DEFINE_REX_FUNC|REX_FUNC_IMPL|PPC_FUNC_IMPL|REX_FUNC)\((?:__imp__)?(\w+)\)")
call = re.compile(r"\b(?:__imp__)?sub_([0-9A-F]{8})\(ctx")
calls = collections.defaultdict(set); cur = None
for p in gen.glob("*.cpp"):
    for l in p.open(errors="replace"):
        m = fn.match(l)
        if m: cur = m[1]; continue
        if cur:
            for c in call.findall(l): calls[cur].add(int(c,16))
def addr(n):
    m = re.fullmatch(r"sub_([0-9A-F]{8})", n); return int(m[1],16) if m else 0
outside = collections.defaultdict(list)
for f, cs in calls.items():
    if lo <= addr(f) < hi: continue
    for c in cs:
        if lo <= c < hi: outside[c].append(f)
print(len(calls), "functions with calls;", len(outside), "library entry points called from outside")
for c in sorted(outside):
    print(f"{c:08X} {'H' if c in hooked else '-'} {len(outside[c]):4} {' '.join(sorted(x.replace('sub_','') for x in outside[c]))[:62]}")
if hooked:
    seen, st = set(), [c for c in outside if c not in hooked]
    while st:
        c = st.pop()
        if c in seen: continue
        seen.add(c); st += [d for d in calls.get(f"sub_{c:08X}", ()) if lo <= d < hi and d not in hooked]
    print("unhooked and reachable:", len(seen)); print(" ".join(f"{c:08X}" for c in sorted(seen)))
