"""The open bandoneon on its table, close. scene.py OUT.png PERCENT SAMPLES OPEN(0..1) GLOW(0..1) [x y w h of 1500 x 580]
All of it is modelled; photographs of old instruments were only looked at."""
import warnings; warnings.filterwarnings("ignore")
import sys,os,math,random,numpy as np,bpy
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kit import *
out,pct,spp,OPEN,GLOW=sys.argv[1],float(sys.argv[2]),int(sys.argv[3]),float(sys.argv[4]),float(sys.argv[5])
W,H=1500,580
A=3.; X0=-2.35; XS=-1.10    # half height, the open end, the seam
def box_end(M,grain=True):    # M turns it into place (+x is towards the bellows)
    ob=[]; add=lambda o:(ob.append(o),o)[1]; T=lambda x,p:[(x,y,z) for y,z in p]
    for x0,x1 in ((X0,XS-.07),(XS+.07,-.14)):
        r0,r1=T(x0,outline(A,.10)),T(x1,outline(A,.10))
        for i in range(8): a,b=r0[i],r0[(i+1)%8]; c,d=r1[(i+1)%8],r1[i]; add(mesh([a,b,c,d],[(0,1,2,3)],[wy,wy,wz,wz,wy,wy,wz,wz][i],'side',False))
    for x,w in ((X0+.07,.14),(XS,.15),(-.075,.15)):
        e=outline(A+.035,.12); g=outline(A+.010,.12); add(loft([T(x-w/2,g),T(x-w/2+.02,e),T(x+w/2-.02,e),T(x+w/2,g)],nick,'strip'))
        for sd in range(4):       # little screws in the strips
            for q in np.linspace(-A+.5,A-.5,7):
                p,rot={0:((x,q,A+.036),(0,0,0)),1:((x,-A-.036,q),(pi/2,0,0)),2:((x,A+.036,q),(-pi/2,0,0)),3:((x,q,-A-.036),(pi,0,0))}[sd]; o=link(scr,'screw',None,p,rot); add(o)
    # the rim: wood with a bead of nickel round the opening
    add(loft([T(X0+.02,outline(A+.03,.12)),T(X0-.03,outline(A+.02,.12)),T(X0-.05,outline(A-.03,.12)),T(X0-.03,outline(A-.08,.12)),T(X0+.02,outline(A-.09,.12))],nick,'bead',ang=70)); add(loft([T(X0,outline(A-.08,.12)),T(X0-.0,outline(A-.17,.12)),T(X0+.12,outline(A-.17,.12))],wz,'rim',ang=20))
    add(mesh(T(X0+.12,outline(A-.10,.1)),[tuple(range(8))[::-1]],spruce,'end',False))
    bpy.context.view_layer.update()
    for o in ob: o.matrix_world=M@o.matrix_world
def slab(P,x0,x1,m,name,bev=.03,holes=()):   # a board in y,z between x0 and x1 (x0 the outer face)
    cu=bpy.data.curves.new(name,'CURVE'); cu.dimensions='2D'; cu.fill_mode='BOTH'; h=abs(x1-x0); cu.extrude=h/2-bev; cu.bevel_depth=bev; cu.bevel_resolution=3; cu.offset=-bev
    for q in (P,*holes): sp=cu.splines.new('POLY'); sp.points.add(len(q)-1); sp.points.foreach_set('co',np.concatenate([np.asarray(q,'f4'),np.zeros((len(q),1)),np.ones((len(q),1))],1).astype('f4').ravel()); sp.use_cyclic_u=True
    o=bpy.data.objects.new(name,cu); s.collection.objects.link(o); dg=bpy.context.evaluated_depsgraph_get(); me=bpy.data.meshes.new_from_object(o.evaluated_get(dg)); bpy.data.objects.remove(o)
    co=np.empty(len(me.vertices)*3,'f4'); me.vertices.foreach_get('co',co); co=co.reshape(-1,3); n=np.stack([-co[:,2]+(x0+x1)/2,co[:,0],co[:,1]],1); me.vertices.foreach_set('co',n.ravel()); me.materials.clear(); me.materials.append(m); me.flip_normals() if False else None
    for p in me.polygons: p.use_smooth=True
    me.set_sharp_from_angle(angle=math.radians(35)); o=bpy.data.objects.new(name,me); s.collection.objects.link(o); return o
