#!/usr/bin/env python3
"""Moves a PGO profile to another source path, without a new training session.

GCC names a file-private function in a profile by its source file's path, and checks every function's path and line. So a
profile only fits sources at the path it was trained at. This compiles every profiled source at both paths with
-ftest-coverage (whose notes list each function's name and numbers) and rewrites the numbers in the .gcda files.

  notes CMDS WORK [OLD=NEW]   compile the build's commands (ninja -t commands renut) for their notes, in WORK
  move  PROFILE OLD_WORK NEW_WORK OUT OLD_ROOT NEW_ROOT   functions are paired by name, and only when their flow is the same
"""
import concurrent.futures as cf, glob, hashlib, os, re, shlex, struct, subprocess, sys

FUNCTION = 0x01000000


def notes(cmds, work, change=None):
    jobs = []
    for line in open(cmds):
        if '-fprofile-use=' not in line:
            continue
        if change:
            line = line.replace(*change.split('=', 1))
        a = shlex.split(line)
        if '-c' not in a:
            continue
        a = [x for x in a if not x.startswith(('-fprofile', '-Wno-missing-profile', '-Wno-coverage', '-fno-profile'))]
        o = a[a.index('-o') + 1]
        os.makedirs(os.path.dirname(os.path.join(work, o)), exist_ok=True)
        jobs.append((a + ['-ftest-coverage', '-w'], os.path.join(work, o)))

    def one(j):
        r = subprocess.run(j[0], cwd=work, capture_output=True, text=True)
        if os.path.exists(j[1]):
            os.unlink(j[1])
        return (r.returncode, j[1], r.stderr[-400:])
    with cf.ThreadPoolExecutor(int(os.environ.get('JOBS', '6'))) as ex:
        bad = [r for r in ex.map(one, jobs) if r[0]]
    print(len(jobs), 'compiled,', len(bad), 'failed')
    for b in bad[:5]:
        print(b)


def functions(path):
    """(ident, line checksum, cfg checksum, name) of a notes file, in order"""
    d = open(path, 'rb').read()
    at, out = 16, []
    n = struct.unpack_from('<I', d, at)[0]      # the working directory
    at += 4 + n + 4                             # and the "unexecuted blocks" flag
    while at + 8 <= len(d):
        tag, size = struct.unpack_from('<II', d, at)
        at += 8
        if tag == FUNCTION:
            i, l, c, k = struct.unpack_from('<IIII', d, at)
            out.append((i, l, c, d[at + 16:at + 16 + k].split(b'\0')[0]))
        at += size
    return out


def move(profile, old, new, dest, old_root, root):
    os.makedirs(dest, exist_ok=True)
    was, now = old_root.strip('/'), root.strip('/')
    note = lambda work, rel: next((p for p in (os.path.join(work, rel + '.gcno'), os.path.join(work, os.path.splitext(rel)[0] + '.gcno'))
                                   if os.path.exists(p)), None)
    total = found = 0
    sum_all = sum_found = 0
    files = sorted(glob.glob(os.path.join(profile, '*.gcda')))
    shards = [f for f in files if 'banjo_hot_shard_' in f]
    if shards:  # the fast copies: spread over the files by size, so a copy can be in another file now
        pool, head = {}, open(shards[0], 'rb').read()[:16]
        for f in shards:
            names = {(i, l): (n, c) for i, l, c, n in functions(note(old, os.path.basename(f)[:-5].replace('#', '/')))}
            d, at, key = open(f, 'rb').read(), 16, None
            while at + 8 <= len(d):
                tag, size = struct.unpack_from('<Ii', d, at)
                if tag == 0:
                    break
                body = d[at + 8:at + 8 + max(size, 0)]
                if tag == 0xa1000000:
                    summary = max(locals().get('summary', b''), body, key=lambda b: struct.unpack('<II', b)[1] if b else -1)
                elif tag == FUNCTION:
                    key = names.get(struct.unpack_from('<II', body, 0)) if size >= 12 else None
                    total += 1
                else:
                    v = sum(struct.unpack_from('<%dq' % (size // 8), body, 0)) if size > 0 else 0
                    sum_all += v
                    if key:
                        pool.setdefault(key, []).append((tag, size, body, v))
                at += 8 + max(size, 0)
        for f in shards:
            rel = os.path.basename(f)[:-5].replace('#', '/')
            out = bytearray(head) + struct.pack('<Ii', 0xa1000000, len(summary)) + summary
            for i, l, c, n in functions(note(new, rel)):
                if pool.get((n, c)):
                    tag, size, body, v = pool[(n, c)].pop(0)
                    out += struct.pack('<IiIII', FUNCTION, 12, i, l, c) + struct.pack('<Ii', tag, size) + body
                    found += 1
                    sum_found += v
            open(os.path.join(dest, os.path.basename(f)), 'wb').write(out + b'\0\0\0\0')
        left = sorted(((r[0][3], k[0].decode()) for k, r in pool.items() if r), reverse=True)
        print('copies without a place:', len(left), left[:12])
    for f in files:
        if f in shards:
            continue
        rel = os.path.basename(f)[:-5].replace('#', '/')
        rel_new = rel.replace(was, now)
        a, b = note(old, rel), note(new, rel_new)
        table = {}
        if a and b:
            by_name = {}
            for i, l, c, n in functions(b):
                by_name.setdefault((n, c), []).append((i, l))
            for i, l, c, n in functions(a):
                left = by_name.get((n, c))
                if left:
                    table[(i, l)] = left.pop(0)
        else:
            print('no notes:', rel_new, bool(a), bool(b))
        d = open(f, 'rb').read()
        out = bytearray(d[:16])
        at, keep, n, here = 16, True, 0, 0
        while at + 8 <= len(d):
            tag, size = struct.unpack_from('<Ii', d, at)
            if tag == 0:
                out += d[at:]
                break
            body = bytearray(d[at + 8:at + 8 + max(size, 0)])
            if tag == FUNCTION:
                keep = size >= 12
                if keep:
                    n += 1
                    k = struct.unpack_from('<II', body, 0)
                    keep = k in table
                    if keep:
                        here += 1
                        struct.pack_into('<II', body, 0, *table[k])
            elif tag == 0x01a10000 and size > 0:
                s = sum(struct.unpack_from('<%dq' % (size // 8), body, 0))
                sum_all += s
                sum_found += s if keep else 0
            if keep or tag == 0xa1000000:
                out += struct.pack('<Ii', tag, size) + body
            at += 8 + max(size, 0)
        total += n
        found += here
        if here < n * 0.9:
            print(f'{rel_new}: {here} of {n}')
        open(os.path.join(dest, rel_new.replace('/', '#') + '.gcda'), 'wb').write(out)
    open(os.path.join(dest, 'source_root.sha256'), 'w').write(hashlib.sha256(root.encode()).hexdigest() + '\n')
    print(f'{found} of {total} functions, {100 * sum_found / max(1, sum_all):.2f} % of the counts')


if __name__ == '__main__':
    {'notes': notes, 'move': move}[sys.argv[1]](*sys.argv[2:])
