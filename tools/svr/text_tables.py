"""The text tables of assets/pac/misc.pac: {u32, u32 count} then count x {offset, length, id, kind}, little-endian; then the
strings. usage: text_tables.py FILE [regex]"""
import re,struct,sys
b=open(sys.argv[1],'rb').read(); rx=re.compile((sys.argv[2] if len(sys.argv)>2 else 'Xbox|Continue$|LIVE').encode())
for base in range(0,len(b)-0x800,0x800):
    v,n=struct.unpack_from('<2I',b,base)
    if not 8<=n<20000: continue
    o=8+16*n; ok=True
    for k in range(n):
        a,l,i,c=struct.unpack_from('<4I',b,base+8+16*k)
        if a!=o or l==0: ok=False; break
        o+=l
    if not ok: continue
    e=base+o; z=e
    while z<len(b) and b[z]==0: z+=1
    print('table',hex(base),'v',v,'n',n,'size',hex(o),'free',((e+0x7ff)&~0x7ff)-e,'zero',z-e)
    for k in range(n):
        a,l,i,c=struct.unpack_from('<4I',b,base+8+16*k); s=b[base+a:base+a+l]
        if rx.search(s.rstrip(b'\0')): print('   ',i,c,l,s.decode('utf8','replace').encode('unicode_escape').decode()[:150])
