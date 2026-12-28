"""Paris, evening: an old box with its bellows spread like a sun, before a station clock. scene.py OUT.png PERCENT SAMPLES OPEN(0..1) GLOW(0..1) [x y w h of 1500 x 640]
Everything is modelled and calculated, no photographs.
PARTS=1: linear pictures instead, OUT.base.exr (cloth dark), OUT.fire.exr (its glow alone), OUT.down.exr (all buttons pressed, the two ends only) and OUT.json (where everything is)."""
import sys,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from old import *
import cv2
from PIL import Image,ImageDraw,ImageFilter
out,pct,spp,OPEN,GLOW=sys.argv[1],float(sys.argv[2]),int(sys.argv[3]),float(sys.argv[4]),float(sys.argv[5]); W,H=1500,640; HERE=os.path.dirname(os.path.abspath(__file__))
h=2.3; BX=3.30; bow=lambda o:(lambda phi:(phi,2*math.radians(27)*8.5*(.62+.38*o)/(2*phi)))(math.radians(13+14*o)); PHI,R=bow(OPEN); PHI0,R0=bow(.724)
walnut=dict(deep=(.028,.009,.0035),mid=(.130,.044,.013),light=(.290,.120,.038),bare=(.46,.27,.125))
wX,wZ,wY=[oldwood('w%d'%i,i,**walnut) for i in (0,2,1)]
dkX,dkZ,dkY=[oldwood('d%d'%i,i,(.016,.006,.003),(.055,.018,.007),(.13,.050,.018),(.36,.20,.095),wear=1.1) for i in (0,2,1)]
pear=oldwood('pear',2,(.060,.022,.008),(.22,.090,.030),(.40,.20,.075),(.56,.36,.18),figure=.6,cracks=0,wear=1.15,edge=.05)
oak=oldwood('oak',0,(.030,.014,.007),(.105,.052,.023),(.22,.125,.060),(.34,.215,.115),figure=.8,wear=1.,gloss=.25,edge=.14)
br=oldbrass(); band=oldbrass('band',(.42,.24,.085),(.06,.03,.012),.42); iron=oldbrass('iron',(.05,.04,.035),(.012,.009,.008),.5); edge=cloth('edge',(.030,.008,.006),(.20,.050,.030),7.)
def paper():
    g=G('print'); u=g.noise(g.co(),1.6,8,.7); c=g.ramp(u,((.34,(.045,.004,.006)),(.60,(.20,.014,.018)),(.78,(.30,.075,.045)))); v=g.n('TexVoronoi',feature='SMOOTH_F1'); v.inputs['Scale'].default_value=4.2; v.inputs['Randomness'].default_value=.12; g.L(g.co(),v.inputs['Vector']); p=g.op('SINE',g.op('MULTIPLY',v.outputs['Distance'],27.)); gold=g.op('MULTIPLY',g.rng(p,.45,.75),g.rng(g.noise(g.co(),6.,6,.7),.40,.56)); g.set(Base_Color=g.mix(gold,c,(.60,.36,.11)),Metallic=g.op('MULTIPLY',gold,.7),Roughness=.45,Normal=g.bump(g.noise(g.co(),24.,4,.6),.2,.012)); return g.m