circ=lambda y,z,r,n=20,sq=1.,a0=0.:[(y+r*math.cos(a)*math.cos(a0)-r*sq*math.sin(a)*math.sin(a0),z+r*math.cos(a)*math.sin(a0)+r*sq*math.sin(a)*math.cos(a0)) for a in [2*pi*i/n for i in range(n)]]
def petal(y,z,l,w,a,n=14):     # a leaf, pointed at both ends
    P=[(t,w*math.sin(pi*t)**.8) for t in np.linspace(0,1,n)]; P=P+[(t,-v) for t,v in P[-2:0:-1]]; return [(y+(t*l)*math.cos(a)-v*math.sin(a),z+(t*l)*math.sin(a)+v*math.cos(a)) for t,v in P]
def rr2(y0,z0,y1,z1,r,n=8): return [(cx+r*math.cos(a),cy+r*math.sin(a)) for cx,cy,q in ((y1-r,z1-r,0),(y0+r,z1-r,1),(y0+r,z0+r,2),(y1-r,z0+r,3)) for a in [(q+i/n)*pi/2 for i in range(n+1)]]
glow=bpy.data.materials.new('glow'); glow.use_nodes=True; b=glow.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value=(.01,.005,.003,1); b.inputs['Emission Color'].default_value=(1,.30,.035,1); b.inputs['Emission Strength'].default_value=7*GLOW
KEYS=eval(os.environ.get('KEYS','[4,9,14,21,28]')); PERM=(0,2,4,1,3); NK=35; DZ=.1475; YB=[-2.42+.375*c for c in range(5)]; XB=X0+.12     # the board
PIV=.02; yp=lambda k:(1.02,1.62,2.16)[(k*2)%3]+.05*math.sin(k*1.7)     # where the pallets sit
def lever(k,z,yb,down):
    """a stick of beech, flat side up and down: from the button over its pivot to the pallet"""
    w=.060; h=.115; lift=.36; ye=yp(k); P=[]
    for t in np.linspace(0,1,30):
        y=yb-.10+t*(ye-yb+.10); u=max(0.,(y-(ye-.72))/.72); hh=lift-(lift-.115)*(u**2.1); th=h*(1-.38*u**3); P.append((y,hh,th))
    a=math.radians(4.2) if down else random.uniform(-.004,.004); ca,sa=math.cos(a),math.sin(a); R=[]
    def rot(y,x): dy,dx=y-PIV,x-.36; return PIV+dy*ca-dx*sa,.36+dy*sa+dx*ca
    for y,hh,th in P:
        q=[]
        for u,v in ((-w,-.0),(-w,1),(-w*.86,1.10),(w*.86,1.10),(w,1),(w,0)): yy,xx=rot(y,hh-th*.5+th*v*.95); q.append((XB-xx,yy,z+u))
        R.append(q)
    loft(R,beech,'lever',(True,True),ang=25)
    e=rot(ye-.02,.03)
    link(lathe([(.02,.085),(.112,.075),(.135,.05),(.135,.012),(.12,0),(.004,0)][::-1],pad,28),'pallet',None,(XB-e[1]+.012,e[0],z),(0,-pi/2-(a if down else 0),0))
    link(lathe([(.15,.0),(.148,.004),(.115,.006),(.004,.003)],glow if down else hole,28),'hole',None,(XB-.001,ye-.02,z),(0,-pi/2,0))
    if down:
        l=bpy.data.lights.new('fire','POINT'); l.energy=7.5*GLOW; l.color=(1,.36,.07); l.shadow_soft_size=.09; o=bpy.data.objects.new('fire',l); s.collection.objects.link(o); o.location=(XB-.055,ye-.02,z)
    # its spring
    q=rot(ye-.55,.45); tube([(XB-.26,2.60,z+.02),(XB-.30,2.50,z+.02),(XB-.44,2.30,z+.02),(XB-.50,(2.3+q[0])/2+.15,z+.015),(XB-q[1]-.02,q[0]+.12,z),(XB-q[1]+.02,q[0],z)],.0115,wire,'spring',6)
    return rot
