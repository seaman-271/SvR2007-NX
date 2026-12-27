import sys,bisect,collections
f=sys.argv[1]; a0,a1,b0,b1=[int(x)*1000 for x in sys.argv[2:6]]
sy=[l.rstrip('\n').split(' ',2) for l in open('out/prof/syms.txt')]; ad=[int(s[0],16) for s in sy]
mp=[]
for l in open(f+'.maps'):
    q=l.split(); lo,hi=[int(x,16) for x in q[0].split('-')]; mp.append((lo,hi,int(q[2],16),q[5] if len(q)>5 else ''))
base=min(m[0] for m in mp if m[3].endswith('/renut')); mp.sort(); lows=[m[0] for m in mp]
def name(ip):
    i=bisect.bisect(lows,ip)-1
    if i<0 or ip>=mp[i][1]: return '?'
    if not mp[i][3].endswith('/renut'): return '['+(mp[i][3].split('/')[-1] or 'anon')+']'
    return sy[bisect.bisect(ad,ip-base)-1][2][:110]
R=[l.split() for l in open(f)]
per=collections.defaultdict(collections.Counter)
for t,tid,ip in R: per[tid][int(t)//1000]+=1
th={l.split('/task/')[1].split('/')[0]:l.strip().split(':',1)[1] for l in open(f+'.threads')}
top=sorted(per,key=lambda k:-sum(per[k].values()))[:4]
for k in top: print(k,th.get(k),[per[k][s] for s in range(max(int(r[0]) for r in R)//1000+1)])
if a1:
  for k in top:
    A=collections.Counter();B=collections.Counter()
    for t,tid,ip in R:
        if tid==k:
            t=int(t); n=None
            if a0<=t<a1: A[name(int(ip,16))]+=1
            elif b0<=t<b1: B[name(int(ip,16))]+=1
    ka,kb=1000/(a1-a0)/30,1000/(b1-b0)/30
    print('\n',k,th.get(k),'ms a frame before %.2f, pyro %.2f'%(sum(A.values())*ka,sum(B.values())*kb))
    for n in sorted(set(A)|set(B),key=lambda n:-(B[n]*kb-A[n]*ka))[:10]: print('  %+.2f (%.2f -> %.2f) %s'%(B[n]*kb-A[n]*ka,A[n]*ka,B[n]*kb,n))

T=collections.Counter()
for t,tid,ip in R:
    if b0<=int(t)<b1 and tid in top: T[name(int(ip,16))]+=1
N=sum(T.values()); print('all four threads, pyro:'); print('  '.join('%s %.1f%%'%(n.replace('__imp__',''),100*c/N) for n,c in T.most_common(24)))