pap=paper()
def at(a,x=0.,r=None): return Matrix.Rotation(a,4,'Y')@Matrix.Translation((x,0,r or R))      # a from the middle, x along the arc from there
def put(o,M): bpy.context.view_layer.update(); o.matrix_world=M@o.matrix_world; return o
def solid(polys,y0,y1,m,bev=.03,name='board'):       # shapely, in x,z, from y0 to y1; the edges rounded outwards from a slightly smaller core
    core=polys.buffer(-bev,join_style=1).simplify(.0025); th=y1-y0; cu=bpy.data.curves.new(name,'CURVE'); cu.dimensions='2D'; cu.fill_mode='BOTH'; cu.extrude=max(.001,th/2-bev); cu.bevel_depth=bev; cu.bevel_resolution=2
    for p in (core.geoms if hasattr(core,'geoms') else [core]):
        for ring in (p.exterior,*p.interiors): q=np.array(ring.coords)[:-1]; sp=cu.splines.new('POLY'); sp.points.add(len(q)-1); sp.points.foreach_set('co',np.concatenate([q.astype('f4'),np.zeros((len(q),1)),np.ones((len(q),1))],1).astype('f4').ravel()); sp.use_cyclic_u=True
    o=bpy.data.objects.new(name,cu); s.collection.objects.link(o); me=bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(o)
    co=np.empty(len(me.vertices)*3,'f4'); me.vertices.foreach_get('co',co); co=co.reshape(-1,3); me.vertices.foreach_set('co',np.stack([co[:,0],-co[:,2]+(y0+y1)/2,co[:,1]],1).ravel()); me.materials.clear(); me.materials.append(m)
    for p in me.polygons: p.use_smooth=True
    me.set_sharp_from_angle(angle=math.radians(35)); o=bpy.data.objects.new(name,me); s.collection.objects.link(o); return o
def board(P,y0,y1,m,holes=(),bev=.03,name='board'): return solid(Polygon(P,[h_ for h_ in holes]),y0,y1,m,bev,name)
rect=lambda x0,z0,x1,z1:[(x0,z0),(x1,z0),(x1,z1),(x0,z1)]
fire=G('fire'); fire.set(Base_Color=fire.ramp(fire.noise(fire.co((38,38,38)),1.,2,.5),((.3,(.10,.032,.008)),(.7,(.24,.085,.020)))),Emission_Color=fire.mix(fire.rng(fire.noise(fire.co(),1.1,3,.5),.35,.7),(1.,.13,.004),(1.,.33,.022)),Emission_Strength=fire.op('MULTIPLY',fire.rng(fire.noise(fire.co((38,38,38)),1.,2,.5),.3,.7,.55,1.1),.50*GLOW))
OP,CARVE=panel(1.98,3.40)
def moulding(P,y,m,prof,name='mould'):      # a frame of moulded wood along a closed outline, mitred
    P=[np.array(p,float) for p in P]; n=len(P); R_=[]
    for u,v in prof:
        r=[]
        for i in range(n):
            a,b,c=P[i-1],P[i],P[(i+1)%n]; d0=(b-a)/np.linalg.norm(b-a); d1=(c-b)/np.linalg.norm(c-b); n0=np.array([-d0[1],d0[0]]); n1=np.array([-d1[1],d1[0]]); q=(n0+n1); q=q/max(.3,(q@n0)); p=b+q*u; r.append((p[0],y-v,p[1]))
        R_.append(r)
    return loft(R_,m,name,ang=32)
