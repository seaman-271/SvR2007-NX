#!/usr/bin/env python3
"""The game code's part of the GCC speed profile (pgo-inplace) as an LLVM sample profile: counts per function and line.

  gcov_to_sample.py NOTES PROFILE GCOV OUT      (NOTES: pgo_move.py's notes of the same generated code)
Clang numbers a line from its function's first line; so does this. The counts stay relative to each other."""
import concurrent.futures as cf, glob, json, os, struct, subprocess, sys, tempfile

notes, profile, gcov, out = sys.argv[1:5]


def counters(note):
    """function id -> how many counters it has (the arcs that are not on the spanning tree)"""
    at, out, now, sums = 16, {}, None, {}
    at += 4 + struct.unpack_from('<I', note, at)[0] + 4
    while at + 8 <= len(note):
        tag, size = struct.unpack_from('<II', note, at)
        at += 8
        if tag == 0x01000000:
            now = struct.unpack_from('<I', note, at)[0]
            out[now] = 0
            sums[now] = note[at + 4:at + 12]
        elif tag == 0x01430000:
            out[now] += sum(1 for k in range(at + 8, at + size, 8) if not struct.unpack_from('<I', note, k)[0] & 1)
        at += size
    return out, sums


def fitting(data, known, sums, stat):
    """the profile without the functions gcov would stop at"""
    out, at = bytearray(data[:16]), 16
    while at + 8 <= len(data):
        tag, size = struct.unpack_from('<Ii', data, at)
        if tag == 0:
            break
        end = at + 8 + max(size, 0)
        if tag == 0x01000000 and size >= 4:
            ident, start = struct.unpack_from('<I', data, at + 8)[0], at
            keep = size < 12 or sums.get(ident) == data[at + 12:at + 20]
            while end + 8 <= len(data):
                t, n = struct.unpack_from('<Ii', data, end)
                if t == 0 or t == 0x01000000 or t == 0xa1000000:
                    break
                if t == 0x01a10000 and abs(n) // 8 != known.get(ident):
                    keep = False
                end += 8 + max(n, 0)
            stat[keep] += 1
            if keep:
                out += data[start:end]
        else:
            out += data[at:end]
        at = end
    return bytes(out) + bytes(4)


stat = [0, 0]


def one(path):
    rel = os.path.basename(path)[:-5].replace('#', '/')
    note = os.path.join(notes, rel + '.gcno')
    if not os.path.exists(note):
        note = os.path.join(notes, os.path.splitext(rel)[0] + '.gcno')
    with tempfile.TemporaryDirectory() as d:
        n, p = open(note, 'rb').read(), open(path, 'rb').read()
        open(d + '/x.gcno', 'wb').write(n)
        open(d + '/x.gcda', 'wb').write(fitting(p[:8] + n[8:12] + p[12:], *counters(n), stat))   # the stamp of these notes
        r = subprocess.run([gcov, '-j', '-t', 'x.gcda'], cwd=d, capture_output=True, text=True)
        if 'mismatch' in r.stderr:
            print(rel, r.stderr[:120])
        return json.loads(r.stdout)


functions = {}
files = [f for f in sorted(glob.glob(os.path.join(profile, '*.gcda'))) if 'renut_recomp.dir#generated' in f or 'banjo_hot_shard' in f or 'banjo_hot_guest' in f]
with cf.ThreadPoolExecutor(4) as ex:
    for data in ex.map(one, files):
        for f in data['files']:
            start = {x['name']: (x['start_line'], x['execution_count']) for x in f['functions']}
            for l in f['lines']:
                name = l.get('function_name')
                if name not in start or l['line_number'] < start[name][0]:
                    continue
                entry = functions.setdefault(name, [0, {}])
                entry[0] = max(entry[0], start[name][1])
                k = l['line_number'] - start[name][0]
                if k < 65536:
                    entry[1][k] = max(entry[1].get(k, 0), l['count'])
hot = {n: e for n, e in functions.items() if e[0] or any(e[1].values())}
top = max(max(e[1].values(), default=0) for e in hot.values())
scale = max(1, top // 2_000_000_000)
with open(out, 'w') as o:
    for n, (head, lines) in sorted(hot.items(), key=lambda x: -sum(x[1][1].values())):
        lines = {k: v // scale or (1 if v else 0) for k, v in lines.items()}
        o.write('%s:%d:%d\n' % (n, sum(lines.values()), head // scale or (1 if head else 0)))
        o.writelines(' %d: %d\n' % (k, v) for k, v in sorted(lines.items()))
print(stat[1], 'fit,', stat[0], 'left out;', len(functions), 'functions,', len(hot), 'ran; top count', top, 'scale', scale)
