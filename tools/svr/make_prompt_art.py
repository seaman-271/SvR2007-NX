"""The Switch button sheet and the Pro Controller pictures (app/src/svr/art/*.png, *.inc).
Buttons: drawn here (SVG through rsvg-convert): the pad's dark glossy buttons with a bright rim. Row 0: prompts; row 1: the
same on drawn controllers, and the sticks. The controller: pro_controller_angled.png of JohnJames29's
NX-Controller-Integration-Guide (see its CREDITS.md). usage: make_prompt_art.py GUIDE_DIR (after out/prompts holds the
game's own pictures: tools/svr/find_prompts.py)"""
import os,subprocess,sys,tempfile
from PIL import Image,ImageChops,ImageDraw,ImageEnhance,ImageFilter,ImageFont
ART='app/src/svr/art/'; C=128
DEFS='''<defs>
<linearGradient id="rim" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ffffff"/><stop offset=".5" stop-color="#c3c9d3"/><stop offset="1" stop-color="#7d8594"/></linearGradient>
<linearGradient id="body" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#565d69"/><stop offset=".45" stop-color="#2a2e35"/><stop offset="1" stop-color="#0e1013"/></linearGradient>
<linearGradient id="gloss" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#fff" stop-opacity=".55"/><stop offset="1" stop-color="#fff" stop-opacity=".04"/></linearGradient>
<radialGradient id="cap" cx=".5" cy=".38" r=".62"><stop offset="0" stop-color="#5d6470"/><stop offset=".7" stop-color="#2b2f36"/><stop offset="1" stop-color="#15171b"/></radialGradient>
<filter id="sh" x="-20%" y="-20%" width="140%" height="140%"><feDropShadow dx="0" dy="2" stdDeviation="1.6" flood-color="#000" flood-opacity=".75"/></filter></defs>'''
def text(s,x,y,size,squeeze=1):
    return f'<g filter="url(#sh)" transform="translate({x} {y}) scale({squeeze} 1)"><text text-anchor="middle" font-family="Adwaita Sans" font-weight="800" font-size="{size}" fill="#fff" stroke="#fff" stroke-width="1.5">{s}</text></g>'
def shape(path,gloss,extra):
    return f'<path d="{path}" fill="#0a0b0d" stroke="#0a0b0d" stroke-width="13" stroke-linejoin="round" opacity=".55"/><path d="{path}" fill="url(#body)" stroke="url(#rim)" stroke-width="7" stroke-linejoin="round"/><path d="{gloss}" fill="url(#gloss)"/>{extra}'
def circle(extra,r=54):
    c=64; p=f'M{c-r} {c}a{r} {r} 0 1 0 {2*r} 0a{r} {r} 0 1 0 {-2*r} 0z'
    return shape(p,f'M{c-43} {c-12}A45 45 0 0 1 {c+43} {c-12}Q{c} {c+2} {c-43} {c-12}z',extra)
bar=lambda x,y,w,h:f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="3.5" fill="#fff" filter="url(#sh)"/>'
L='M12 104V52Q12 26 40 26H104Q116 26 116 38V92Q116 104 104 104Z'; R='M116 104V52Q116 26 88 26H24Q12 26 12 38V92Q12 104 24 104Z'
LG='M18 58V52Q18 32 40 32H102Q110 32 110 40V54Q64 66 18 58Z'; RG='M110 58V52Q110 32 88 32H26Q18 32 18 40V54Q64 66 110 58Z'
ZL='M12 108V64Q12 16 62 16H104Q116 16 116 28V108Q116 116 108 116H20Q12 116 12 108Z'; ZR='M116 108V64Q116 16 66 16H24Q12 16 12 28V108Q12 116 20 116H108Q116 116 116 108Z'
ZLG='M18 62Q19 22 62 22H102Q110 22 110 30V52Q64 68 18 62Z'; ZRG='M110 62Q109 22 66 22H26Q18 22 18 30V52Q64 68 110 62Z'
def stick(s,arrow=''):
    return ('<circle cx="64" cy="64" r="57" fill="#0a0b0d" opacity=".55"/><circle cx="64" cy="64" r="53" fill="#16181c" stroke="url(#rim)" stroke-width="7"/>'
      '<circle cx="64" cy="64" r="39" fill="url(#cap)" stroke="#98a0ad" stroke-width="3"/><path d="M33 52A33 33 0 0 1 95 52Q64 62 33 52z" fill="url(#gloss)" opacity=".7"/>'+text(s,64,84,55)+arrow)