def box_(sx):
    ob=[]; add=lambda o:(ob.append(o),o)[1]; X=lambda P:[(sx*x,z) for x,z in P][::sx]; cx=BX/2+.02; yf=-h
    opening=[(cx+x,z) for x,z in rings_(OP)[0]]
    add(board(X(rect(.0,-h,BX,h)),yf,yf+.26,wZ,(X(opening),),.045,'front'))
    # the carving: two depths, so that its lines stand before each other
    O2=rings_(OP.buffer(.12))[0]; C2=OP.buffer(.12).difference(OP.difference(CARVE)); C2=C2.buffer(-.007).buffer(.007); C2=max(C2.geoms,key=lambda p:p.area) if hasattr(C2,'geoms') else C2; C2=Polygon(C2.exterior,[r for r in C2.interiors if Polygon(r).area>.005]); C2=affinity.translate(C2,cx,0); C2=C2 if sx>0 else affinity.scale(C2,-1,1,origin=(0,0)); add(solid(C2,yf+.07,yf+.25,pear,.017,'carving'))
    g=add(mesh([(sx*(cx+x),yf+.42,z) for x,z in O2],[tuple(range(len(O2)))],fire.m,'fire',False))
    add(moulding(X(opening),yf,dkZ,[(-.02,-.03),(-.02,.035),(.03,.075),(.085,.060),(.115,.085),(.150,.050),(.155,-.01)][::1],'arch'))
    add(tube([(sx*x,yf-.004,z) for x,z in [(cx+q[0],q[1]) for q in rings_(OP.buffer(.235))[0]]],.020,br,'line',8,closed=True))
    # the other sides
    add(put(board(X(rect(0,-h+.03,BX,h-.03)),h-.2,h,wZ),Matrix()))
    for z0,z1,m in ((h-.24,h,wX),(-h,-h+.24,wX)): add(box(sx*BX/2,.13,(z0+z1)/2,BX-.02,2*h-.30,z1-z0,m,.05))
    add(box(sx*(BX-.10),.13,0,.24,2*h-.30,2*h-.02,wY,.05)); add(box(sx*.10,.13,0,.2,2*h-.30,2*h-.1,dkY,.03))
    # mouldings round the box at both ends, with brass between
    for x,w,p in ((.12,.24,.085),(BX-.16,.32,.11)):
        o_=lambda q:[(sx*0,y,z) for y,z in outline(h+q,.06)]; pr=[(-w/2,0),(-w/2,p*.6),(-w*.36,p),(-w*.1,p*.92),(w*.02,p*.45),(w*.16,p*.5),(w*.30,p*1.05),(w*.44,p*.9),(w/2,p*.5),(w/2,0)]; add(loft([[(sx*(x+u),y,z) for y,z in outline(h+v,.07)] for u,v in pr],dkY,'ring',ang=30))
    # corner fittings, hammered from sheet, each with four nails
    for sz in (1,-1):
        L=[(BX-.02,sz*(h+.0)),(BX-.98,sz*(h)),(BX-.90,sz*(h-.13)),(BX-.62,sz*(h-.20)),(BX-.45,sz*(h-.42)),(BX-.20,sz*(h-.60)),(BX-.12,sz*(h-.90)),(BX-.02,sz*(h-.98))]; add(board(X(L),yf-.030,yf+.0,br,(),.012,'fitting'))
        for x,z in ((BX-.80,h-.075),(BX-.10,h-.80),(BX-.42,h-.22),(BX-.50,h-.09)): o=add(link(nail,'nail',None,(sx*x,yf-.028,sz*z),(pi/2,0,random.uniform(0,3))))
    # the buttons on the end, seen from the side
    for r in range(9):
        for c in range(4):
            z=1.62-.40*r+.05*c; y=-1.75+.46*c; d=random.uniform(-.03,.03)-(.16 if (r*4+c) in KEYS else 0); e=bpy.data.objects.new('k',None); s.collection.objects.link(e); e.location=(sx*(BX+.02),y,z); e.rotation_euler=(random.uniform(-.04,.04),sx*pi/2+random.uniform(-.04,.04),0); ob.append(e); link(pin,'pin',None,(0,0,0),par=e); MOVES.append(link(but,'button',None,(0,0,.20+d+.05*c),par=e)); MOVES.append(link(prlc,'pearl',None,(0,0,.20+d+.05*c),par=e))
    M=at(sx*PHI); bpy.context.view_layer.update()
    for o in ob: o.matrix_world=M@o.matrix_world
