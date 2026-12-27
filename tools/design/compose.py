"""The panel as it looks in use: compose.py SCENE.png FRONT.png OUT.png [scale]. The steps are functions: assets.py makes the plugin's pictures with them."""
import sys,os,numpy as np,cv2
from PIL import Image,ImageDraw,ImageFont
H_=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H_); from place import *
lin=lambda a:a**2.2; FOIL=np.array([.70,.52,.29],'f4')
class Look:
    def __init__(o,K): o.K=K; o.W,o.H=round(1500*K),round(PH*K); o.y0=round(SCY*K); o.yy,o.xx=np.mgrid[0:o.H,0:o.W].astype('f4'); o.hot=None
    def rays(o,S):      # light falls through the clock: shafts from what is bright there, and dust in them. S: 0..1 display values, the scene alone
        K,W,H=o.K,o.W,o.H; Z=np.zeros((H,W,3),'f4'); L=lin(S.astype('f4')); Z[o.y0:o.y0+L.shape[0]]=L[:H-o.y0]
        q=4; sm=cv2.resize(Z,(W//q,H//q),interpolation=cv2.INTER_AREA); hy,hx=sm.shape[:2]; ys,xs=np.mgrid[0:hy,0:hx].astype('f4'); cx,cy=hx*.5,hy*.40; m=np.clip(1.25-np.hypot((xs-cx)/(hx*.36),(ys-hy*.36)/(hy*.40)),0,1); br=np.clip(sm-.16,0,1)*m[...,None]*(np.hypot(xs-cx,ys-cy*1.9)<hx*.49)[...,None]; ray=np.zeros(sm.shape,"f4"); 
        for t in np.linspace(0,1,48): f=1-.62*t; ray+=cv2.remap(br.astype("f4"),(cx+(xs-cx)*f).astype("f4"),(cy+(ys-cy)*f).astype("f4"),cv2.INTER_LINEAR)*float((1-t)**1.1)
        ray=cv2.resize(cv2.GaussianBlur(ray/24,(0,0),1.2),(W,H),interpolation=cv2.INTER_CUBIC); rg=np.random.default_rng(5); d=np.zeros((H,W),'f4')
        for _ in range(260): x,y,r_=rg.uniform(0,W),rg.uniform(60*K,BOT*K),rg.uniform(.5,1.5)*K; cv2.circle(d,(int(x*8),int(y*8)),int(r_*8),float(rg.uniform(.15,.9)),-1,cv2.LINE_AA,3)
        d=cv2.GaussianBlur(d,(0,0),.7*K); A=np.maximum(ray,0)*np.array([1.,.70,.36])*.70+(d[...,None]*(np.maximum(ray,0)*2.2+.012))*np.array([1.,.75,.42])
        return A
    def scene(o,S,A):
        K,W,H=o.K,o.W,o.H; xx,yy=o.xx,o.yy; Z=np.zeros((H,W,3),'f4'); L=lin(S.astype('f4')); Z[o.y0:o.y0+L.shape[0]]=L[:H-o.y0]; Z=Z+A
        u,v=xx/W-.5,(yy/K-(TOP+BOT)/2)/(BOT-TOP); Z*=(1-.62*np.clip(np.sqrt((u*1.2)**2*2.2+v**2*.9)-.40,0,1)**1.1)[...,None]; Z=np.maximum(Z,0)**1.10*1.12
        return Z
    def board(o,Z,fr):      # the wood round the picture: its shadow, its tone
        K,yy=o.K,o.yy; a=fr[...,3]; sh=np.maximum(cv2.GaussianBlur(np.roll(a,round(7*K),0),(0,0),9*K),cv2.GaussianBlur(a,(0,0),3*K)*.8); sh[yy/K>(TOP+BOT)/2]=(cv2.GaussianBlur(a,(0,0),5*K)*.8)[yy/K>(TOP+BOT)/2]; Z*=(1-.80*np.clip(sh,0,1))[...,None]; F=lin(np.where(a[...,None]>1e-3,fr[...,:3],0)); o.hot=cv2.GaussianBlur(F.max(-1),(0,0),30*K) if o.hot is None else o.hot; F=F*np.clip(.16/np.maximum(o.hot,.16),.38,1)[...,None]**.9; F[:round(200*K)]*=np.array([1.04,.84,.62],'f4'); return Z*(1-a[...,None])+F*a[...,None]
    def words(o,on,alone=False):    # on(kind, index) -> alight. alone: without what the plugin writes itself
        K,W,H=o.K,o.W,o.H; q=2*K; new=lambda:Image.new('L',(W*2,H*2),0)
        def put(im,x,y,t,s,sp=0.):
            d=ImageDraw.Draw(im); f=ImageFont.truetype(H_+'/fonts/Amarante-Regular.ttf',int(s*q)); w=[d.textlength(c,font=f)+sp*q for c in t]; w[-1]-=sp*q; X=x*q-sum(w)/2; b=f.getbbox('H'); oy=(b[1]+b[3])/2
            for c,a in zip(t,w): d.text((X,y*q-oy),c,font=f,fill=255,stroke_width=round(.28*q),stroke_fill=255); X+=a
        quiet,lit=new(),new(); tag=Image.open(H_+'/../../res/swtdr34mz-tag.png').convert('RGBA').split()[3]; hh=int(27*q); tag=tag.resize((int(tag.width*hh/tag.height),hh),Image.LANCZOS); quiet.paste(255,(int(42*q),int((HY-13.5)*q)),tag)
        for i,(t,x) in enumerate(INST): put(lit if on('inst',i) else quiet,x,HY,t,18.5,1.3)
        for i,(t,x,y) in enumerate(WORDS): put(lit if on('word',i) else quiet,x,y,t,18.5,1.0)
        if not alone:
            d=ImageDraw.Draw(quiet)
            for x in (HX1,HX2): d.ellipse([(x-13)*q,(HY-13)*q,(x+13)*q,(HY+13)*q],outline=255,width=int(1.7*q))
            put(quiet,HX1,HY,'?',18); X,Y=HX2-7.2,HY-6.2; p=lambda P:[((X+u*.92)*q,(Y+v*.92)*q) for u,v in P]; d.polygon(p([(1.2,3.6),(11.8,3.6),(11.8,8.4),(11,10.8),(9.6,11.9),(8,12.2),(5,12.2),(3.4,11.9),(2,10.8),(1.2,8.4)]),fill=255); d.rounded_rectangle([*p([(.4,2.2)])[0],*p([(12.6,4)])[0]],.7*q,fill=255); d.arc([*p([(9.6,4.4)])[0],*p([(15.4,9.6)])[0]],-80,95,fill=255,width=int(1.5*q))
            xm=(SLOT[0]+SLOT[2])/2; put(lit,xm-14,HY,'INIT',23,2.4); put(lit,1424,HY,'SAVE',16,.9); put(lit,(KEYSLOT[0]+KEYSLOT[2])/2,LY,'AUTO',18.5,1.0); d=ImageDraw.Draw(lit)
            for x,s in ((1186,-1),(1384,1)): d.polygon([((x-s*4)*q,(HY-6.5)*q),((x-s*4)*q,(HY+6.5)*q),((x+s*6)*q,HY*q)],fill=255)
        f=lambda im:np.asarray(im.resize((W,H),Image.LANCZOS)).astype('f4')/255; return f(quiet),f(lit)
    def write(o,Z,m,t):
        K=o.K; Z*=(1-.45*np.clip(cv2.GaussianBlur(m,(0,0),3.*K)*1.6,0,1))[...,None]; lum=cv2.GaussianBlur(Z.max(-1),(0,0),12*K); ed=np.clip(np.roll(m,(round(-K),round(-K)),(0,1))-m,0,1); Z*=(1-.55*ed)[...,None]; Z=Z*(1-m[...,None])+m[...,None]*FOIL*(.62+.9*lum/(lum+.12))[...,None]; g=lambda r:cv2.GaussianBlur(t,(0,0),r*K); Z=Z*(1-.92*t[...,None]); Z+=(1.05*t+.30*g(3)+.42*g(9))[...,None]*np.array([1.,.25,.022],'f4')*1.35+(.42*t)[...,None]*np.array([1.,.62,.22],'f4')
        return Z
    def end(o,Z):
        K,W,H=o.K,o.W,o.H; b=np.clip(Z-.62,0,3); sm=cv2.resize(b,(W//4,H//4),interpolation=cv2.INTER_AREA); Z+=cv2.resize(sum(w*cv2.GaussianBlur(sm,(0,0),r*K/4) for r,w in ((5,.22),(16,.16),(48,.10))),(W,H),interpolation=cv2.INTER_CUBIC)
        im=np.clip(Z,0,None)**(1/2.2); im=np.where(im>.8,.8+.2*np.tanh((im-.8)/.2),im); im+=np.random.default_rng(1).normal(size=(H,W,1))*.0035
        return (np.clip(im,0,1)*255+.5).astype('u1')
if __name__=='__main__':
    o=Look(float(sys.argv[4]) if len(sys.argv)>4 else 1.); f=lambda p,m,z:np.asarray(Image.open(p).convert(m).resize(z,Image.LANCZOS)).astype('f4')/255
    S=f(sys.argv[1],'RGB',(o.W,round(640*o.K))); m,t=o.words(lambda k,i:i==0 if k=='inst' else i in (0,4,7,14,18,21)); Image.fromarray(o.end(o.write(o.board(o.scene(S,o.rays(S)),f(sys.argv[2],'RGBA',(o.W,o.H))),m,t))).save(sys.argv[3])
