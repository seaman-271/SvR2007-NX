"""Turn WWE-SVR2007-RECOMP's codegen config into this base's form.

usage: import_recomp_config.py RECOMP_DIR APP_DIR
The base's generator has a share_registers flag per function, not a share_register_functions list.
"""
import sys, tomllib, pathlib
src, app = map(pathlib.Path, sys.argv[1:3])
load = lambda n: tomllib.loads((src / "config" / n).read_text())
default, pointers, shared = load("default.toml"), load("pointer_funcs.toml"), load("share_registers.toml")
funcs = {}
for table in (default, pointers):
    for k, v in table.get("functions", {}).items():
        funcs.setdefault(int(k, 16), {}).update(v)
for a in shared["share_register_functions"]:
    funcs.setdefault(a, {})["share_registers"] = True

def val(v):
    if isinstance(v, bool): return str(v).lower()
    if isinstance(v, int): return f"0x{v:08X}"
    return '"%s"' % v
out = ["# From WWE-SVR2007-RECOMP's config/ by tools/svr/import_recomp_config.py. Do not edit by hand.", "[functions]"]
for a in sorted(funcs):
    body = ", ".join(f"{k} = {val(v)}" for k, v in funcs[a].items())
    out.append(f'"0x{a:08X}" = {{ {body} }}')
(app / "config/renut_funcs.toml").write_text("\n".join(out) + "\n")

hooks = ["# From WWE-SVR2007-RECOMP's config/default.toml by tools/svr/import_recomp_config.py."]
for h in default["midasm_hook"]:
    hooks.append("\n[[midasm_hook]]")
    for k, v in h.items():
        if k == "registers": s = "[" + ", ".join(f'"{r}"' for r in v) + "]"
        else: s = val(v)
        hooks.append(f"{k} = {s}")
(app / "config/renut_hooks.toml").write_text("\n".join(hooks) + "\n")
print(len(funcs), "functions,", sum("share_registers" in f for f in funcs.values()), "sharing,", len(default["midasm_hook"]), "hooks")
