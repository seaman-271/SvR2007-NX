"""Finds the button pictures of the recomp's table in the game's packs -> out/prompts/*.dds + index. usage: find_prompts.py TABLES_H"""
import re, struct, sys, glob, os
from concurrent.futures import ProcessPoolExecutor
T=open(sys.argv[1]).read(); want=set(int(x,16) for x in re.findall(r'0x([0-9A-F]{16})ull',T)); sizes=set()
for m in re.finditer(r'\{(\d+), (\d+), (?:\{0x|k)',T): sizes.add((int(m[1]),int(m[2])))
def fnv(b):
    h=0xCBF29CE484222325
    for c in b: h=((h^c)*0x100000001B3)&0xFFFFFFFFFFFFFFFF
    return h
def scan(f):
    d=open(f,'rb').read(); out=[]; seen={}
    for m in re.finditer(rb'DDS \x7c\0\0\0',d):
        a=m.start(); h,w=struct.unpack_from('<II',d,a+12); mips=struct.unpack_from('<I',d,a+28)[0]; fl,cc,bits=struct.unpack_from('<I4sI',d,a+80)
        if (w,h) not in sizes: continue
        n=w*h if cc in(b'DXT5',b'DXT3') else w*h//2 if cc==b'DXT1' else w*h*bits//8
        b=d[a+128:a+128+n]
        if b in seen: x=seen[b]
        else: x=seen[b]=fnv(b)
        if x in want: out.append((f,a,w,h,cc,bits,mips,x,d[a:a+128+n]))
    return out
if __name__=='__main__':
    fs=[f for f in glob.glob('app/assets/pac/**/*.pac',recursive=True) if re.search('HD.pac|gm_mode|game2d|menu',f)]
    done=set()
    with ProcessPoolExecutor(6) as ex:
        for r in ex.map(scan,fs):
            for f,a,w,h,cc,bits,mips,x,raw in r:
                print(os.path.basename(f),hex(a),w,h,cc,bits,'mips',mips,'%016X'%x)
                if x not in done: done.add(x); open('out/prompts/%016X.dds'%x,'wb').write(raw)
    print(len(done),'different pictures')
