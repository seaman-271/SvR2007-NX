"""Words constant on the tip screen (dumps a) with another constant value in the fight (dumps b); their values over time."""
import array,glob
def L(d,t):
    a=array.array('I'); a.frombytes(open('out/dumps2/%s/globals_%03d.bin'%(d,t),'rb').read()); a.byteswap(); return a
T=[int(f[-7:-4]) for f in sorted(glob.glob('out/dumps2/b/*.bin'))]
B={t:L('b',t) for t in T}; A=[L('a',t) for t in(90,92,94,96,98,100,102,104)]; F=[B[t] for t in T if t>=98]
n=0
for j,(a,f) in enumerate(zip(zip(*A),zip(*F))):
    if len(set(a))==1 and len(set(f))==1 and a[0]!=f[0] and max(a[0],f[0])<0x10000:
        n+=1; print('%08X tip %X fight %X'%(0x82740000+4*j,a[0],f[0]),' '.join('%X'%B[t][j] for t in T))
print(n)
