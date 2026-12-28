"""The wood round the picture: a carved lintel above, the edge of the old table below with twelve turned knobs. front.py OUT.png PERCENT SAMPLES [x y w h of 1500 x 1012]"""
import sys,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from old import *
from place import *
out,pct,spp=sys.argv[1],float(sys.argv[2]),int(sys.argv[3]); W,H=1500,PH; HERE=os.path.dirname(os.path.abspath(__file__)); U=lambda x,y:((x-W/2)/100,(H/2-y)/100)
beam=oldwood('beam',0,(.036,.013,.005),(.150,.056,.019),(.31,.140,.050),(.48,.29,.14),figure=1.1,wear=.9,gloss=.35,edge=.16); lint=oldwood('lint',0,(.024,.008,.003),(.095,.033,.011),(.20,.085,.030),(.38,.22,.10),wear=.9,gloss=.15,edge=.10)
shine=nickel('shine',(.92,.66,.30),.16,.34); turn=oldwood('turn',2,(.10,.032,.010),(.33,.115,.034),(.55,.24,.08),(.72,.48,.24),cracks=0,wear=1.0,gloss=.6,edge=.05); br=oldbrass(); ink=mat('ink',(.86,.66,.36),.45,.35,rvar=.12); blk=mat('blk',(.004,.003,.003),.8,rvar=0)
glow=G('glow'); glow.set(Base_Color=(.02,.008,.003),Emission_Color=(1.,.43,.020),Emission_Strength=1.05); glow=glow.m; MODE=os.environ.get('MODE',''); LITH=set(LIT_HOLES) if not MODE else {(i,j) for i in range(12) for j in range(19)} if MODE=='lit' else set()   # MODE: off = nothing shines, lit = everything, a number = all knobs at this one of 64 places
def solid(P,z0,z1,m,bev=.02,px=True):      # shapely, pixels
    if px: P=affinity.affine_transform(P,[.01,0,0,-.01,-W/200,H/200])
    core=P.buffer(-bev,join_style=1).simplify(.002); cu=bpy.data.curves.new('p','CURVE'); cu.dimensions='2D'; cu.fill_mode='BOTH'; cu.extrude=max(.0005,(z1-z0)/2-bev); cu.bevel_depth=bev; cu.bevel_resolution=3
    for p in (core.geoms if hasattr(core,'geoms') else [core]):
        for r in (p.exterior,*p.interiors): q=np.array(r.coords)[:-1]; sp=cu.splines.new('POLY'); sp.points.add(len(q)-1); sp.points.foreach_set('co',np.concatenate([q.astype('f4'),np.zeros((len(q),1)),np.ones((len(q),1))],1).astype('f4').ravel()); sp.use_cyclic_u=True
    o=bpy.data.objects.new('p',cu); s.collection.objects.link(o); me=bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(o); me.materials.clear(); me.materials.append(m)
    for p in me.polygons: p.use_smooth=True
    me.set_sharp_from_angle(angle=math.radians(35)); o=bpy.data.objects.new('p',me); s.collection.objects.link(o); o.location.z=(z0+z1)/2; return o
def text(t,x,y,size,m,z=.0,sp=1.,ext=.004,al='CENTER',fat=0.):
    c=bpy.data.curves.new(t,'FONT'); c.body=t; c.font=bpy.data.fonts.load(HERE+'/fonts/Amarante-Regular.ttf',check_existing=True); c.size=size; c.align_x=al; c.extrude=ext; c.space_character=sp; c.offset=fat; o=bpy.data.objects.new(t,c); s.collection.objects.link(o); c.materials.append(m)
    ref=bpy.data.curves.new('H','FONT'); ref.body='H'; ref.font=c.font; ref.size=size; q=bpy.data.objects.new('H',ref); s.collection.objects.link(q); bpy.context.view_layer.update(); mid=(q.bound_box[0][1]+q.bound_box[2][1])/2; bpy.data.objects.remove(q); X,Y=U(x,y); o.location=(X,Y-mid,z); return o
rrect=lambda x0,y0,x1,y1,r:Polygon([(x0+r,y0+r),(x1-r,y0+r),(x1-r,y1-r),(x0+r,y1-r)]).buffer(r,16)
def edge_line(P,m,prof):       # a moulding along an open line of pixels; profile: across (down), up
    R=[]; P=[Vector((*U(x,y),0)) for x,y in P]
    for i,p in enumerate(P): t=(P[min(i+1,len(P)-1)]-P[max(i-1,0)]).normalized(); n=Vector((t.y,-t.x,0)); R.append([p+n*u+Vector((0,0,v)) for u,v in prof])
    return loft(R,m,'mould',closed=False,ang=28)
