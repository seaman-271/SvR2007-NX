"""Contact sheet of a run's captures. usage: cap.py RUN OUT FIRST LAST STEP [WIDTH] [COLUMNS]"""
import glob,sys
from PIL import Image
run,out,a,b,k=sys.argv[1],sys.argv[2],*map(int,sys.argv[3:6]); w=int(sys.argv[6]) if len(sys.argv)>6 else 500; c=int(sys.argv[7]) if len(sys.argv)>7 else 3
T=lambda f:int(f.split('_')[-1][:-5]); fs=[f for f in sorted(glob.glob(f'out/pc_runs/{run}/captura_*.png')) if a<=T(f)<=b][::k]; h=w*9//16
S=Image.new('RGB',(w*c,h*((len(fs)+c-1)//c)))
for i,f in enumerate(fs): S.paste(Image.open(f).convert('RGB').resize((w,h)),(i%c*w,i//c*h))
S.save(out); print([T(f) for f in fs])
