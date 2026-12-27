"""Per thread, the top functions of a sample file between two seconds: top.py FILE A B [N]"""
import sys,collections,re
f,a,b=sys.argv[1],float(sys.argv[2])*1000,float(sys.argv[3])*1000; N=int(sys.argv[4]) if len(sys.argv)>4 else 14
sys.argv=['x',f,'0','0','0','0']; exec(open('tools/svr/prof.py').read().split("if a1:")[0])
for k in sorted(per,key=lambda k:-sum(per[k].values()))[:6]:
    C=collections.Counter(name(int(ip,16)) for t,tid,ip in R if tid==k and a<=int(t)<b); s=(b-a)/1000*float(__import__("os").environ.get("FPS","30"))
    print(k,th.get(k),'%.2f ms a frame'%(sum(C.values())/s))
    for f_,c in C.most_common(N): print('   %5.2f %s'%(c/s,re.sub(r'banjo::hot::|renut::gpu::|\(anonymous namespace\)::|PPCContext&, unsigned char\*, ?|<Fast>.*','',f_)[:90]))
