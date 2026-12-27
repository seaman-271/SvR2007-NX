# to_pc_profile.py OUT SAMPLES...: sampler files as a logs/pc_profile.log for tools/pc_hot_functions.py (every function kept)
import sys,re,runpy,bisect,collections
def load(f):
    sy=[l.rstrip('\n').split(' ',2) for l in open('out/prof/syms.txt')]; ad=[int(s[0],16) for s in sy]
    mp=[]
    for l in open(f+'.maps'):
        q=l.split(); lo,hi=[int(x,16) for x in q[0].split('-')]; mp.append((lo,hi,q[5] if len(q)>5 else ''))
    own=[m for m in mp if m[2].endswith('/renut')]; base=min(m[0] for m in own); end=max(m[1] for m in own)
    per=collections.defaultdict(collections.Counter)
    for l in open(f):
        t,tid,ip=l.split(); ip=int(ip,16)
        n=sy[bisect.bisect(ad,ip-base)-1][2] if base<=ip<end else 'other'
        per[tid][n.replace('__imp__','').replace(' ','_')]+=1
    return per
with open(sys.argv[1],'w') as o:
    for f in sys.argv[2:]:
        o.write('== pc profile window 25 s\n')
        for tid,c in load(f).items():
            n=sum(c.values()); o.write(f'thread {tid} "GuestThread {tid}": busy 0.0% ({n} samples)\n')
            for k,v in c.most_common(): o.write(f'  {100*v/n:.1f}%  renut!{k} x{v}\n')
