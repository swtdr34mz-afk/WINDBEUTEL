"""From the rendered shares (job.sh: fNN.*, kNN.png, b0.png, b1.png) to the plugin's pictures and src/Keys.h. assets.py RENDERDIR REPO [frame ...]"""
import sys,os,json,math,glob,numpy as np,cv2,bpy,OpenEXR
H_=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H_)
from compose import *
R,REPO=sys.argv[1],sys.argv[2]; OUT=REPO+'/res/gui'; K=1.25; REF=28; FIRE=float(os.environ.get('FIRE','2.0'))*np.array([1.,.74,.30],'f4'); N=41; Y0,Y1=56,690; SH=round(640*K)
def exr(p): c=OpenEXR.File(p).channels(); return c['RGBA' if 'RGBA' in c else 'RGB'].pixels[...,:3].astype('f4')
def tone(a,name):      # Blender's own film: linear -> what one sees, as in the accepted picture
    sc=bpy.context.scene; sc.view_settings.view_transform='AgX'; sc.view_settings.look='AgX - Medium High Contrast'; sc.view_settings.exposure=.3; sc.render.image_settings.file_format='PNG'; sc.render.image_settings.color_mode='RGB'; sc.render.image_settings.color_depth='16'
    f='/tmp/tone_%s_%d'%(name,os.getpid()); OpenEXR.File({'type':OpenEXR.scanlineimage,'compression':OpenEXR.ZIPS_COMPRESSION},{'RGB':a.astype('f2')}).write(f+'.exr'); im=bpy.data.images.load(f+'.exr'); im.colorspace_settings.name='Linear Rec.709'; im.save_render(f+'.png',scene=sc); bpy.data.images.remove(im); q=cv2.imread(f+'.png',cv2.IMREAD_UNCHANGED)[...,::-1].astype('f4')/65535; os.remove(f+'.exr'); os.remove(f+'.png'); return q
def rgba(p): return cv2.cvtColor(cv2.imread(p,cv2.IMREAD_UNCHANGED),cv2.COLOR_BGRA2RGBA).astype('f4')/255
def jpg(a,p,q=88,full=False): cv2.imwrite(p,a[...,::-1],[cv2.IMWRITE_JPEG_QUALITY,q,cv2.IMWRITE_JPEG_PROGRESSIVE,0,cv2.IMWRITE_JPEG_OPTIMIZE,1]+([cv2.IMWRITE_JPEG_SAMPLING_FACTOR,cv2.IMWRITE_JPEG_SAMPLING_FACTOR_444] if full else []))
def words(L): return L.words(lambda k,i:False,True)
def frame(i):
    f='%s/f%02d'%(R,i); info=json.load(open(f+'.json')); L=Look(K); base=exr(f+'.base.exr'); b0=rgba(R+'/b0.png'); m,t=words(L); D=tone(base,'b%d'%i); A=L.rays(D); done=lambda S:L.end(L.write(L.board(L.scene(S,A),b0),m,t))
    def paste(a,parts,boxes,add):      # add: the light behind the carving, stronger than it was rendered
        a=a.copy()
        for p,(x,y,w,h) in zip(parts,boxes): X,Y=round(x*K),round(y*K); q=exr(p); q=q[:a.shape[0]-Y,:a.shape[1]-X]; a[Y:Y+q.shape[0],X:X+q.shape[1]]=a[Y:Y+q.shape[0],X:X+q.shape[1]]+q*FIRE if add else q
        return a
    now=done(D).astype('f4'); lit=done(tone(paste(base,[f+'.fire%d.exr'%k for k in (0,1)],info['fires'],True),'f%d'%i)); down=done(tone(paste(base,[f+'.down%d.exr'%k for k in (0,1)],info['ends'],False),'d%d'%i))
    # above and below it is always the same wood: there every place of the bellows ends in the board's own picture
    ref=cv2.imread(OUT+'/panel_ref.png')[...,::-1].astype('f4'); y=(np.arange(L.H)/K)[:,None,None]; s=lambda a,b,v:(lambda q:q*q*(3-2*q))(np.clip((v-a)/(b-a),0,1)); w=s(58,80,y)*(1-s(676,688,y)); now=ref*(1-w)+now*w
    a,b=round(Y0*K),round(Y1*K); jpg((now[a:b]+.5).astype('u1'),'%s/s%02d.jpg'%(OUT,i),87); box=[]
    for n,pic,B in (('g',lit,info['fires']),('e',down,info['ends'])):
        row=[]
        for k in (0,1): x,y0,w_,h_=B[k]; Y=max(y0+SCY,Y0); y2=min(y0+SCY+h_,Y1); jpg(pic[round(Y*K):round(y2*K),round(x*K):round((x+w_)*K)],'%s/%s%02d%s.jpg'%(OUT,n,i,'lr'[k]),86); row.append((x,Y,w_,y2-Y))
        box.append(row)
    rows=[]
    for k in (0,1):
        q=[]
        for P in info['rows'][k]:
            P=np.array(P,'f4'); P[:,1]+=SCY; ax=P[4:].mean(0)-P[:4].mean(0); ax/=np.linalg.norm(ax); c=P.mean(0); l=(P-c)@ax; t_=(P-c)@np.array([-ax[1],ax[0]]); c=c+ax*(l.max()+l.min())/2+np.array([-ax[1],ax[0]])*(t_.max()+t_.min())/2; q.append((*c,*ax,(l.max()-l.min())/2,min((t_.max()-t_.min())/2,17.)))
        rows.append(q)
    return i,box,[[list(map(float,r)) for r in q] for q in rows]