MOVES=[]; KEYS=eval(os.environ.get('KEYS','[2,9,17,24]'))
nail=lathe([(.050,0),(.048,.014),(.036,.028),(.014,.036),(.003,.037)],br,18); pin=lathe([(.075,-.05),(.075,.30)],dkZ,16); but=lathe([(.145,0),(.150,.02),(.150,.26),(.140,.31),(.115,.325),(.105,.31)],ivo,32); prlc=lathe([(.106,.300),(.09,.318),(.003,.324)],prl,28)
kit_loft=loft
def bellows():
    n,F,dep=3,5,.66; fr=.055; part=(1-fr*(n-1))/n; T=lambda t,P,dx=0.:(t,P,dx)
    def loft(Q,*a,**k):      # as it stands now; and in the attribute 'rest' how it stood when the print was laid on it
        put_=lambda phi,r:[[at(-phi+2*phi*t,dx,r)@Vector((0,y,z)) for y,z in P] for t,P,dx in Q]; o=kit_loft(put_(PHI,R),*a,**k); at_=o.data.attributes.new('rest','FLOAT_VECTOR','POINT'); q=np.array([v for w in put_(PHI0,R0) for v in w],'f4'); assert len(q)==len(at_.data); at_.data.foreach_set('vector',q.ravel()); o.data.attributes.new('laid','FLOAT','POINT').data.foreach_set('value',np.ones(len(q),'f4')); return o
    for k in range(n):
        t0=k*(part+fr); Q=[T(t0,outline(h-dep,.2,5))]
        for i in range(F):
            tm=t0+part*(i+.5)/F+random.uniform(-.0022,.0022); te=t0+part*(i+1)/F; hh=h-.10+random.uniform(-.035,.035); e=.030; Q+=[T(tm,outline(hh,.18,5),-e),T(tm,outline(hh,.18,5),e),T(te,outline(h-dep,.2,5))]
            pr=[(-.055,-.16),(-.062,-.05),(-.046,.008),(0,.024),(.046,.008),(.062,-.05),(.055,-.16)]; loft([T(tm,outline(hh+.02+v,.19,1),u) for u,v in pr],edge,'edge',ang=70)
            cs=[(-.072,-.18),(-.078,-.05),(-.060,.022),(0,.044),(.060,.022),(.078,-.05),(.072,-.18)]
            for q in range(4):
                sy,sz=((-1,-1),(1,-1),(1,1),(-1,1))[q]; L_=.30+random.uniform(-.04,.04); c=.19; cor=lambda g:[(sy*(g-c-L_),sz*g),(sy*(g-c),sz*g),(sy*g,sz*(g-c)),(sy*g,sz*(g-c-L_))]; loft([T(tm,cor(hh+.02+v),u) for u,v in cs],br,'cap',closed=False,ang=60)
        loft(Q,pap,'folds',ang=25)
        if k<n-1:
            m=t0+part+fr/2; w=.19; pr=[(-w,-dep),(-w,-.03),(-w+.03,.02),(-.09,.03),(-.07,-.01),(.07,-.01),(.09,.03),(w-.03,.02),(w,-.03),(w,-dep)]; loft([T(m,outline(h+v,.10),u) for u,v in pr],dkY,'frame',ang=30); loft([T(m,outline(h+v,.10),u) for u,v in ((-.05,-.012),(-.045,.016),(.045,.016),(.05,-.012))],band,'band',ang=30)
box_(1); box_(-1); bellows(); INST=set(bpy.data.objects)
# ------------------------------------------------------------------ the table: four old planks
ZT=(R-h)*math.cos(PHI)-(BX+.05)*math.sin(PHI)-.10*math.cos(PHI)
for i,(y0,y1) in enumerate(((-6.4,-4.05),(-4.0,-1.5),(-1.45,1.1),(1.15,3.4))): put(box(0,0,0,30,y1-y0,.5,oak,.06),Matrix.Translation((random.uniform(-3,3),(y0+y1)/2,ZT-.25+random.uniform(-.02,.02))))
# ------------------------------------------------------------------ candle and wine
def glass_():
    x,y=6.75,-2.6; g=G('glass'); g.set(Base_Color=(1.,1.,1.),Roughness=.02,IOR=1.45); g.b.inputs['Transmission Weight'].default_value=1; w=G('wine'); w.set(Base_Color=(.72,.030,.045),Roughness=.0,IOR=1.20); w.b.inputs['Transmission Weight'].default_value=1.
    pr=[(.62,0),(.60,.03),(.30,.06),(.07,.14),(.055,.30),(.055,1.05),(.10,1.16),(.34,1.30),(.56,1.55),(.66,1.90),(.64,2.25),(.55,2.62),(.535,2.62),(.62,2.25),(.64,1.90),(.54,1.57),(.33,1.33),(.003,1.24)]; link(lathe(pr,g.m,64),'glass',None,(x,y,ZT)); link(lathe([(.003,1.25),(.32,1.345),(.53,1.59),(.628,1.88),(.625,1.98),(.003,1.98)],w.m,64),'wine',None,(x,y,ZT))
