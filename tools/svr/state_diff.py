"""Words of the snapshots (svr_debug_dump) with one value in state A and another in state B."""
import array
def L(t):
    a=array.array('I'); a.frombytes(open('out/dumps/globals_%03d.bin'%t,'rb').read()); a.byteswap(); return a
menu=[L(45),L(60)]; play=[L(t) for t in(112,114,130,133,150,154)]; pause=[L(t) for t in(119,122,139,142)]
A=[];B=[]
for j,(m1,m2,*r) in enumerate(zip(*menu,*play,*pause)):
    if len(set(r[:6]))>1 or len(set(r[6:]))>1: continue
    p,z=r[0],r[6]; s='  %08X menu %08X %08X play %08X pause %08X'%(0x82740000+j*4,m1,m2,p,z)
    if p!=z: A.append(s)
    elif m1==m2!=p and p<64 and m1<64: B.append(s)
print('pause differs',len(A),*A[:70],sep='\n'); print('match differs',len(B),*B[:50],sep='\n')