def mechanics():
    z0=DZ*(NK-1)/2; but=lathe([(.150,-.30),(.150,.20),(.153,.215),(.153,.235),(.147,.255),(.128,.268),(.118,.262),(.112,.250),(.004,.250)],ivo,44); rg_=lathe([(.1535,.170),(.158,.178),(.158,.232),(.150,.262),(.128,.274),(.118,.264)],horn,44); pe=lathe([(.119,.248),(.114,.262),(.06,.268),(.004,.269)],prl,36); st=lathe([(.085,0),(.085,.5)],beechz,18)
    for k in range(NK):
        r,c=divmod(k,5); z=z0-DZ*(r*5+PERM[c]); kk=r*5+PERM[c]; yb=YB[c]+.06*math.sin(r*.9); dn=kk in KEYS; rot=lever(kk,z,yb,dn); yy,xx=rot(yb,.42); rise=.16+.085*(4-c); a=Matrix.Rotation(random.uniform(-.03,.03),4,'Z')@Matrix.Rotation(-pi/2+random.uniform(-.03,.03),4,'Y')@Matrix.Rotation(random.uniform(0,6),4,'Z')
        e=bpy.data.objects.new('k',None); s.collection.objects.link(e); e.matrix_world=Matrix.Translation((XB-xx-rise-.27,yy,z))@a
        for m in (but,rg_,pe): link(m,'button',None,par=e)
        link(st,'stem',None,(XB-xx+.02,yy,z),(0,-pi/2,0))
    # pivots: two combs of beech with a wire through all of them
    for y in (PIV,):
        box(XB-.10,y,0,.20,.20,5.35,beechz,.02); tube([(XB-.36,y,-2.66),(XB-.36,y,2.66)],.018,wire,'axle',8)
        for k in range(NK+1): box(XB-.27,y,z0+DZ/2-DZ*k,.42,.13+.02*(k%2),.052,beech,.012,(random.uniform(-.02,.02),0,0))
    # the rail that holds the springs, with a pin for each
    box(XB-.12,2.60,0,.24,.17,5.45,beechz,.03)
    for k in range(NK): link(scr,'pin',None,(XB-.24,2.60,z0-DZ*k+.02),(0,-pi/2,random.uniform(0,3)))
    # screws in the board
    for y,z in ((-2.50,-2.50),(-2.50,2.50)): link(scr,'screw',None,(XB,y,z),(0,-pi/2,random.uniform(0,3))).scale=(1.9,)*3
wz2=mahogany('mahG',2,.8)
# ------------------------------------------------------------------ the bellows
SEC,FOLD=3,5; LEN=4.0+7.5*OPEN; PHI=-math.radians(6+22*OPEN)
def path(t):    # 0..1 -> matrix: an arc that turns away from the eye
    a=PHI*t; R=LEN/PHI; return Matrix.Translation((R*math.sin(a),R*(1-math.cos(a)),0))@Matrix.Rotation(a,4,'Z')
def at(t,P,dx=0.): M=path(t); return [M@Vector((dx,y,z)) for y,z in P]
def bellows():
    fr=.30/LEN; n=SEC; part=(1-fr*(n-1))/n; dep=.95; sub=6
    for k in range(n):
        t0=k*(part+fr); R=[at(t0,outline(A-dep,.22,sub))]; 
        for i in range(FOLD):
            tm=t0+part*(i+.5)/FOLD+random.uniform(-.0011,.0011); te=t0+part*(i+1)/FOLD; h=A-.05+random.uniform(-.02,.02); e=.030
            R+=[at(tm,outline(h,.20,sub),-e),at(tm,outline(h,.20,sub),e),at(te,outline(A-dep,.22,sub))]
            # linen over the edge, metal on the corners
            hh=h+.02; pr=[(-.050,-.11),(-.056,-.04),(-.042,.006),(0,.020),(.042,.006),(.056,-.04),(.050,-.11)]; loft([at(tm,outline(hh+v,.21),u) for u,v in pr],lin,'edge',ang=70)
            cs=[(-.064,-.15),(-.070,-.04),(-.054,.018),(0,.036),(.054,.018),(.070,-.04),(.064,-.15)]
            for q in range(4):
                sy,sz=((-1,-1),(1,-1),(1,1),(-1,1))[q]; L_=.30+random.uniform(-.03,.03); c=.21
                def cor(h): return [(sy*(h-c-L_),sz*h),(sy*(h-c),sz*h),(sy*h,sz*(h-c)),(sy*h,sz*(h-c-L_))]
                loft([at(tm,cor(hh+v),u) for u,v in cs],nick,'cap',closed=False,ang=60)
        loft(R,pap,'folds',ang=25)
        if k<n-1:      # a wooden frame with metal bands
            a=t0+part; b=a+fr; e=.03/LEN; loft([at(a,outline(A-dep,.2)),at(a+e,outline(A-.03,.16)),at(a+2*e,outline(A+.02,.16)),at(b-2*e,outline(A+.02,.16)),at(b-e,outline(A-.03,.16)),at(b,outline(A-dep,.2))],ebony,'frame')
            m=(a+b)/2; w=.095; loft([at(m,outline(A+.02,.16),-w),at(m,outline(A+.055,.16),-w+.015),at(m,outline(A+.055,.16),w-.015),at(m,outline(A+.02,.16),w)],nick,'band'); M=path(m)
            for sd in range(4):
                for q in np.linspace(-A+.45,A-.45,6):
                    p,rot={0:((0,q,A+.055),(0,0,0)),1:((0,-A-.055,q),(pi/2,0,0)),2:((0,A+.055,q),(-pi/2,0,0)),3:((0,q,-A-.055),(pi,0,0))}[sd]; o=link(scr,'screw',None,p,rot); bpy.context.view_layer.update(); o.matrix_world=M@o.matrix_world
            o=[tube([(0,-1.9+.16*math.cos(x),A+.05+.20*math.sin(x)) for x in np.linspace(-.3,pi+.3,16)],.030,nick,'eye',10)][0]; o.matrix_world=M@o.matrix_world