def candle():
    x,y=-6.7,-2.7; wax=mat('wax',(.80,.62,.38),.42,0,.1,8,rvar=.1); b=wax.node_tree.nodes['Principled BSDF']; b.inputs['Subsurface Weight'].default_value=.5; b.inputs['Subsurface Radius'].default_value=(.5,.22,.08); b.inputs['Emission Color'].default_value=(1,.32,.05,1); b.inputs['Emission Strength'].default_value=.10
    link(lathe([(.80,.05),(.86,.13),(.90,.14),(.88,.10),(.80,0),(.3,.0),(.3,.06),(.26,.10),(.13,.20),(.10,.45),(.17,.55),(.12,.66),(.24,.80),(.30,.84),(.30,.90),(.2,.90)],br,64),'stick',None,(x,y,ZT)); tube([(x-.84,y,ZT+.10),(x-1.10,y,ZT+.28),(x-1.16,y,ZT+.52),(x-.98,y,ZT+.66),(x-.80,y,ZT+.52),(x-.78,y,ZT+.2)],.045,br,'grip',10)
    link(lathe([(.215,.86),(.21,1.3),(.215,1.75),(.205,1.86),(.17,1.90),(.10,1.84),(.003,1.82)],wax,48),'candle',None,(x,y,ZT))
    for a,l in ((-1.9,.62),(-1.2,.34),(-2.6,.42),(.4,.5)): tube([(x+.215*math.cos(a),y+.215*math.sin(a),ZT+1.86-l*t) for t in np.linspace(0,1,8)],lambda t:.026+.022*t*t,wax,'drop',10); link(lathe([(.056*math.sin(q),-.075*math.cos(q)) for q in np.linspace(.05,pi-.05,12)],wax,20),'bead',None,(x+.217*math.cos(a),y+.217*math.sin(a),ZT+1.86-l))
    tube([(x,y,ZT+1.80),(x+.01,y,ZT+1.98)],.014,mat('wick',(.01,.01,.01),.9,rvar=0),'wick',6); f=G('flame'); f.set(Base_Color=(0,0,0),Emission_Color=(1.,.56,.16),Emission_Strength=26.); o=link(lathe([(.003,0),(.055,.05),(.080,.15),(.060,.30),(.025,.44),(.003,.54)],f.m,24),'flame',None,(x+.01,y,ZT+1.93)); o.visible_diffuse=False; l=bpy.data.lights.new('c','POINT'); l.energy=95; l.color=(1,.50,.17); l.shadow_soft_size=.10; o=bpy.data.objects.new('c',l); s.collection.objects.link(o); o.location=(x,y-.02,ZT+2.25)
