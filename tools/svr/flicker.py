# Looks for flicker in a recording of consecutive frames (--banjo_video_s): a block that changes in frame i and is back in i + 1.
import sys,glob,re,os
from PIL import Image
for n in sys.argv[1:]:
    for f in glob.glob(f'out/pc_runs/{n}/video_*.rgba'):
        t=open(f[:-5]+'.txt').read(); w,h=map(int,re.findall(r'\d+',t)[:2]); sz=w*h*4
        F=open(f,'rb'); N=os.path.getsize(f)//sz
        def fr(i): F.seek(i*sz); return Image.frombytes('RGBX',(w,h),F.read(sz)).convert('RGB')
        b=[fr(i).resize((w//10,h//10),Image.BOX).tobytes() for i in range(N)]
        c=[]
        for i in range(1,N-1):
            k=0
            for p,q,r in zip(b[i-1],b[i],b[i+1]):
                m=min(abs(q-p),abs(q-r))
                if m>8 and abs(p-r)<0.4*m and (q-p)*(q-r)>0: k+=1
            c.append((k,i))
        # and two pictures shown in turns, two frames each (a video that stands still in both of its buffers)
        alt=0
        for i in range(2,N-3):
            k=sum(1 for o,p,q,r in zip(b[i-1],b[i],b[i+1],b[i+3]) if abs(q-p)>8 and abs(o-p)<4 and abs(r-p)<0.4*abs(q-p))
            alt+=k>100
        same=sum(b[i]==b[i-1] for i in range(1,N)); top=sorted(c,reverse=True)[:8]
        print(n,t.split(),N,'frames; same as before',same,'; two in turns:',alt,'; frames with >20 values out and back:',sum(k>20 for k,_ in c),top)
        i=top[0][1]; S=Image.new('RGB',(w*3,h)); [S.paste(fr(i-1+j),(w*j,0)) for j in range(3)]; S.save(f'out/flick_{n}.png')
