"""From the rendered shares (job.sh: fNN.*, rN.*, kNN.png, b0.png, b1.png) to the plugin's pictures and src/Keys.h. assets.py RENDERDIR REPO [frame ...]"""
import sys,os,json,math,glob,numpy as np,cv2,bpy,OpenEXR
H_=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H_)
from compose import *
R,REPO=sys.argv[1],sys.argv[2]; OUT=REPO+'/res/gui'; K=1.25; REF=16; ROOMS=5; OPEN=lambda i:-.5+1.5*i/(N-1); FIRE=float(os.environ.get('FIRE','2.0'))*np.array([1.,.74,.30],'f4'); N=21; Y0,Y1=56,690; SH=round(640*K)
def exr(p): c=OpenEXR.File(p).channels(); return c['RGBA' if 'RGBA' in c else 'RGB'].pixels[...,:3].astype('f4')
def tone(a,name):      # Blender's own film: linear -> what one sees, as in the accepted picture
    sc=bpy.context.scene; sc.view_settings.view_transform='AgX'; sc.view_settings.look='AgX - Medium High Contrast'; sc.view_settings.exposure=.3; sc.render.image_settings.file_format='PNG'; sc.render.image_settings.color_mode='RGB'; sc.render.image_settings.color_depth='16'
    f='/tmp/tone_%s_%d'%(name,os.getpid()); OpenEXR.File({'type':OpenEXR.scanlineimage,'compression':OpenEXR.ZIPS_COMPRESSION},{'RGB':a.astype('f2')}).write(f+'.exr'); im=bpy.data.images.load(f+'.exr'); im.colorspace_settings.name='Linear Rec.709'; im.save_render(f+'.png',scene=sc); bpy.data.images.remove(im); q=cv2.imread(f+'.png',cv2.IMREAD_UNCHANGED)[...,::-1].astype('f4')/65535; os.remove(f+'.exr'); os.remove(f+'.png'); return q
def rgba(p): return cv2.cvtColor(cv2.imread(p,cv2.IMREAD_UNCHANGED),cv2.COLOR_BGRA2RGBA).astype('f4')/255
def jpg(a,p,q=88,full=False): cv2.imwrite(p,a[...,::-1],[cv2.IMWRITE_JPEG_QUALITY,q,cv2.IMWRITE_JPEG_PROGRESSIVE,0,cv2.IMWRITE_JPEG_OPTIMIZE,1]+([cv2.IMWRITE_JPEG_SAMPLING_FACTOR,cv2.IMWRITE_JPEG_SAMPLING_FACTOR_444] if full else []))
def words(L): return L.words(lambda k,i:False,True)
def layer(p): c=OpenEXR.File(p).channels(); return c['RGBA'].pixels.astype('f4')
def bleed(q):      # premultiplied -> the colour alone, drawn out past its edge, so that no foreign light sits on the outline
    a=q[...,3:]; c=q[...,:3].copy(); w=a[...,0].copy(); c[w<.02]=0; w[w<.02]=0; o=np.where(w[...,None]>.35,c/np.maximum(w,1e-4)[...,None],0); have=(w>.35).astype('f4'); num,den=c.copy(),w.copy()
    for r in (1.2,3,8,24,70): n_,d_=cv2.GaussianBlur(num,(0,0),r),cv2.GaussianBlur(den,(0,0),r); f=np.clip(d_/.02,0,1)*(1-have); o+=(n_/np.maximum(d_,1e-6)[...,None])*f[...,None]; have=have+f
    return o
