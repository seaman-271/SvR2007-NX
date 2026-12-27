"""The button pictures inside the packs' BPE-compressed blocks -> out/prompts. usage: bpe_prompts.py TABLES_H PACK..."""
import re, struct, sys
from concurrent.futures import ProcessPoolExecutor
sys.path.insert(0,'tools/svr')
T=open(sys.argv[1]).read(); want=set(int(x,16) for x in re.findall(r'0x([0-9A-F]{16})ull',T))
def unbpe(s,size):
    out=bytearray(); p=0; n=len(s)
    while p<n and len(out)<size:
        L=list(range(256)); R=[0]*256; c=0; count=s[p]; p+=1
        while True:
            if count>127: c+=count-127; count=0
            if c==256: break
            for _ in range(count+1):
                L[c]=s[p]; p+=1
                if L[c]!=c: R[c]=s[p]; p+=1
                c+=1
            if c==256: break
            count=s[p]; p+=1
        k=s[p]+s[p+1]*256; p+=2; e=p+k
        memo={}
        def ex(b):
            st=[b]; o=bytearray()
            while st:
                x=st.pop()
                if L[x]==x: o.append(x)
                else: st.append(R[x]); st.append(L[x])
            return bytes(o)
        for b in s[p:e]:
            v=memo.get(b)
            if v is None: v=memo[b]=ex(b)
            out+=v
        p=e
    return bytes(out)
def fnv(b):
    h=0xCBF29CE484222325
    for c in b: h=((h^c)*0x100000001B3)&0xFFFFFFFFFFFFFFFF
    return h
def one(j):
    s,us,at=j
    try: d=unbpe(s,us)
    except Exception as e: return [('ERR',at,repr(e))]
    out=[]
    for m in re.finditer(rb'DDS \x7c\0\0\0',d):
        a=m.start(); h,w=struct.unpack_from('<II',d,a+12); fl,cc,bits=struct.unpack_from('<I4sI',d,a+80)
        if (w,h) not in((128,128),(256,128),(128,64),(64,64),(256,512),(512,512)): continue
        n=w*h if cc in(b'DXT5',b'DXT3') else w*h//2 if cc==b'DXT1' else w*h*bits//8
        x=fnv(d[a+128:a+128+n])
        if x in want: out.append((at,a,w,h,cc,bits,struct.unpack_from('<4I',d,a+92),'%016X'%x)); open('out/prompts/%016X.dds'%x,'wb').write(d[a:a+128+n])
    return out
if __name__=='__main__':
    J=[]
    for f in sys.argv[2:]:
        d=open(f,'rb').read()
        for m in re.finditer(rb'BPE ',d):
            a=m.start(); v,cs,us=struct.unpack_from('<III',d,a+4)
            if 0<cs<len(d)-a and 0<us<(1<<26): J.append((d[a+16:a+16+cs],us,a))
    print(len(J),'blocks',sum(len(j[0]) for j in J)>>20,'MB')
    with ProcessPoolExecutor(8) as ex:
        err=0
        for r in ex.map(one,J,chunksize=4):
            for x in r:
                if x[0]=='ERR': err+=1; continue
                print(*x)
    print('errors',err)
