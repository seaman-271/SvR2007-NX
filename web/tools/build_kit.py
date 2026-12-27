#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""The installer's kit (web/site/kit/): what the page needs to compile and link the game in the browser, with nothing of the
game in it.

  python3 web/tools/build_kit.py PARTS SOURCES TREE_LIST

PARTS       port/ (the port's own compiled objects, without the three shader files), lib/ (devkitPro's libraries), clang/ (Clang's
            headers), llvm.gz (Clang and LLD in WebAssembly, from the PathofRadiance-NX installer), game.prof (the speed profile),
            precomputed/ (the lists that some Python steps make), lld.ld, lld.args, kit_cmds.txt (the native build's commands), heads.json (the headers the game's files read), renut.nacp
SOURCES     a copy of the project, as those commands and headers name it
TREE_LIST   the files that the code generator and tools/post_codegen.py read
Writes link.bin (objects, libraries), code.bin (headers), tree.bin and kit.json: gzip files of a table and the files' bytes."""
import gzip, hashlib, json, os, re, shlex, struct, subprocess, sys
parts, src, tree_list = sys.argv[1:4]
root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); out = os.path.join(root, 'web/site/kit')
os.makedirs(out, exist_ok=True)
read = lambda p: open(p, 'rb').read()
manifest = {}

def write(name, data, packed=None):
    z = packed or gzip.compress(data, 9, mtime=0); sha = hashlib.sha256(z).hexdigest(); file = f'{name}.{sha[:12]}.gz'
    for old in os.listdir(out):
        if old.startswith(name + '.'): os.remove(os.path.join(out, old))
    open(os.path.join(out, file), 'wb').write(z); manifest[name] = dict(file=file, size=len(z), sha256=sha); print(name, len(z) >> 10, 'KB')

def pack(name, files):
    table = json.dumps([[k, len(v)] for k, v in files]).encode()
    write(name, struct.pack('<I', len(table)) + table + b''.join(v for _, v in files))

# ---- the compile commands: one list of arguments per kind of file
D = '/opt/devkitpro/devkitA64/aarch64-none-elf/include'
base = ['clang', '--target=aarch64-none-elf', '-mno-outline-atomics', '-nostdinc++', '-isystem', D + '/c++/16.2.0', '-isystem',
        D + '/c++/16.2.0/aarch64-none-elf', '-isystem', D, '-w']
kinds, units = [], {}
for line in open(f'{parts}/kit_cmds.txt'):
    m = re.search(r' -c (\S+)\s*$', line)
    if not m or not re.search(r'app/generated/.*\.cpp$|banjo_hot_shard_\d+\.cpp$', m[1]): continue
    a, args, i = shlex.split(line.split(' && ')[-1])[1:-2], [], 0
    while i < len(a):
        if a[i] == '-MD': i += 1; continue
        if a[i] in ('-MT', '-MF', '-o'): i += 2; continue
        if not re.match(r'-(fprofile|fno-profile|flto|fno-fat|mearly|mtp|mno-outline|Wno|Winvalid|fpartial|fno-ipa|fipa)|--param', a[i]): args.append(a[i])
        i += 1
    args = base + args + ['-fprofile-sample-use=/game.prof']
    if args not in kinds: kinds.append(args)
    units[re.sub(r'^/svr2007/', '', m[1])] = kinds.index(args)

heads = {}
for h in json.load(open(f'{parts}/heads.json')):
    if h.startswith('/usr/'): continue
    v = '/svr2007/' + os.path.relpath(h, src) if h.startswith(src) else h
    if '/app/generated/' in v: continue
    heads[v] = read(h).replace(src.encode(), b'/svr2007')
for f in os.listdir(f'{parts}/clang'):
    if os.path.isfile(f'{parts}/clang/{f}') and not re.match(r'arm_(sve|sme|mve|cde|cmse|fp16|sme.*)\.h', f): heads['/usr/include/' + f] = read(f'{parts}/clang/{f}')
heads['/svr2007/app/src/renut_engine/gpu/shaders/shader_cache.h'] = read(f'{root}/app/src/renut_engine/gpu/shaders/shader_cache.h')
for u in units:
    if not u.startswith('app/generated/'): heads['/svr2007/' + u] = read(f'{src}/{u}')
heads['/game.prof'] = read(f'{parts}/game.prof')
pack('code', sorted(heads.items()))

# ---- the link: the order of the native one
link, objects, order = open(f'{parts}/lld.args').read().split('\n'), [], []
link = [x for x in link if not x.startswith('-Map')]
for x in link[1:]:
    b = os.path.basename(x)
    if '/link/obj/' in x: order.append('/obj/game/' + b)
    elif '/link/as/' in x or '/link/nat/' in x: order.append('/obj/port/' + b); objects.append((order[-1], read(f'{parts}/port/{b}')))
    elif '/link/lib/' in x: order.append('/lib/' + b); objects.append((order[-1], read(f'{parts}/lib/{b}')))
    elif x.endswith('/lld.ld'): order.append('/lld.ld'); objects.append(('/lld.ld', read(f'{parts}/lld.ld')))
    elif x.endswith('/lld.elf'): order.append('/game.elf')
    else: order.append(x)
order = ['/obj/game/shaders.o' if x.endswith('/empty_shader_table.o') else x for x in order]
objects = [o for o in objects if not o[0].endswith('/empty_shader_table.o')]
objects += [('/icon.jpg', read(f'{root}/tools/switch/icon/svr2007_icon.jpg')), ('/game.nacp', read(f'{parts}/renut.nacp')),
            ('/svr2007.toml', read(f'{root}/app/svr2007_switch.toml'))]
pack('link', objects)

# ---- the code generator's inputs and the Python steps with what they read
tree = {}
for f in open(tree_list).read().split('\n'):
    if f and not f.startswith('pgo-inplace/'): tree[f] = read(f'{root}/{f}')
# the steps pick and order the fast copies by the profile that the recorded code was made with, not by the newest (pgo-inplace/)
old = f'{root}/tools/svr/release/codegen_profile'
for f in os.listdir(old): tree['pgo-inplace/' + f] = read(f'{old}/{f}')
for b, _, fs in os.walk(f'{parts}/precomputed'):
    for f in fs: tree['precomputed/' + os.path.relpath(f'{b}/{f}', f'{parts}/precomputed')] = read(f'{b}/{f}')
pack('tree', sorted(tree.items()))
z = read(f'{parts}/llvm.gz'); write('llvm', None, z)
json.dump(dict(files=manifest, steps=115, shaders=335, xex_sha256=open(f'{root}/tools/svr/release/default.xex.sha256').read().split()[0], kinds=kinds, units=units, link=['ld.lld'] + order,
               shader_args=[a for a in kinds[0] if not a.startswith('-fprofile') and a != '-include' and not a.endswith('cmake_pch.hxx')]), open(f'{out}/kit.json', 'w'), indent=1)
print('all', sum(m['size'] for m in manifest.values()) >> 20, 'MB', len(units), 'files', len(kinds), 'kinds')