box_end(Matrix()); mechanics(); bellows(); box_end(path(1.)@Matrix.Rotation(pi,4,'Z'))
# ------------------------------------------------------------------ the bar at night
tab=mahogany('table',0,.34); o=box(4,2,-3.35,46,30,.5,tab,.02)
dark=mat('dark',(.004,.0025,.002),.9,0,rvar=0); box(4,17,6,60,.2,30,dark,0); box(46,0,6,.2,80,40,dark,0)
def lamp(x,y,z,r,c,e): m=mat('l%f%f'%(x,z),(0,0,0),.5,emit=c,es=e,rvar=0); me=lathe([(r*math.sin(a),-r*math.cos(a)) for a in np.linspace(.02,pi-.02,14)],m,24); o=link(me,'lamp',None,(x,y,z)); o.visible_diffuse=False
rg=random.Random(4)
for x,z in ((-1,3.4),(3.4,3.2),(6.2,1.6),(9.6,2.9),(12.4,1.2),(15.2,2.6),(18.4,1.4),(21,3.0),(24,1.6),(27,2.6),(30,1.3)): lamp(x+rg.uniform(-.6,.6),15+rg.uniform(-2,1.5),z+rg.uniform(-.5,.5),rg.uniform(.10,.20),(1,.42+rg.uniform(-.1,.12),.10),rg.uniform(16,38))
for y,z in ((-13,1.2),(-9.5,3.4),(-6.2,1.0),(-3.4,2.7),(-.6,4.3),(2.2,1.7),(5.2,3.3),(8.4,1.2),(11,3.9),(14,2.2)): lamp(40+rg.uniform(-3,2),y+rg.uniform(-.6,.6),z+rg.uniform(-.4,.6),rg.uniform(.14,.26),(1,.40+rg.uniform(-.1,.12),.09),rg.uniform(14,30))
world((.05,.035,.03),.5)
area((-6.5,-5.5,9.5),(-1,-.5,0),3.2,2.2,640,(1,.88,.72)); area((9,-9,7),(4,-1,0),6,1.6,330,(1,.72,.45)); area((6,9,8),(3,2,1),9,2,520,(1,.60,.34)); area((-13,3,2.5),(-3,0,0),2.2,6,260,(1,.66,.40)); area((-4,-15,1.5),(0,0,-1),10,2.5,130,(.72,.82,1)); area((2,-2,15),(2,0,0),5,5,240,(1,.86,.70))
c=bpy.data.cameras.new('c'); o=bpy.data.objects.new('c',c); s.collection.objects.link(o); s.camera=o; loc=Vector(eval(os.environ.get('CAM','(-12.1,-10.9,5.9)'))); aim=Vector(eval(os.environ.get('AIM','(2.15,-1.45,-.05)'))); o.location=loc; o.rotation_euler=(aim-loc).to_track_quat('-Z','Y').to_euler(); c.lens=float(os.environ.get('LENS','47')); c.sensor_width=36
c.dof.use_dof=True; c.dof.focus_distance=(Vector((-3.2,-1.6,.5))-loc).length+.4; c.dof.aperture_fstop=1.1 if False else 2.0; c.dof.aperture_blades=0
r=s.render; r.resolution_x,r.resolution_y=W,H; r.resolution_percentage=int(pct); s.view_settings.exposure=float(os.environ.get('EXP','0.5')); s.cycles.max_bounces=7; r.image_settings.color_mode='RGB'
if len(sys.argv)>6: x,y,w,h=map(float,sys.argv[6:10]); r.use_border=True; r.use_crop_to_border=True; r.border_min_x=x/W; r.border_max_x=(x+w)/W; r.border_min_y=1-(y+h)/H; r.border_max_y=1-y/H
go(out,spp)