BEFORE=set(bpy.data.objects); glass_(); candle(); FORE=set(bpy.data.objects)-BEFORE
# ------------------------------------------------------------------ the clock in the wall, the town behind it
CY,CZ,CR=9.,ZT+3.0,10.2
def sky():
    n=3200; yy,xx=np.mgrid[0:n,0:n].astype('f4')/n; r=np.hypot(xx-.5,yy-.52); t=np.clip(1-r*1.55,0,1)[...,None]; im=np.array([.55,.13,.030])*(.35+.65*t)+np.array([1.,.50,.14])*t**1.6+np.array([1.,.60,.20])*np.exp(-(r/.24)**2)[...,None]*.55
    cl=cv2.GaussianBlur(np.random.default_rng(3).normal(size=(n//30,n//90)).astype('f4'),(0,0),3); cl=cv2.resize(cl/cl.std(),(n,n),interpolation=cv2.INTER_CUBIC); im*=(1+.16*np.clip(cl,-2,2))[...,None]
    def layer(col,f,blur): m=Image.new('L',(n,n),0); f(ImageDraw.Draw(m)); a=np.asarray(m.filter(ImageFilter.GaussianBlur(blur))).astype('f4')[...,None]/255; return a,np.array(col)
    rg=random.Random(8)
    def tower(d):
        cx,b,H_=int(n*.5),int(n*.735),int(n*.128); w=lambda t:.5*n*.058*(1-t)**2.5+n*.0013; L=[(cx-w(t/40),b-H_*t/40) for t in range(41)]; d.polygon(L+[(2*cx-x,y) for x,y in L[::-1]],fill=255); d.ellipse([cx-w(0)*.6,b-H_*.13,cx+w(0)*.6,b+H_*.2],fill=0); [d.rectangle([cx-w(q)*1.3,b-H_*q-2,cx+w(q)*1.3,b-H_*q+1],fill=255) for q in (.20,.40)]
    def roofs(y0,amp,seed):
        def f(d):
            q=random.Random(seed); x=0
            while x<n:
                w=q.randint(52,120); y=n*y0-q.uniform(0,amp)*n; d.polygon([(x,n),(x,y),(x+w*.12,y-22),(x+w*.88,y-22),(x+w,y),(x+w,n)],fill=255)
                for _ in range(2): c=x+q.uniform(.15,.75)*w; d.rectangle([c,y-22-q.randint(16,36),c+q.randint(10,20),y],fill=255)
                x+=w
        return f
    for col,f,b in (((.34,.105,.030),tower,1.2),((.26,.080,.024),roofs(.722,.016,2),2.4),((.10,.028,.010),roofs(.745,.02,5),2.4)): a,c=layer(col,f,b); im=im*(1-a*.92)+c*a*.92
    im=np.clip(im,0,1)**(1/2.2); cv2.imwrite('/tmp/sky.png',(im[...,::-1]*255).astype('u1'))
sky(); g=G('sky'); t=g.n('TexImage',image=bpy.data.images.load('/tmp/sky.png')); tc=g.n('TexCoord'); g.L(tc.outputs['Generated'],t.inputs[0]); g.set(Base_Color=(0,0,0),Specular_IOR_Level=0.,Emission_Color=t.outputs[0],Emission_Strength=.75)
me=bpy.data.meshes.new('sky'); me.from_pydata([(-CR,-CR,0),(CR,-CR,0),(CR,CR,0),(-CR,CR,0)],[],[(0,1,2,3)]); me.materials.append(g.m); o=bpy.data.objects.new('sky',me); s.collection.objects.link(o); o.location=(0,CY+.5,CZ); o.rotation_euler=(pi/2,0,0)
def ring(r,w,d,m=iron,y=CY): return loft([[(a*math.cos(q),y+b,CZ+a*math.sin(q)) for q in np.linspace(0,2*pi,160,endpoint=False)] for a,b in ((r-w,d),(r-w,-d*.6),(r-w*.6,-d),(r+w*.6,-d),(r+w,-d*.6),(r+w,d))],m,'ring',ang=40)
ring(CR*.985,.42,.35); ring(CR*.80,.05,.10); ring(CR*.60,.10,.14); ring(CR*.965*.93,.045,.10)
wall=mat('wall',(.050,.030,.019),.85,0,.4,3,rvar=.08); th=np.linspace(0,2*pi,160,endpoint=False); loft([[(r_*math.cos(q),CY-.1,CZ+r_*math.sin(q)) for q in th] for r_ in (CR*1.0,40.)],wall,'wall',ang=5)
for k in range(12):
    a=pi/2-k*pi/6; t='XII I II III IIII V VI VII VIII IX X XI'.split()[k]; c=bpy.data.curves.new(t,'FONT'); c.body=t; c.font=bpy.data.fonts.load(HERE+'/fonts/PlayfairDisplay-Black.ttf',check_existing=True); c.size=2.3; c.align_x='CENTER'; c.align_y='CENTER'; c.extrude=.07; o=bpy.data.objects.new(t,c); s.collection.objects.link(o); c.materials.append(iron); rr_=CR*.70; o.location=(rr_*math.cos(a),CY,CZ+rr_*math.sin(a)); o.rotation_euler=(pi/2,0,0); o.rotation_euler=(Matrix.Rotation(-(k*pi/6),4,'Y')@Matrix.Rotation(pi/2,4,'X')).to_euler()
    b=a+pi/12; P=[(q*math.cos(b),q*math.sin(b)) for q in (CR*.60,CR*.97)]; tube([(x,CY+.05,CZ+z) for x,z in P],.055,iron,'bar',8)
for k in range(60): a=k*pi/30; r0=CR*(.835 if k%5 else .81); tube([(q*math.cos(a),CY,CZ+q*math.sin(a)) for q in (r0,CR*.89)],.035 if k%5 else .075,iron,'tick',6)
# ------------------------------------------------------------------ light
def L_(loc,aim,sx,sy,p,col): area(loc,aim,sx,sy,p,col); return bpy.context.scene.collection.objects[-1]
world((.05,.03,.02),.35)
zc=ZT+3.; area((-10,-9.5,zc+7),(-1,-2,zc),2.6,2.6,2700,(1,.78,.54)); area((9,-12,zc+5),(2,-2,zc-.5),4,4,900,(1,.72,.48)); area((0,7.5,zc+7),(0,0,zc+1.5),12,3,1500,(1,.60,.24)); area((-9,5,zc+2),(-5,0,zc),3,6,500,(1,.55,.22)); area((9,5,zc+2),(5,0,zc),3,6,500,(1,.55,.22)); area((7.6,1.5,ZT+4.2),(6.8,-2.6,ZT+1.8),1.6,1.6,170,(1,.74,.46)); area((0,-16,zc+.5),(0,-2,zc),5,2,260,(1,.80,.62))
c=bpy.data.cameras.new('c'); o=bpy.data.objects.new('c',c); s.collection.objects.link(o); s.camera=o; loc=Vector((0,-25,zc+float(os.environ.get('CZ','3.0')))); aim=Vector((0,0,zc+float(os.environ.get('AZ','.62')))); o.location=loc; o.rotation_euler=(aim-loc).to_track_quat('-Z','Y').to_euler(); c.lens=float(os.environ.get('LENS','53')); c.sensor_width=36; c.dof.use_dof=True; c.dof.focus_distance=22.6; c.dof.aperture_fstop=.9
r=s.render; r.resolution_x,r.resolution_y=W,H; r.resolution_percentage=int(pct); s.view_settings.exposure=float(os.environ.get('EXP','.3')); s.cycles.max_bounces=8; r.image_settings.color_mode='RGB'
def crop(x,y,w,hh): r.use_border=True; r.use_crop_to_border=True; r.border_min_x=x/W; r.border_max_x=(x+w)/W; r.border_min_y=1-(y+hh)/H; r.border_max_y=1-y/H
def seen(show,through=None):      # what the camera sees; everything else still throws its light and its shadow
    for o in s.objects:
        if o.type in ('MESH','CURVE','FONT'): o.visible_camera=o in show; o.visible_transmission=o in (show if through is None else through)
def full(): r.use_border=False
def exr(alpha): r.image_settings.file_format='OPEN_EXR'; r.image_settings.color_depth='16'; r.image_settings.exr_codec='DWAA'; r.image_settings.color_mode='RGBA' if alpha else 'RGB'; r.film_transparent=alpha
P_=os.environ.get('PARTS')
if P_=='geo':      # where the camera puts a point: for src/Fold.h
    from bpy_extras.object_utils import world_to_camera_view as wc
    bpy.context.view_layer.update(); print('GEO',ZT,zc,[(tuple(v),(lambda q:(q.x*W,(1-q.y)*H))(wc(s,s.camera,Vector(v)))) for v in ((-6,-2.3,5),(6,-2.3,8),(0,2.3,9),(3,0,4))]); sys.exit(0)
if P_=='room':      # everything but the instrument: it is not to be seen, but its shadow is. And with GLOW=1 what stands before it
    exr(False); ALL=set(s.objects); seen(ALL-INST-FORE); go(out+'.room',spp)
    if GLOW:
        for n,b in (('l',(0,380,220,260)),('r',(1280,380,220,260))):
            crop(*b); exr(False); seen(ALL-INST,ALL); go(out+'.with'+n,2*spp); exr(True); s.cycles.film_transparent_glass=True; s.cycles.film_transparent_roughness=.2; seen(FORE); go(out+'.fore'+n,2*spp)
        w=[o for o in FORE if o.name.startswith('wine')]; g=G('white'); g.set(Base_Color=(0,0,0),Emission_Color=(1,1,1),Emission_Strength=1.); [o.data.materials.clear() or o.data.materials.append(g.m) for o in w]; seen(set(w)); go(out+'.wine',32)
    sys.exit(0)
if P_:      # one place of the bellows: the instrument alone, cut out
    import json
    from bpy_extras.object_utils import world_to_camera_view as wc
    exr(True); seen(INST); bpy.context.view_layer.update()
    pt=lambda v:(lambda q:[round(q.x*W,2),round((1-q.y)*H,2)])(wc(s,s.camera,v)); info={'rows':[[],[]],'cloth':[],'open':OPEN}
    for k,sx in enumerate((-1,1)):
        M=at(sx*PHI)
        for q in range(9): z=1.62-.40*q; info['rows'][k].append([pt(M@Vector((sx*(BX+a),y,z+b*.215+.05*(y+1.75)/.46))) for a in (.02,.78) for y in (-1.92,-.20) for b in (-1,1)])
        cx=BX/2+.02; info['cloth'].append([pt(M@Vector((sx*(cx+a*1.12),-h,b*1.85))) for a,b in ((-1,-1),(1,-1),(1,1),(-1,1))])
    st=fire.b.inputs['Emission Strength']; [fire.nt.links.remove(l) for l in list(st.links)]; st.default_value=0; go(out+'.base',spp)
    E=[p for q in info['rows'] for u in q for p in u]; info['ends']=[]
    for o in MOVES: o.location.z-=.17
    for k in (0,1):
        P=[p for u in info['rows'][k] for p in u]; x0,x1=max(0,min(p[0] for p in P)-6),min(W,max(p[0] for p in P)+6); y0,y1=max(0,min(p[1] for p in P)-6),min(H,max(p[1] for p in P)+6); x0,x1,y0,y1=[int(v)//4*4 for v in (x0,x1+3,y0,y1+3)]; info['ends'].append([x0,y0,x1-x0,y1-y0]); crop(x0,y0,x1-x0,y1-y0); go(out+'.down%d'%k,spp)
    for o in MOVES: o.location.z+=.17
    for l in bpy.data.lights: l.energy=0
    s.world.node_tree.nodes['Background'].inputs[1].default_value=0
    for m in bpy.data.materials:
        b=m.node_tree.nodes.get('Principled BSDF') if m.use_nodes else None
        if b and m!=fire.m: b.inputs['Emission Strength'].default_value=0
    g=fire; g.put(st,g.op('MULTIPLY',g.rng(g.noise(g.co((38,38,38)),1.,2,.5),.3,.7,.55,1.1),.50)); info['fires']=[]
    for k in (0,1):
        P=info['cloth'][k]; x0,x1=max(0,min(p[0] for p in P)-70),min(W,max(p[0] for p in P)+70); y0,y1=max(0,min(p[1] for p in P)-60),min(H,max(p[1] for p in P)+60); x0,x1,y0,y1=[int(v)//4*4 for v in (x0,x1,y0,y1)]; info['fires'].append([x0,y0,x1-x0,y1-y0]); crop(x0,y0,x1-x0,y1-y0); go(out+'.fire%d'%k,max(16,spp//2))
    json.dump(info,open(out+'.json','w')); sys.exit(0)
if len(sys.argv)>6: crop(*map(float,sys.argv[6:10]))
go(out,spp)
