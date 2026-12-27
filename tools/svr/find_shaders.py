"""Shader containers stored plainly in SvR 2007's files. usage: find_shaders.py OUT FILE_OR_FOLDER..."""
import sys, os, mmap, collections
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import struct, xxhash
from renut_shader_dump import find_shader_headers
out=sys.argv[1]; os.makedirs(out,exist_ok=True); n=collections.Counter()
for root in sys.argv[2:]:
    for d,_,fs in ([(os.path.dirname(root),0,[os.path.basename(root)])] if os.path.isfile(root) else os.walk(root)):
        for f in fs:
            p=os.path.join(d,f)
            if not os.path.getsize(p): continue
            with open(p,'rb') as h, mmap.mmap(h.fileno(),0,access=mmap.ACCESS_READ) as m:
                for o in find_shader_headers(m,aligned=False):
                    v,ph=struct.unpack_from('>II',m,o+4); b=m[o:o+v+ph]
                    if len(b)!=v+ph: continue
                    k='vs' if struct.unpack_from('>I',b)[0]&1 else 'ps'
                    name=f'{k}_{xxhash.xxh3_64_hexdigest(b).upper()}.bin'
                    n[p]+=1
                    q=os.path.join(out,name)
                    if not os.path.exists(q): open(q,'wb').write(b); n['new '+k]+=1
for k,c in n.most_common(25): print(c,k)
print(len(os.listdir(out)),'containers in',out)
