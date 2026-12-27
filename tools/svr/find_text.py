#!/usr/bin/env python3
"""Where game files hold a text, plain and UTF-16BE: tools/svr/find_text.py ROOT TEXT... (case ignored)."""
import os, re, sys
root, words = sys.argv[1], sys.argv[2:]
pats = [(w, enc, re.compile(re.escape(w.encode(enc)), re.I)) for w in words for enc in ("latin-1", "utf-16-be")]
for d, _, fs in os.walk(root, followlinks=True):
    for f in fs:
        p = os.path.join(d, f)
        if os.path.getsize(p) > 400 << 20: continue
        b = open(p, "rb").read()
        for w, enc, r in pats:
            ms = list(r.finditer(b))
            for m in ms[:12]:
                print(f"{os.path.relpath(p, root)} {m.start():#x} {enc} ({len(ms)}): {b[max(0, m.start()-60):m.end()+70]!r}")