# ---- the lintel: it swings down at both ends
def swing(x): d=min(x,1500-x); t=max(0,1-d/215.); return TOP+92*t**2.6
top=[(x,swing(x)) for x in np.linspace(-20,1520,241)]; solid(Polygon([(-20,-20),*top,(1520,-20)]),-.40,0,lint,.03)
edge_line(top,lint,[(-.17,-.0),(-.15,.045),(-.10,.06),(-.06,.02),(-.02,.03),(.03,.085),(.075,.07),(.09,-.02),(.09,-.3)]); edge_line([(x,y-21) for x,y in top],br,[(-.018,0),(-.012,.014),(.012,.014),(.018,0)])
# ---- whips of brass in the corners
def corner():
    H_=[]; 
    def go_(x,y,a,segs,w0,w1,leaves=()):
        L=sum(q[0] for q in segs); at=0; Q=[]
        for l,k0,k1 in segs: g,(x,y,a),P=whip(x,y,a,l,k0,k1,w0+(w1-w0)*at/L,w0+(w1-w0)*(at+l)/L,60,w1*.6); H_.append(g); Q+=P[:-1]; at+=l
        for t,l,wd,tu,bd in leaves: p=Q[int(t*(len(Q)-1))]; H_.append(leafP(p[0],p[1],l,wd,p[2]+tu,bd))
    go_(0,-.02,-.95,((.55,.9,1.1),(.95,-.4,-1.2),(.62,-2.5,-11)),.085,.035,((.20,.32,.045,-.55,.6),(.40,.30,.045,.60,-.7),(.60,.24,.038,-.6,.6)))
    go_(.12,-.20,-1.35,((.42,.6,1.6),(.42,3.,13)),.06,.03,((.4,.2,.03,-.6,.6),)); return unary_union(H_).buffer(.004)
cg=corner()
# ---- the table's edge: a thick plank, and a moulding of worn wood where the picture ends
solid(Polygon([(-30,BOT),(1530,BOT),(1530,PH+30),(-30,PH+30)]),-.40,0,beam,.03)
edge_line([(x,BOT+8) for x in np.linspace(-20,1520,60)],lint,[(-.12,-.3),(-.12,.02),(-.09,.075),(-.03,.09),(.02,.04),(.05,.045),(.08,.02),(.10,.0)]); edge_line([(x,BOT+8+15) for x in np.linspace(-20,1520,60)],br,[(-.018,0),(-.012,.014),(.012,.014),(.018,0)])
nail=lathe([(.040,0),(.038,.012),(.028,.022),(.012,.028),(.003,.029)],br,18)
for sx in (1,-1):       # fittings as on the box itself
    e=(lambda x:x) if sx>0 else (lambda x:1500-x); L=[(8,952),(92,952),(85,941),(62,935),(47,917),(26,901),(19,876),(8,868)]; solid(Polygon([(e(x),y+PH-960) for x,y in L]),-.004,.034,br,.012)
    for x,y in ((78,946),(15,884),(43,930)): link(nail,'nail',None,(*U(e(x),y+PH-960),.033))
# ---- lit holes
ringm=loft([[(r*math.cos(2*pi*i/24),r*math.sin(2*pi*i/24),h) for i in range(24)] for r,h in ((.030,0),(.031,.008),(.037,.015),(.044,.010),(.046,0))],br,'e'); ringd=ringm.data; bpy.data.objects.remove(ringm)
for i,x in enumerate(KX):
    for j,a in enumerate(ANG): X,Y=U(x+RING*math.sin(a),KY-RING*math.cos(a)); link(lathe([(.034,0),(.001,.0004)],glow if (i,j) in LITH else blk,16),'h',None,(X,Y,.003)); link(ringd,'eye',None,(X,Y,0))
