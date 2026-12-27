"""Functions touching a global address. usage: xref.py HEXADDR [slack]"""
import re,glob,sys
a=int(sys.argv[1],16); sl=int(sys.argv[2],0) if len(sys.argv)>2 else 0
S=lambda v:v-65536 if v&0x8000 else v
hits={}
for f in sorted(glob.glob('app/generated/renut_recomp.*.cpp')):
    fn=None; reg={}
    for l in open(f):
        if l.startswith('DEFINE_REX_FUNC('): fn=l[16:28]; reg={}; continue
        if not l.startswith('\t// '): continue
        t=l[4:].strip()
        m=re.match(r'lis (r\d+),(-?\d+)$',t)
        if m: reg[m[1]]=(int(m[2])<<16)&0xffffffff; continue
        m=re.match(r'addi (r\d+),(r\d+),(-?\d+)$',t)
        if m:
            if m[2] in reg:
                v=(reg[m[2]]+int(m[3]))&0xffffffff; reg[m[1]]=v
                if a-sl<=v<=a: hits.setdefault(fn,set()).add(t+' = %08X'%v)
            else: reg.pop(m[1],None)
            continue
        m=re.match(r'(\w+) (\w+),(-?\d+)\((r\d+)\)$',t)
        if m and m[4] in reg:
            v=(reg[m[4]]+int(m[3]))&0xffffffff
            if v==a: hits.setdefault(fn,set()).add(t)
        m=re.match(r'\w+ (r\d+),',t)
        if m and not t.startswith(('st','cmp')): reg.pop(m[1],None)
for k,v in hits.items(): print(k,*sorted(v),sep=' | ')
