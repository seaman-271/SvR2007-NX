#!/usr/bin/env python3
"""A contact sheet of a run's captures: tools/svr/sheet.py RUN OUT.png [FROM_S TO_S [COLUMNS]]"""
import glob,re,sys
from PIL import Image,ImageDraw
run,out=sys.argv[1:3]; a,b=(float(x) for x in (sys.argv[3:5] or (0,1e9))); cols=int(sys.argv[5]) if len(sys.argv)>5 else 4
f=sorted((int(re.search(r'_(\d+)s',p)[1]),p) for p in glob.glob(f'out/pc_runs/{run}/captura_*.png')); f=[x for x in f if a<=x[0]<=b]
w,h=480,270; s=Image.new('RGB',(w*cols,h*((len(f)+cols-1)//cols)))
for i,(t,p) in enumerate(f):
    im=Image.open(p).convert('RGB').resize((w,h)); ImageDraw.Draw(im).text((4,4),f'{t}s',fill='yellow',stroke_width=2,stroke_fill='black'); s.paste(im,(i%cols*w,i//cols*h))
s.save(out)