# ---- the name of the sound under glass
for (x0,y0,x1,y1),r in ((SLOT,16),(KEYSLOT,16),(SCALESLOT,16)): solid(rrect(x0-6,y0-6,x1+6,y1+6,r).difference(rrect(x0,y0,x1,y1,r-4)),-.02,.055,br,.018); solid(rrect(x0-3,y0-3,x1+3,y1+3,r-4),-.15,-.085,mat('glass',(.006,.0035,.003),.10,rvar=.03,coat=1),.01)
# ---- the name in brass, words let into the wood
text('Windbeutel',NAME[0],NAME[1]+0,.60,blk,.0003,1.03,.002,fat=.022); text('Windbeutel',NAME[0],NAME[1]+0,.60,br,.010,1.03,.012,fat=.009)
for i,t in enumerate(KN): text(t,KX[i],KY+LAB,.225,ink,0,1.12,.003,fat=.0045)
for g,t in enumerate(GN):
    a,b=KX[3*g]-40,KX[3*g+2]+40; m=(a+b)/2; o=text(t,m,GY,.215,ink,0,1.45,.003,fat=.0045); bpy.context.view_layer.update(); w=o.dimensions.x*50+16
    for p,q in ((a,m-w),(m+w,b)): u,v=U(p,GY),U(q,GY); box((u[0]+v[0])/2,u[1],.002,v[0]-u[0],.014,.008,br,0); link(nail,'n',None,(*U(p if p==a else q,GY),0)).scale=(.6,)*3
for t,x,y in HEADS: text(t,x,y,.235,ink,0,1.2,.003,fat=.005)
for t,x,y in SWT: text(t,x+15,y,.205,ink,0,1.08,.003,'LEFT',fat=.0045); link(ringd,'eye',None,(*U(x,y),0)).scale=(1.7,1.7,1.7); link(lathe([(.052,.004),(.03,.018),(.002,.022)],glow if MODE=='lit' else mat('off%d'%x,(.10,.022,.006),.12,rvar=0,coat=1),24),'lamp',None,(*U(x,y),0))
# ---- knobs: turned on the lathe, waxed by a hundred years of thumbs
def knob(x,v):
    e=bpy.data.objects.new('k',None); s.collection.objects.link(e); X,Y=U(x,KY); e.location=(X,Y,0); k=.335; rn=random.Random(int(x)); t=bpy.data.objects.new('t',None); s.collection.objects.link(t); t.parent=e; t.rotation_euler[2]=-v
    link(lathe([(k*1.13,0),(k*1.13,.03),(k*1.08,.055),(k*1.0,.05),(k*.96,.02)],br,96),'collar',None,par=e); fl=lambda q,h:(.013*(.5+.5*math.cos(q*2*pi*28))**.8 if .08<h<.36 else 0)
    link(lathe([(k*.92,0),(k*.97,.09),(k*.985,.14),(k*.975,.30),(k*.95,.37),(k*.90,.415),(k*.83,.425),(k*.80,.405),(k*.765,.405),(k*.74,.43),(k*.62,.455),(k*.46,.440)],turn,300,flute=fl),'body',None,(rn.uniform(-.001,.001),0,0),par=t)
    link(lathe([(k*.47,.42),(k*.465,.455),(k*.42,.470),(k*.375,.455),(k*.365,.43)],br,64),'cap',None,par=t); link(lathe([(k*.37,.435),(k*.30,.452),(.003,.460)],prl,48),'pearl',None,par=t); box(0,k*.70,.445,.042,k*.46,.06,shine,.010,par=t)
for x,v in zip(KX,VAL if not MODE.isdigit() else [math.radians(-135+270*int(MODE)/63)]*12): knob(x,v)
world((.09,.065,.045),.5); area((-8,6,7),(0,-1,0),3.4,2.2,1000,(1,.84,.64)); area((9,3,8),(3,-2,0),3,4,130,(1,.70,.44)); area((0,-12,5),(0,-3,0),15,2,130,(1,.66,.40)); area((-2,2,15),(0,0,0),10,4,150,(1,.88,.74)); area((0,13,3.5),(0,3,0),16,2,230,(1,.74,.48))
c=bpy.data.cameras.new('c'); c.type='ORTHO'; c.ortho_scale=15; o=bpy.data.objects.new('c',c); s.collection.objects.link(o); o.location=(0,0,20); s.camera=o; r=s.render; r.resolution_x,r.resolution_y=W,H; r.resolution_percentage=int(pct); r.film_transparent=True; r.image_settings.color_mode='RGBA'; s.view_settings.exposure=float(os.environ.get('EXP','.85'))
if MODE.isdigit(): sys.argv+=['60',str(KY-40),'1380','80']
if len(sys.argv)>4: x,y,w,h=map(float,sys.argv[4:8]); r.use_border=True; r.use_crop_to_border=True; r.border_min_x=x/W; r.border_max_x=(x+w)/W; r.border_min_y=1-(y+h)/H; r.border_max_y=1-y/H
go(out,spp)
