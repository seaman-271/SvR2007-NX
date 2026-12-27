# SPDX-License-Identifier: GPL-3.0-or-later
# Runs tools/post_codegen.py in one interpreter (Pyodide has no processes): each step in a fresh __main__.
import gc, json, os, runpy, shutil, subprocess, sys, types
STD = None
N = [-1]
def _ready(argv):
    """A step that only writes lists about the code (which registers a function keeps, ...), made when the kit was built: its files"""
    if not argv[0].endswith('post_codegen.py'): N[0] += 1
    d = f'/svr2007/precomputed/{N[0]}'
    if argv[0].endswith('post_codegen.py') or not os.path.isfile(d + '/args.json'): return False
    if json.load(open(d + '/args.json')) != [a.replace('/svr2007', '@') for a in argv]: raise SystemExit('the kit does not fit: ' + ' '.join(argv))
    shutil.copytree(d + '/out', '/svr2007/out', dirs_exist_ok=True)
    if os.path.isfile(d + '/after.py'):
        sys.path.insert(0, '/svr2007/tools')
        try: exec(open(d + '/after.py').read(), {})
        finally: sys.path.pop(0)
        for m in [m for m, v in sys.modules.items() if (getattr(v, '__file__', None) or '').startswith('/svr2007/')]: del sys.modules[m]
    return True
def _script(args, cwd=None, **kw):
    """subprocess.run([python, script, ...]) in this interpreter: a fresh __main__ and fresh tool modules each time"""
    global STD
    argv = list(args)[1:]
    if _ready(argv): return types.SimpleNamespace(returncode=0, stdout='', stderr='')
    keep, here, path = sys.argv, os.getcwd(), list(sys.path)
    env = dict(os.environ)
    before = set(sys.modules)
    code = 0
    try:
        sys.argv = argv
        sys.path.insert(0, os.path.dirname(argv[0]))
        if cwd: os.chdir(cwd)
        runpy.run_path(argv[0], run_name='__main__')
    except SystemExit as e:
        code = e.code if isinstance(e.code, int) else (0 if e.code is None else 1)
        if isinstance(e.code, str): print(e.code)
    finally:
        sys.argv = keep; sys.path[:] = path; os.chdir(here)
        os.environ.clear(); os.environ.update(env)
        for m in set(sys.modules) - before:
            f = getattr(sys.modules[m], '__file__', None) or ''
            if f.startswith('/svr2007/'): del sys.modules[m]
        gc.collect()
    return types.SimpleNamespace(returncode=code, stdout='', stderr='')
def post():
    subprocess.run = _script
    os.environ['RENUT_POST_FRESH'] = '1'
    sys.executable = 'python3'
    r = _script(['python3', '/svr2007/tools/post_codegen.py'], cwd='/svr2007')
    return r.returncode