def strip(j):
    L=Look(K); b0=rgba(R+'/b0.png'); L.board(np.zeros((L.H,L.W,3),'f4'),b0); q=rgba('%s/k%02d.png'%(R,j)); f=b0.copy(); x,y=round(60*K),round((KY-40)*K); f[y:y+q.shape[0],x:x+q.shape[1]]=q; m,t=words(L); D=np.zeros((SH,L.W,3),'f4'); a=L.end(L.write(L.board(L.scene(D,np.zeros((L.H,L.W,3),'f4')),f),m,t)); jpg(a[y:y+q.shape[0],x:x+q.shape[1]],'%s/k%02d.jpg'%(OUT,j),88,True)
def panels():
    L=Look(K); f='%s/f%02d'%(R,REF); D=tone(exr(f+'.base.exr'),'p'); A=L.rays(D); q=[]
    for i,on in ((0,False),(1,True)): m,t=L.words(lambda k,i:on,True); q.append(L.end(L.write(L.board(L.scene(D,A),rgba(R+'/b%d.png'%i)),m,t)))
    cv2.imwrite(OUT+'/panel_ref.png',q[0][...,::-1]); jpg(q[0],OUT+'/panel.jpg',90,True); jpg(q[1],OUT+'/lit.jpg',88,True)
def keys(F):
    n=lambda v:', '.join('%.1ff'%x if abs(x-round(x))>.04 else '%d'%round(x) for x in v); e=lambda v:'{ '+', '.join('%.3ff'%x for x in v)+' }'; F=sorted(F); from PIL import ImageFont as IF; ft=IF.truetype(H_+'/fonts/Amarante-Regular.ttf',185); wid=lambda t,sp:ft.getlength(t)/10+sp*(len(t)-1); W_=[(x,y,wid(t,1.)+30) for t,x,y in WORDS]
    o='''/* made by tools/design/assets.py: where things are on the panel */
#pragma once
static constexpr int FRAMES = %d, SCENE_Y0 = %d, SCENE_Y1 = %d, HELP_X = %d, CUP_X = %d, HEAD_Y = %d;
static constexpr float KNOB_X[12] = { %s }, KNOB_Y = %d, BEAD_X[] = { %s }, BEAD_Y[] = { %s }, FLAME_X = %.1ff, FLAME_Y = %.1ff;
static constexpr int WORDS = %d; static constexpr float WORD_X[] = { %s }, WORD_Y[] = { %s }, WORD_W[] = { %s }, KEYSLOT[4] = { %s }, SCALESLOT[4] = { %s };
'''%(len(F),Y0,Y1,HX1,HX2,HY,n(KX),KY,n([q[1] for q in SWT]),n([q[2] for q in SWT]),95.,540.,len(W_),n([w[0] for w in W_]),n([w[1] for w in W_]),n([w[2] for w in W_]),*(n((q[0],q[1],q[2]-q[0],q[3]-q[1])) for q in (KEYSLOT,SCALESLOT)))
    for name,q in (('CLOTH',0),('ENDS',1)): o+='static constexpr float %s[%d][2][4] = {\n'%(name,len(F))+',\n'.join('    { { %s }, { %s } }'%(n(f[1][q][0]),n(f[1][q][1])) for f in F)+' };\n'
    o+='/* the rows of buttons: middle, direction, half length and half width */\nstatic constexpr float ROWS[%d][2][9][6] = {\n'%len(F)+',\n'.join('    { '+', '.join('{ '+', '.join(e(r) for r in f[2][k])+' }' for k in (0,1))+' }' for f in F)+' };\n'; open(REPO+'/src/Keys.h','w').write(o)
if __name__=='__main__':      # one process per share: Blender does not like to be forked
    a=sys.argv[3:]; os.makedirs(OUT,exist_ok=True)
    if a and a[0]=='f': [json.dump(frame(int(i)),open('%s/keys%02d.json'%(R,int(i)),'w')) for i in a[1:]]
    elif a and a[0]=='k': [strip(int(i)) for i in a[1:]]
    elif a and a[0]=='p': panels(); os.remove(OUT+'/panel_ref.png'); keys([json.load(open('%s/keys%02d.json'%(R,i))) for i in range(N)])      # only the board has changed
    else:
        import subprocess; panels(); jobs=[('f',i) for i in range(N)]+[('k',i) for i in range(64)]; lot=[[j for j in jobs[c::2] if j[0]==m] for c in (0,1) for m in 'fk']
        run=lambda q:subprocess.Popen(['sh','-c',' && '.join("'%s' '%s' '%s' '%s' %s %s"%(sys.executable,__file__,R,REPO,l[0][0],' '.join(str(j[1]) for j in l)) for l in q)]); ps=[run(lot[:2]),run(lot[2:])]; assert not any(p.wait() for p in ps)
        os.remove(OUT+'/panel_ref.png'); keys([json.load(open('%s/keys%02d.json'%(R,i))) for i in range(N)])
