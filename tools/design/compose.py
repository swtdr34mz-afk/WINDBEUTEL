"""The panel as it looks in use: compose.py SCENE.png FRONT.png OUT.png [scale]"""
import sys,os,numpy as np,cv2
from PIL import Image,ImageDraw,ImageFont
H_=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H_); from place import *
K=float(sys.argv[4]) if len(sys.argv)>4 else 1.; W,H=round(1500*K),round(960*K); k=4
sc=Image.open(sys.argv[1]).convert('RGB').resize((W,round(580*K)),Image.LANCZOS); fr=np.asarray(Image.open(sys.argv[2]).convert('RGBA').resize((W,H),Image.LANCZOS)).astype('f4')/255
lin=lambda a:a**2.2; Z=np.zeros((H,W,3),'f4'); S=lin(np.asarray(sc).astype('f4')/255); y0=round((TOP-6)*K); Z[y0:y0+S.shape[0]]=S[:H-y0]
yy,xx=np.mgrid[0:H,0:W].astype('f4'); u,v=xx/W-.5,(yy/K-(TOP+BOT)/2)/(BOT-TOP); Z*=(1-.42*np.clip(np.sqrt((u*1.25)**2*2.4+v**2*1.1)-.42,0,1)**1.1)[...,None]
a=fr[...,3]; sh=np.maximum(cv2.GaussianBlur(np.roll(a,round(7*K),0),(0,0),9*K),cv2.GaussianBlur(a,(0,0),3*K)*.8); sh[yy/K>(TOP+BOT)/2]=(cv2.GaussianBlur(a,(0,0),5*K)*.8)[yy/K>(TOP+BOT)/2]; Z*=(1-.80*np.clip(sh,0,1))[...,None]; F=lin(np.where(a[...,None]>1e-3,fr[...,:3],0)); Z=Z*(1-a[...,None])+F*a[...,None]
font=lambda s:ImageFont.truetype(H_+'/fonts/JosefinSans-Bold.ttf',int(s*k*K)); new=lambda:Image.new('L',(W*2,H*2),0)      # drawn at 2x
def down(im): return np.asarray(im.resize((W,H),Image.LANCZOS)).astype('f4')/255
def put(im,x,y,t,s,sp=0.,al='m'):
    q=2*K; d=ImageDraw.Draw(im); f=ImageFont.truetype(H_+'/fonts/JosefinSans-Bold.ttf',int(s*q)); w=[d.textlength(c,font=f)+sp*q for c in t]; w[-1]-=sp*q; X=x*q-(sum(w)/2 if al=='m' else 0); b=f.getbbox('H'); oy=(b[1]+b[3])/2
    for c,a in zip(t,w): d.text((X,y*q-oy),c,font=f,fill=255); X+=a
FOIL=np.array([.70,.58,.40],'f4'); q=2*K
quiet,lit=new(),new()
tag=Image.open(H_+'/../../res/swtdr34mz-tag.png').convert('RGBA').split()[3]; hh=int(27*q); tag=tag.resize((int(tag.width*hh/tag.height),hh),Image.LANCZOS); quiet.paste(255,(int(42*q),int((HY-13.5)*q)),tag)
d=ImageDraw.Draw(quiet)
for x in (HX1,HX2): d.ellipse([(x-13)*q,(HY-13)*q,(x+13)*q,(HY+13)*q],outline=255,width=int(1.7*q))
put(quiet,HX1,HY,'?',18); X,Y=HX2-7.2,HY-6.2; p=lambda P:[((X+u*.92)*q,(Y+v*.92)*q) for u,v in P]; d.polygon(p([(1.2,3.6),(11.8,3.6),(11.8,8.4),(11,10.8),(9.6,11.9),(8,12.2),(5,12.2),(3.4,11.9),(2,10.8),(1.2,8.4)]),fill=255); d.rounded_rectangle([*p([(.4,2.2)])[0],*p([(12.6,4)])[0]],.7*q,fill=255); d.arc([*p([(9.6,4.4)])[0],*p([(15.4,9.6)])[0]],-80,95,fill=255,width=int(1.5*q))
for i,(t,x) in enumerate(INST): put(lit if i==0 else quiet,x,HY,t,16.5,1.0)
for i,(t,x) in enumerate(WORDS): put(lit if i in (0,4,7) else quiet,x,WY,t,16.5,.8)
xm=(SLOT[0]+SLOT[2])/2; put(lit,xm-14,HY,'INIT',20,2.2); put(lit,1424,HY,'SAVE',14,.8); d=ImageDraw.Draw(lit)
for x,s in ((1186,-1),(1384,1)): d.polygon([((x-s*4)*q,(HY-6.5)*q),((x-s*4)*q,(HY+6.5)*q),((x+s*6)*q,HY*q)],fill=255)
m=down(quiet); lum=cv2.GaussianBlur(Z.max(-1),(0,0),12*K); ed=np.clip(np.roll(m,(round(-K),round(-K)),(0,1))-m,0,1); Z*=(1-.55*ed)[...,None]; Z=Z*(1-m[...,None])+m[...,None]*FOIL*(.62+.9*lum/(lum+.12))[...,None]
t=down(lit); g=lambda r:cv2.GaussianBlur(t,(0,0),r*K); Z=Z*(1-.92*t[...,None]); Z+=(1.05*t+.30*g(3)+.42*g(9))[...,None]*np.array([1.,.25,.022],'f4')*1.35+(.42*t)[...,None]*np.array([1.,.62,.22],'f4')
b=np.clip(Z-.62,0,3); sm=cv2.resize(b,(W//4,H//4),interpolation=cv2.INTER_AREA); Z+=cv2.resize(sum(w*cv2.GaussianBlur(sm,(0,0),r*K/4) for r,w in ((5,.22),(16,.16),(48,.10))),(W,H),interpolation=cv2.INTER_CUBIC)
im=np.clip(Z,0,None)**(1/2.2); im=np.where(im>.8,.8+.2*np.tanh((im-.8)/.2),im); im+=np.random.default_rng(1).normal(size=(H,W,1))*.0035
Image.fromarray((np.clip(im,0,1)*255+.5).astype('u1')).save(sys.argv[3])