press='<path d="M64 40L46 14H82Z" fill="#fff" stroke="#15171b" stroke-width="5" stroke-linejoin="round"/>'
def pressed(s): return f'<g transform="translate(9 18) scale(.86)">{stick(s)}</g>'+press.replace('M64 40','M64 34').replace('14H82','6H82')
D='M46 12H82Q86 12 86 16V42H112Q116 42 116 46V82Q116 86 112 86H86V112Q86 116 82 116H46Q42 116 42 112V86H16Q12 86 12 82V46Q12 42 16 42H42V16Q42 12 46 12Z'
arrows=''.join(f'<path transform="rotate({a} 64 64)" d="M64 21L74 35H54Z" fill="#fff"/>' for a in(0,90,180,270))
home='<path d="M64 34L95 62H86V90H71V72H57V90H42V62H33Z" fill="#fff" filter="url(#sh)"/>'
B=[circle(text(s,64,91,76)) for s in 'ABXY']+[shape(L,LG,text('L',64,92,70)),shape(R,RG,text('R',64,92,70)),
   shape(ZL,ZLG,text('ZL',66,95,64,.9)),shape(ZR,ZRG,text('ZR',62,95,64,.9)),pressed('L'),pressed('R'),stick('L'),stick('R'),
   circle(bar(56.5,35,15,58)+bar(35,56.5,58,15)),circle(bar(34,56,60,16)),circle(home),shape(D,'M47 17H81V40Q64 48 47 40Z',arrows)]
def svg(body,size=C,k=1):
    with tempfile.TemporaryDirectory() as d:
        open(d+'/a.svg','w').write(f'<svg xmlns="http://www.w3.org/2000/svg" width="{size*k}" height="{size*k}" viewBox="0 0 {size} {size}">{DEFS}{body}</svg>')
        subprocess.run(['rsvg-convert',d+'/a.svg','-o',d+'/a.png'],check=True); return Image.open(d+'/a.png').convert('RGBA').copy()
S=Image.new('RGBA',(C*18,C*2))
for i,b in enumerate(B):
    p=svg(b); S.paste(p,(i*C,0)); S.paste(p,(i*C,C))
for i,s in((16,'L'),(17,'R')):  # the letter on a dark oval, over the "LS" / "RS" of the sticks with arrows
    o=Image.new('L',(C,C)); ImageDraw.Draw(o).ellipse((4,2,123,125),fill=255); o=o.filter(ImageFilter.GaussianBlur(3))
    p=Image.new('RGBA',(C,C),(46,48,54,0)); p.putalpha(o); p.alpha_composite(svg(text(s,64,102,106,.8))); S.paste(p,(i*C,0)); S.paste(p,(i*C,C))
def save(img,name,mode='RGBA'):
    img.save(ART+name+'.png',optimize=True); d=open(ART+name+'.png','rb').read()
    open(ART+name+'.inc','w').write('// tools/svr/make_prompt_art.py\n'+''.join(','.join(map(str,d[i:i+32]))+',\n' for i in range(0,len(d),32))); print(name,img.size,len(d))
save(S,'nx_buttons')

# The controller, cut out, a little brighter than the photograph: it is shown small, on dark panels.
P=Image.open(sys.argv[1]+'/assets/controllers/pro-controller-angled/pro_controller_angled.png').convert('RGBA'); P=P.crop(P.getbbox())
def pad(w,h,glow=1.28):
    p=P.resize((w,h),Image.LANCZOS); a=p.getchannel('A').point(lambda v:0 if v<40 else min(255,int((v-40)*1.4)))
    q=p.convert('RGB').point(lambda v:min(255,int(255*(v/255)**(1/glow)))); q=ImageEnhance.Contrast(q).enhance(1.12).filter(ImageFilter.UnsharpMask(1,90,0)); q=q.convert('RGBA'); q.putalpha(a); return q
def grow(a,px,k=8):  # a smooth outline 'px' wide around a silhouette
    b=a.resize((a.width*k,a.height*k),Image.LANCZOS).point(lambda v:255 if v>127 else 0)
    r=int(px*k); b=b.filter(ImageFilter.GaussianBlur(k))
    b=b.point(lambda v:255 if v>127 else 0)
    n=r
    while n>0: s=min(n,4); b=b.filter(ImageFilter.MaxFilter(2*s+1) if s!=4 else ImageFilter.MaxFilter(9)); n-=s
    return b.filter(ImageFilter.GaussianBlur(k*.4)).resize(a.size,Image.LANCZOS)
def placed(size,w,h,cx,cy):
    img=Image.new('RGBA',size); img.paste(pad(w,h),(round(cx-w/2),round(cy-h/2))); return img
def legible(img,box,size,squeeze=1.0):  # the pad's own buttons; only their engraved letters drawn again, in plain light grey
    x0,y0,w,h=box; k=8; m=Image.new('L',(img.width*k,img.height*k)); d=ImageDraw.Draw(m)
    f=ImageFont.truetype('/usr/share/fonts/liberation/LiberationSans-Regular.ttf',round(size*k))
    for c,(u,v) in(('X',(.7835,.427)),('Y',(.6995,.519)),('A',(.8635,.519)),('B',(.7815,.622))):
        g=Image.new('L',(round(size*k*1.4),)*2); ImageDraw.Draw(g).text((g.width/2,g.height/2),c,font=f,fill=235,anchor='mm',stroke_width=round(k*.12),stroke_fill=235)
        g=g.resize((max(1,round(g.width*squeeze)),g.height)); m.paste(g,(round((x0+u*w)*k-g.width/2),round((y0+v*h)*k-g.height/2)))
    ink=Image.new('RGBA',img.size,(232,235,240,0)); ink.putalpha(m.resize(img.size,Image.LANCZOS)); img.alpha_composite(ink)
