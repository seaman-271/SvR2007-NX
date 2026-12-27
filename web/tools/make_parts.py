#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""The kit's port/, lib/, lld.ld, lld.args and heads.json (web/tools/build_kit.py) from a native build.

  python3 web/tools/make_parts.py BUILD PROFILE PARTS     (in devkitPro's container, with Clang; the project at /svr2007)

BUILD    app/out/switch-pgo-use, built with RENUT_FIXED_CTX=OFF (that register is GCC's alone) and BANJO_RENUT_RELEASE_SHADERS=ON,
         after web/tools/empty_shader_table.cpp was copied to app/out/renut_switch_release/shader_cache_switch.cpp
PROFILE  the game code's speed profile for Clang: web/tools/gcov_to_sample.py, then llvm-profdata merge --sample --extbinary
1. The game's files are compiled with Clang, so they stay outside of GCC's link-time optimization.
2. The usual link with -save-temps: what GCC makes of the port's own code, as assembly, without any code of the game.
3. The linker map names the objects that take no part in that optimization. The game's shaders are not among them: the installer
   makes them from the disc."""
import concurrent.futures as cf, glob, json, os, re, shlex, shutil, subprocess, sys
build, profile, parts = map(os.path.abspath, sys.argv[1:4])
ROOT = '/svr2007'; KIT = '/opt/devkitpro/devkitA64'; T = KIT + '/bin/aarch64-none-elf-'; INC = KIT + '/aarch64-none-elf/include'
work = '/tmp/parts'
for d in (parts + '/port', parts + '/lib', work + '/obj', work + '/lk'): os.makedirs(d, exist_ok=True)
SHADERS = ('deko3d_glsl_switch', 'deko3d_prepared_switch', 'shader_cache_switch')
GAME = r'app/generated/.*\.cpp$|banjo_hot_shard_\d+\.cpp$'
SKIP = r'-(fprofile|fno-profile|flto|fno-fat|mearly|mtp|mno-outline|Wno|Winvalid|fpartial|fno-ipa|fipa)|--param'
commands = subprocess.run(['ninja', '-t', 'commands', 'renut'], cwd=build, capture_output=True, text=True, check=True).stdout.split('\n')
open(parts + '/kit_cmds.txt', 'w').write('\n'.join(commands))

def clang(line):
    a, out, i = shlex.split(line.split(' && ')[-1])[1:], [], 0
    while i < len(a):
        if a[i] == '-MD': i += 1; continue
        if a[i] in ('-MT', '-MF', '-o'): i += 2; continue
        if not re.match(SKIP, a[i]): out.append(a[i])
        i += 1
    return ['clang++', '--target=aarch64-none-elf', '-mno-outline-atomics', '-nostdinc++', '-isystem', INC + '/c++/16.2.0', '-isystem',
            INC + '/c++/16.2.0/aarch64-none-elf', '-isystem', INC, '-w', *out, '-fprofile-sample-use=' + profile]

heads = set(); objects = {}
def compile_one(line):
    source = re.search(r' -c (\S+)\s*$', line)[1]; name = os.path.basename(source); obj = f'{work}/obj/{name}.o'
    subprocess.run([*clang(line), '-o', obj, '-MD', '-MF', obj + '.d'], cwd=build, check=True)
    heads.update(os.path.normpath(x) for x in open(obj + '.d').read().replace('\\\n', ' ').split()[2:])
    objects[re.search(r' -o (\S+)', line)[1]] = obj
with cf.ThreadPoolExecutor(os.cpu_count() // 2) as ex:
    list(ex.map(compile_one, [c for c in commands if (m := re.search(r' -c (\S+)\s*$', c)) and re.search(GAME, m[1])]))
json.dump(sorted(h for h in heads if '/app/generated/' not in h), open(parts + '/heads.json', 'w'))

link = next(c for c in commands if ' -o renut ' in c); link = next(x for x in link.split(' && ') if ' -o renut ' in x)
args = [objects.get(a, a) for a in shlex.split(link)]
args[args.index('-o') + 1] = work + '/lk/renut'
args = [a if not a.startswith('-Wl,-Map') else f'-Wl,-Map={work}/lk/renut.map' for a in args] + ['-save-temps=obj', f'-Wl,-Map={work}/lk/renut.map']
subprocess.run(args, cwd=build, check=True)
port = []
def assemble(s):
    subprocess.run([T + 'as', '-march=armv8-a+crc+crypto', s, '-o', f'{parts}/port/{os.path.basename(s)}.o'], check=True)
units = sorted(glob.glob(work + '/lk/renut.ltrans*.ltrans.s'), key=lambda p: int(re.findall(r'ltrans(\d+)', p)[0]))
with cf.ThreadPoolExecutor(os.cpu_count() // 2) as ex: list(ex.map(assemble, units))

text = open(work + '/lk/renut.map').read().split('Linker script and memory map')[1]
seen = {}
for m in re.finditer(r'^ \S*\s+0x[0-9a-f]+\s+0x[0-9a-f]+ (\S+\.(?:o|obj)\)?)$', text, re.M): seen.setdefault(m[1])
native = []
for f in seen:
    if f.startswith((work, '/tmp/cc')) or 'ltrans' in f or '/opt/devkitpro/' in os.path.normpath(f): continue
    if any(s in f for s in SHADERS): continue
    m = re.fullmatch(r'(\S+)\((\S+)\)', f); n = f'{len(native):03d}.{os.path.basename(m[2] if m else f)}.o'; out = f'{parts}/port/{n}'
    # librexgpu-xenos.a has pairs of one name: the shared half first, the Vulkan half second. Only the first is taken (a linker reads one
    # object per file): the Switch draws with deko3d, so VulkanGraphicsSystem is never made (--defsym ...=abort below).
    if m: open(out, 'wb').write(subprocess.run([T + 'ar', 'p', os.path.join(build, m[1]), m[2]], capture_output=True, check=True).stdout)
    else: shutil.copy(os.path.join(build, f), out)
    native.append(n)
table = next(c for c in commands if re.search(r' -c \S+shader_cache_switch\.cpp$', c))
table = re.sub(r' -c \S+$', f' -c {ROOT}/web/tools/empty_shader_table.cpp', re.sub(r' -o \S+', f' -o {parts}/port/empty_shader_table.o', table))
subprocess.run(table, shell=True, cwd=build, check=True); native.append('empty_shader_table.o')
for f in glob.glob(parts + '/port/*.o'): subprocess.run([T + 'strip', '-g', f], check=True)

libs = 'crti.o crtbegin.o crtend.o crtn.o libdeko3d.a libzstd.a libz.a libnx.a libstdc++.a libm.a libgcc.a libc.a libsysbase.a'.split()
folders = ['/opt/devkitpro/libnx/lib', '/opt/devkitpro/portlibs/switch/lib']
for n in libs:
    found = next((f'{d}/{n}' for d in folders if os.path.exists(f'{d}/{n}')), None)
    if not found:
        found = subprocess.run([T + 'gcc', '-march=armv8-a+crc+crypto', '-mtune=cortex-a57', '-mtp=soft', '-fPIE', f'-print-file-name={n}'], capture_output=True, text=True).stdout.strip()
    shutil.copy(found, parts + '/lib/' + n)
open(work + '/name.s', 'w').write('.section .nx-module-name,"a"\n.word 0\n.word 5\n.ascii "renut"\n.byte 0\n')
subprocess.run([T + 'as', work + '/name.s', '-o', parts + '/lib/name.o'], check=True)

# the port's linker script (functions in the profile's order) as LLD wants it
s = open(next(a.split('=', 1)[1] if '=' in a else a for a in re.findall(r'\S+switch-hot\.ld', open(build + '/switch.specs').read()))).read()
for a, b in [(r'(?m)^\s*SORT\(CONSTRUCTORS\)\n', ''), (r'(?m)^\s*\.gnu_extab.*\n', ''), (r'(?m)^(\s*)dyn(\s+)PT_DYNAMIC;\n', r'\g<0>\1tls\2PT_TLS;\n'),
             (r'(\.tdata :\s*\{[^}]*\} :data)', r'\1 :tls'), (r'(\.tbss :\s*\{[^}]*\} :data)', r'\1 :tls'), (r'\*\(\.relr\.\*\)', '*(.relr.dyn)'),
             (r'(\.main\.tls ALIGN\(.*\)) :', r'\1 (NOLOAD) :')]:
    s, n = re.subn(a, b, s, count=1)
    if n != 1: sys.exit('the linker script is not the one this tool knows: ' + a)
open(parts + '/lld.ld', 'w').write(s)
lib = lambda *n: ['/link/lib/' + x for x in n]
order = [os.path.basename(objects[a]) for a in shlex.split(link) if a in objects]
lld = ['ld.lld', '-m', 'aarch64elf', '-T', '/link/lld.ld', '-pie', '--no-dynamic-linker', '--gc-sections', '-z', 'text', '-z', 'now', '--pack-dyn-relocs=relr',
       '--build-id=sha1', '-u', 'main', '--allow-multiple-definition', '--no-relax', '--defsym=_ZN3rex8graphics6vulkan20VulkanGraphicsSystemC1Ev=abort',
       *sorted(set(re.findall(r'--wrap=\w+', link))), *lib('crti.o', 'crtbegin.o', 'name.o'), *['/link/obj/' + o for o in order], *['/link/nat/' + n for n in native],
       *['/link/as/' + os.path.basename(u) + '.o' for u in units], *lib('libdeko3d.a', 'libzstd.a', 'libz.a', 'libnx.a', 'libstdc++.a', 'libm.a'), '--start-group',
       *lib('libgcc.a', 'libc.a', 'libsysbase.a'), '--end-group', *lib('crtend.o', 'crtn.o'), '-o', '/link/lld.elf', '--error-limit=0']
open(parts + '/lld.args', 'w').write('\n'.join(lld))
shutil.copy(build + '/renut.nacp', parts)
print(len(objects), 'files of the game,', len(units), 'optimized units,', len(native), 'other objects')