class Desk:      # the finishing of compose.py for one layer at a time: light, shadow and glow come from the whole picture
    def __init__(d): d.L=Look(K); d.b=rgba(R+'/b0.png'); d.b=cv2.copyMakeBorder(d.b,0,max(0,d.L.H-d.b.shape[0]),0,0,cv2.BORDER_REPLICATE)[:d.L.H]; d.y0=d.L.y0; d.room=[exr('%s/r%d.room.exr'%(R,j)) for j in range(ROOMS+1)]
    def whole(d,lin_,name):      # lin_: the whole scene, linear
        L=d.L; D=tone(lin_,name); d.A=L.rays(D); Z=L.board(L.scene(D,d.A),d.b); b=np.clip(Z-.62,0,3); sm=cv2.resize(b,(L.W//4,L.H//4),interpolation=cv2.INTER_AREA); d.B=cv2.resize(sum(w*cv2.GaussianBlur(sm,(0,0),r*K/4) for r,w in ((5,.22),(16,.16),(48,.10))),(L.W,L.H),interpolation=cv2.INTER_CUBIC); d.F=Z; return d.film(Z+d.B)
    def film(d,Z): im=np.clip(Z,0,None)**(1/2.2); im=np.where(im>.8,.8+.2*np.tanh((im-.8)/.2),im); im+=np.random.default_rng(1).normal(size=(d.L.H,d.L.W,1))*.0035; return np.clip(im,0,1)*255
    def alone(d,lin_,name): return d.film(d.L.board(d.L.scene(tone(lin_,name),d.A),d.b,False)+d.B)      # without the wood itself, with its shadow
    def room_at(d,o): f=(o+.5)/1.5*(ROOMS-1); i=min(ROOMS-2,int(f)); return d.room[i]*(1-f+i)+d.room[i+1]*(f-i)
cut=lambda a,b:a[b[1]:b[1]+b[3],b[0]:b[0]+b[2]]
def png(a,p): cv2.imwrite(p,(np.clip(a,0,1)*255+.5).astype('u1'),[cv2.IMWRITE_PNG_COMPRESSION,9])
def frame(i):
    d=Desk(); f='%s/f%02d'%(R,i); info=json.load(open(f+'.json')); q=layer(f+'.base.exr'); a=q[...,3]; full=np.zeros((d.L.H,d.L.W),'f4'); h_=min(q.shape[0],d.L.H-d.y0); full[d.y0:d.y0+h_]=a[:h_]
    d.whole(d.room_at(OPEN(i))*(1-a[...,None])+q[...,:3],'w%d'%i); base=bleed(q)
    y1=min(d.L.H,d.y0+round(640*K)); on=full>.004; on[y1:]=False; ys,xs=np.where(on); box=[int(xs.min())//4*4,int(ys.min())//4*4]; box+=[int(min(d.L.W,xs.max()+4))//4*4-box[0],int(min(y1,ys.max()+4))//4*4-box[1]]
    jpg((cut(d.alone(base,'b%d'%i),box)+.5).astype('u1'),'%s/s%02d.jpg'%(OUT,i),88); png(cut(full,box),'%s/s%02da.png'%(OUT,i)); boxes=[box]
    def place(x,y,w,h): X,Y=round(x*K),round(y*K); return X,Y
    lit=base.copy()
    for k,B in enumerate(info['fires']): X,Y=place(*B); g=layer(f+'.fire%d.exr'%k)[...,:3]; g=g[:lit.shape[0]-Y,:lit.shape[1]-X]; lit[Y:Y+g.shape[0],X:X+g.shape[1]]+=g*FIRE
    lit=d.alone(lit,'l%d'%i); down=q.copy()
    for k,B in enumerate(info['ends']): X,Y=place(*B); g=layer(f+'.down%d.exr'%k); g=g[:down.shape[0]-Y,:down.shape[1]-X]; down[Y:Y+g.shape[0],X:X+g.shape[1]]=g
    da=np.zeros_like(full); da[d.y0:d.y0+h_]=down[:h_,:,3]; down=d.alone(bleed(down),'e%d'%i)
    for n,pic,B in (('g',lit,info['fires']),('e',down,info['ends'])):
        for k in (0,1):
            x,y,w,h=B[k]; X,Y=round(x*K),round(y*K)+d.y0; X2,Y2=min(d.L.W,X+round(w*K)),min(y1,Y+round(h*K)); b=[X,Y,X2-X,Y2-Y]; jpg((cut(pic,b)+.5).astype('u1'),'%s/%s%02d%s.jpg'%(OUT,n,i,'lr'[k]),87); boxes.append(b)
            if n=='e': png(cut(da,b),'%s/e%02d%sa.png'%(OUT,i,'lr'[k]))
    rows=[]; up=d.y0/K
    for k in (0,1):
        q_=[]
        for P in info['rows'][k]:
            P=np.array(P,'f4'); P[:,1]+=up; ax=P[4:].mean(0)-P[:4].mean(0); ax/=np.linalg.norm(ax); c=P.mean(0); l=(P-c)@ax; t_=(P-c)@np.array([-ax[1],ax[0]]); c=c+ax*(l.max()+l.min())/2+np.array([-ax[1],ax[0]])*(t_.max()+t_.min())/2; q_.append((*c,*ax,(l.max()-l.min())/2,min((t_.max()-t_.min())/2,17.)))
        rows.append(q_)
    return i,[[v/K for v in b] for b in boxes],[[list(map(float,r)) for r in q_] for q_ in rows]
def rooms():      # the room with the instrument's shadow at five places, and what stands before it: candle, glass, the wood round the picture
    d=Desk(); a,b=round(Y0*K),round(Y1*K); ref=cv2.imread(OUT+'/panel_ref.png')[...,::-1].astype('f4'); y=(np.arange(d.L.H)/K)[:,None,None]; s=lambda a,b,v:(lambda q:q*q*(3-2*q))(np.clip((v-a)/(b-a),0,1)); w=s(58,80,y)*(1-s(676,688,y))
    I=layer('%s/f%02d.base.exr'%(R,REF)); mix=d.room[ROOMS]*(1-I[...,3:])+I[...,:3]; d.whole(mix,'rr'); A,B=d.A,d.B; edge=ref*(1-w)
    for j in range(ROOMS): d.whole(d.room[j],'r%d'%j); d.A,d.B=A,B; Z=d.L.board(d.L.scene(tone(d.room[j],'q%d'%j),A),d.b); jpg((edge+d.film(Z+B)*w)[a:b].__add__(.5).astype('u1'),'%s/r%d.jpg'%(OUT,j),88)
    H_s,W_s=d.room[0].shape[:2]; fore=np.zeros((H_s,W_s,4),'f4'); wine=np.zeros((H_s,W_s),'f4'); with_=mix.copy()
    for n,(x,y_,w_,h_) in (('l',(0,380,220,260)),('r',(1280,380,220,260))):
        X,Y=round(x*K),round(y_*K); q=layer('%s/r%d.fore%s.exr'%(R,ROOMS,n)); hh,ww=min(q.shape[0],H_s-Y),min(q.shape[1],W_s-X); fore[Y:Y+hh,X:X+ww]=q[:hh,:ww]; with_[Y:Y+hh,X:X+ww]=exr('%s/r%d.with%s.exr'%(R,ROOMS,n))[:hh,:ww]
        if n=='r': v=layer('%s/r%d.wine.exr'%(R,ROOMS))[...,:3].max(-1); wine[Y:Y+hh,X:X+ww]=np.clip(v[:hh,:ww],0,1)
    wine=cv2.GaussianBlur(np.clip(wine*1.5-.25,0,1),(0,0),.8); al=fore[...,3].copy(); col=bleed(fore) ; thin=np.clip(fore[...,:3]/np.maximum(al,1e-3)[...,None],0,40); col=np.where(al[...,None]>.02,thin,col); calm=with_/(1+2.6*with_.max(-1,keepdims=True)); calm*=np.array([1.,.72,.62],'f4'); col=col*(1-wine[...,None])+calm*wine[...,None]; al=np.maximum(al,wine*.96)
    F=d.alone(col,'ff'); G=np.zeros((d.L.H,d.L.W),'f4'); h2=min(H_s,d.L.H-d.y0); G[d.y0:d.y0+h2]=al[:h2]; wood=d.b[...,3]; near=np.maximum(wood,1-w[...,0]); out=ref*near[...,None]+F*(1-near[...,None]); alpha=1-(1-G)*(1-near); jpg((out[a:b]+.5).astype('u1'),OUT+'/top.jpg',90,True); png(alpha[a:b],OUT+'/topa.png')
def strip(j):
    L=Look(K); b0=rgba(R+'/b0.png'); L.board(np.zeros((L.H,L.W,3),'f4'),b0); q=rgba('%s/k%02d.png'%(R,j)); f=b0.copy(); x,y=round(60*K),round((KY-40)*K); f[y:y+q.shape[0],x:x+q.shape[1]]=q; m,t=words(L); D=np.zeros((SH,L.W,3),'f4'); a=L.end(L.write(L.board(L.scene(D,np.zeros((L.H,L.W,3),'f4')),f),m,t)); jpg(a[y:y+q.shape[0],x:x+q.shape[1]],'%s/k%02d.jpg'%(OUT,j),88,True)
def panels():
    L=Look(K); I=layer('%s/f%02d.base.exr'%(R,REF)); D=tone(exr('%s/r%d.room.exr'%(R,ROOMS))*(1-I[...,3:])+I[...,:3],'p'); A=L.rays(D); q=[]
    for i,on in ((0,False),(1,True)): m,t=L.words(lambda k,i:on,True); q.append(L.end(L.write(L.board(L.scene(D,A),rgba(R+'/b%d.png'%i)),m,t)))
    cv2.imwrite(OUT+'/panel_ref.png',q[0][...,::-1]); jpg(q[0],OUT+'/panel.jpg',90,True); jpg(q[1],OUT+'/lit.jpg',88,True)
def keys(F):
    n=lambda v:', '.join('%.1ff'%x if abs(x-round(x))>.04 else '%d'%round(x) for x in v); e=lambda v:'{ '+', '.join('%.3ff'%x for x in v)+' }'; F=sorted(F); from PIL import ImageFont as IF; ft=IF.truetype(H_+'/fonts/Amarante-Regular.ttf',185); wid=lambda t,sp:ft.getlength(t)/10+sp*(len(t)-1); W_=[(x,y,wid(t,1.)+30) for t,x,y in WORDS]
    o='''/* made by tools/design/assets.py: where things are on the panel */
#pragma once
static constexpr float SCENE_AT = %.2ff; static constexpr int FRAMES = %d, ROOMS = 5, SCENE_Y0 = %d, SCENE_Y1 = %d, HELP_X = %d, CUP_X = %d, HEAD_Y = %d;
static constexpr float KNOB_X[12] = { %s }, KNOB_Y = %d, BEAD_X[] = { %s }, BEAD_Y[] = { %s }, FLAME_X = %.1ff, FLAME_Y = %.1ff;
static constexpr int WORDS = %d; static constexpr float WORD_X[] = { %s }, WORD_Y[] = { %s }, WORD_W[] = { %s }, KEYSLOT[4] = { %s }, SCALESLOT[4] = { %s };
'''%(round(SCY*K)/K,len(F),Y0,Y1,HX1,HX2,HY,n(KX),KY,n([q[1] for q in SWT]),n([q[2] for q in SWT]),95.,540.,len(W_),n([w[0] for w in W_]),n([w[1] for w in W_]),n([w[2] for w in W_]),*(n((q[0],q[1],q[2]-q[0],q[3]-q[1])) for q in (KEYSLOT,SCALESLOT)))
    o+='/* for every place of the bellows: its picture, the glow behind the carving left and right, the ends with the buttons down left and right (x, y, width, height) */\nstatic constexpr float BOXES[%d][5][4] = {\n'%len(F)+',\n'.join('    { '+', '.join('{ '+n(b)+' }' for b in f[1])+' }' for f in F)+' };\n'
    o+='/* the rows of buttons: middle, direction, half length and half width */\nstatic constexpr float ROWS[%d][2][9][6] = {\n'%len(F)+',\n'.join('    { '+', '.join('{ '+', '.join(e(r) for r in f[2][k])+' }' for k in (0,1))+' }' for f in F)+' };\n'; open(REPO+'/src/Keys.h','w').write(o)
if __name__=='__main__':      # one process per share: Blender does not like to be forked
    a=sys.argv[3:]; os.makedirs(OUT,exist_ok=True)
    if a and a[0]=='f': [json.dump(frame(int(i)),open('%s/keys%02d.json'%(R,int(i)),'w')) for i in a[1:]]
    elif a and a[0]=='k': [strip(int(i)) for i in a[1:]]
    elif a and a[0]=='r': panels(); rooms(); os.remove(OUT+'/panel_ref.png')
    elif a and a[0]=='h': keys([json.load(open('%s/keys%02d.json'%(R,i))) for i in range(N)])
    elif a and a[0]=='p': panels(); rooms(); os.remove(OUT+'/panel_ref.png'); keys([json.load(open('%s/keys%02d.json'%(R,i))) for i in range(N)])      # only the board has changed
    else:
        import subprocess; panels(); rooms(); jobs=[('f',i) for i in range(N)]+[('k',i) for i in range(64)]; lot=[[j for j in jobs[c::2] if j[0]==m] for c in (0,1) for m in 'fk']
        run=lambda q:subprocess.Popen(['sh','-c',' && '.join("'%s' '%s' '%s' '%s' %s %s"%(sys.executable,__file__,R,REPO,l[0][0],' '.join(str(j[1]) for j in l)) for l in q)]); ps=[run(lot[:2]),run(lot[2:])]; assert not any(p.wait() for p in ps)
        os.remove(OUT+'/panel_ref.png'); keys([json.load(open('%s/keys%02d.json'%(R,i))) for i in range(N)])