A=Image.new('RGBA',(256,384))
wide=placed((256,128),212,120,128,64); legible(wide,(22,4,212,120),8.5)
ring=grow(wide.getchannel('A'),0); outer=grow(ring,2.8)
line=Image.new('RGBA',(256,128),(255,255,255,0)); line.putalpha(ImageChops.subtract(outer,ring))
small=placed((128,128),98,78,64,64)
sil=grow(small.getchannel('A'),0); edge=grow(sil,1.4)
white=Image.new('RGBA',(128,128),(255,255,255,0)); white.putalpha(edge); lit=white.copy(); lit.alpha_composite(small)
dark=white.copy(); black=Image.new('RGBA',(128,128),(0,0,0,0)); black.putalpha(sil); dark.alpha_composite(black)
A.paste(wide,(0,0)); A.paste(line,(0,128)); A.paste(lit,(0,256)); A.paste(dark,(128,256)); save(A,'nx_controller')

# The tip screen's diagram: the part of the game's page with its controller, 392 x 268 at (316, 104), drawn anew with the
# game's callouts (their label ends stay where the labels are).
X0,Y0,W,H=316,104,392,268
page=Image.open('out/prompts/FF91A2F2D53B4E15.dds').convert('RGBA'); T=page.crop((X0,Y0,X0+W,Y0+H)); bg=page.getpixel((330,330)); print('panel',bg)
K=4; big=Image.new('RGBA',(W*K,H*K),bg); cw,ch=300,170; ox,oy=(512-X0)-cw//2,(232-Y0)-ch//2
p=pad(cw*K,ch*K,1.4); o=grow(p.resize((cw*2,ch*2)).getchannel('A'),1.2,2).resize(p.size,Image.LANCZOS)
rim=Image.new('RGBA',p.size,(190,196,206,0)); rim.putalpha(o); big.alpha_composite(rim,(ox*K,oy*K)); big.alpha_composite(p,(ox*K,oy*K))
at=lambda u,v:(ox+u*cw,oy+v*ch)
# label end (page) -> the part: the same order of labels as the game's.
ends=[((630,117),(607,117),(.6995,.519)),((698,163),None,(.7835,.427)),((698,199),None,(.8635,.519)),((698,235),None,(.7815,.622)),
      ((702,307),None,(.638,.745)),((322,193),None,(.165,.47)),((322,261),None,(.365,.405)),((322,330),None,(.335,.735))]
d=ImageDraw.Draw(big)
def seg(a,b,w,c): d.line((a[0]*K,a[1]*K,b[0]*K,b[1]*K),fill=c,width=round(w*K))
lines=[]
for e,mid,uv in ends:
    q=at(*uv); e=(e[0]-X0,e[1]-Y0); f=(mid[0]-X0,mid[1]-Y0) if mid else e
    if uv[0]>.65: n=((f[0]-q[0])**2+(f[1]-q[1])**2)**.5; q=(q[0]+(f[0]-q[0])*10.5/n,q[1]+(f[1]-q[1])*10.5/n)
    pts=[e]+([(mid[0]-X0,mid[1]-Y0)] if mid else [])+[q]; lines.append((pts,e))
for w,c in((4.2,(12,12,16,255)),(2,(255,255,255,255))):
    for pts,e in lines:
        for a,b in zip(pts,pts[1:]): seg(a,b,w,c)
for pts,e in lines:
    r=5; d.ellipse([(e[0]-r-1)*K,(e[1]-r)*K,(e[0]+r+1)*K,(e[1]+r)*K],fill=(255,255,255,255))
T2=big.resize((W,H),Image.LANCZOS); legible(T2,(ox,oy,cw,ch),12); save(T2,'nx_tip_pad')

v=Image.new('RGB',(1536,1180),(95,70,80)); s2=S.resize((1536,1536*2//18)); v.paste(s2,(0,0),s2)
for i,z in enumerate((32,24,20)):
    q=S.crop((0,0,C*16,C)).resize((16*z,z),Image.LANCZOS); v.paste(q,(10,180+i*36),q)
a2=A.resize((512*3//2,768*3//2//1),Image.LANCZOS).crop((0,0,768,1152)); v.paste(a2.resize((600,900)),(0,290),a2.resize((600,900)))
v.paste(T,(620,300)); v.paste(T2,(620,560)); v.paste(T2.resize((392*3//2,236*3//2)),(1020-90,810)); v.save('out/prompts/nx.png')
