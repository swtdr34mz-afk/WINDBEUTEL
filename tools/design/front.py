"""The board under and over the picture: mahogany, nickel, twelve buttons of horn and pearl to turn. front.py OUT.png PERCENT SAMPLES [x y w h of 1500 x 960]"""
import sys,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kit import *
out,pct,spp=sys.argv[1],float(sys.argv[2]),int(sys.argv[3]); W,H=1500,960; HERE=os.path.dirname(os.path.abspath(__file__)); U=lambda x,y:((x-W/2)/100,(H/2-y)/100)
from place import *
wood=mahogany('board',0,.78); wood2=mahogany('board2',0,.50); inlay=mat('inlay',(1.,.93,.77),.42,.10,rvar=.12); LITH=set(LIT_HOLES)
glow=bpy.data.materials.new('glow'); glow.use_nodes=True; b=glow.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value=(.02,.008,.003,1); b.inputs['Emission Color'].default_value=(1,.40,.025,1); b.inputs['Emission Strength'].default_value=1.35; blk=mat('blk',(.004,.003,.003),.8,rvar=0)
def text(t,x,y,size,font,m,z=.0,sp=1.,ext=.004,al='CENTER',bev=0.):
    c=bpy.data.curves.new(t,'FONT'); c.body=t; c.font=bpy.data.fonts.load(HERE+'/fonts/'+font+'.ttf',check_existing=True); c.size=size; c.align_x=al; c.align_y='CENTER'; c.extrude=ext; c.space_character=sp; c.bevel_depth=bev; o=bpy.data.objects.new(t,c); s.collection.objects.link(o); c.materials.append(m); bpy.context.view_layer.update()
    ref=bpy.data.curves.new('H','FONT'); ref.body='H'; ref.font=c.font; ref.size=size; ref.align_y='CENTER'; q=bpy.data.objects.new('H',ref); s.collection.objects.link(q); bpy.context.view_layer.update(); mid=(q.bound_box[0][1]+q.bound_box[2][1])/2; bpy.data.objects.remove(q); o.location=(*U(x,y),z); o.location.y-=mid; return o
def plate(P,z0,z1,m,name,bev=.02,holes=()):      # lies flat, x,y in pixels
    cu=bpy.data.curves.new(name,'CURVE'); cu.dimensions='2D'; cu.fill_mode='BOTH'; h=z1-z0; cu.extrude=h/2-bev; cu.bevel_depth=bev; cu.bevel_resolution=4; cu.offset=-bev
    for q in (P,*holes): q=np.array([U(*p) for p in q],'f4'); sp=cu.splines.new('POLY'); sp.points.add(len(q)-1); sp.points.foreach_set('co',np.concatenate([q,np.zeros((len(q),1)),np.ones((len(q),1))],1).astype('f4').ravel()); sp.use_cyclic_u=True
    o=bpy.data.objects.new(name,cu); s.collection.objects.link(o); o.location.z=(z0+z1)/2; cu.materials.append(m); return o
ivk=mat('ivk',(.80,.68,.47),.26,0,rvar=.10,coat=.5)
R=lambda x0,y0,x1,y1,r,n=8:[(cx+r*math.cos(a),cy+r*math.sin(a)) for cx,cy,q in ((x1-r,y1-r,0),(x0+r,y1-r,1),(x0+r,y0+r,2),(x1-r,y0+r,3)) for a in [(q+i/n)*pi/2 for i in range(n+1)]]
c_=lambda x,y,r,n=28:[(x+r*math.cos(2*pi*i/n),y+r*math.sin(2*pi*i/n)) for i in range(n)]
ringm=loft([[(r*math.cos(2*pi*i/24),r*math.sin(2*pi*i/24),h) for i in range(24)] for r,h in ((.031,.0),(.032,.008),(.038,.014),(.044,.009),(.046,0))],nick,'e')
ringm,_o=ringm.data,ringm; bpy.data.objects.remove(_o)
# ---- the two boards, with the holes of the knobs' lights drilled through
plate([(-30,-30),(1530,-30),(1530,TOP),(-30,TOP)],-.40,0,wood,'top',.03,(R(*SLOT,9),))
plate([(-30,BOT),(1530,BOT),(1530,990),(-30,990)],-.40,0,wood,'bottom',.03)
for i,x in enumerate(KX):
    for j,a in enumerate(ANG):
        X,Y=U(x+RING*math.sin(a),KY-RING*math.cos(a)); link(lathe([(.034,0),(.001,.0004)],glow if (i,j) in LITH else blk,16),'h',None,(X,Y,.003)); link(C._mesh.setdefault('eye',ringm),'eye',None,(X,Y,0))
# ---- rails of nickel, screwed on
for y,w in ((TOP-6,13),(BOT+6,13)):
    a,b=U(-20,y),U(1520,y); Q=[(-w/200,0),(-w/200+.01,.05),(-.02,.075),(.02,.075),(w/200-.01,.05),(w/200,0)]; loft([[(X,a[1]+u,v) for u,v in Q] for X in np.linspace(a[0],b[0],60)],nick,'rail',closed=False,ang=50)
    for x in range(60,1500,115): link(scr,'screw',None,(*U(x,y),.074),(0,0,random.uniform(0,3)))
# ---- corner plates, pierced
def leaf(x,y,l,w,a,n=14): P=[(t,w*math.sin(pi*t)**.8) for t in np.linspace(0,1,n)]; P=P+[(t,-v) for t,v in P[-2:0:-1]]; return [(x+t*l*math.cos(a)-v*math.sin(a),y+t*l*math.sin(a)+v*math.cos(a)) for t,v in P]
for sx in (1,-1):
    e=(lambda x:x) if sx>0 else (lambda x:1500-x); P=[(e(12),948),(e(12),874),(e(18),868),(e(92),942),(e(86),948)]; base=(24,936); hol=[[(e(x),y) for x,y in leaf(base[0]+3,base[1]-3,l,w,-pi/4+d)] for l,w,d in ((38,3.8,0),(31,3.2,.52),(31,3.2,-.52))]
    plate(P,-.005,.035,nick,'corner',.010,hol)
    for x,y in ((21,884),(76,939)): link(scr,'screw',None,(*U(e(x),y),.034),(0,0,random.uniform(0,3)))
# ---- slot of the name of the sound: nickel round a dark glass
x0,y0,x1,y1=SLOT; plate(R(x0-5,y0-5,x1+5,y1+5,13),-.02,.05,nick,'frame',.018,(R(x0,y0,x1,y1,9),)); plate(R(x0-4,y0-4,x1+4,y1+4,9),-.16,-.09,mat('glass',(.006,.0035,.003),.10,rvar=.03,coat=1),'slot',.01)
prn=prl.copy(); [q.inputs['Scale'].__setattr__('default_value',(4.2,4.2,2)) for q in prn.node_tree.nodes if q.type=='MAPPING']; b=prn.node_tree.nodes['Principled BSDF']; b.inputs['Metallic'].default_value=0; src=b.inputs['Base Color'].links[0].from_socket; prn.node_tree.links.new(src,b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value=.16
# ---- the name: mother of pearl let into the wood, a line of nickel round it
for k,(m,ofs,z) in enumerate(((blk,.009,.0005),(prn,0.,.004))): o=text('Windbeutel',NAME[0],NAME[1]+2,.55,'ElsieSwashCaps-Black',m,z,1.03,.003); o.data.offset=ofs
# ---- words that stay
F='JosefinSans-Bold'
for i,t in enumerate(KN): text(t,KX[i],KY+LAB,.205,F,inlay,.0,1.10,.003)
for g,t in enumerate(GN):
    a,b=KX[3*g]-36,KX[3*g+2]+36; m=(a+b)/2; o=text(t,m,GY,.185,F,inlay,.0,1.42,.003); w=o.dimensions.x*50+14
    for p,q in ((a,m-w),(m+w,b)): u,v=U(p,GY),U(q,GY); box((u[0]+v[0])/2,u[1],.002,v[0]-u[0],.012,.006,nick,0)
for t,x in HEADS: text(t,x,WY,.215,F,inlay,.0,1.16,.003)
for t,x in SWT:
    text(t,x+15,WY,.19,F,inlay,.0,1.06,.003,'LEFT')
for x in [q for _,q in SWT]: link(lathe([(.048,-.05),(.050,.010),(.062,.026),(.076,.020),(.080,0)],nick,30),'eye',None,(*U(x,WY),0)); link(lathe([(.05,.004),(.03,.016),(.002,.020)],glow if x==SWT[0][1] else mat('off%d'%x,(.10,.022,.006),.12,rvar=0,coat=1),24),'lamp',None,(*U(x,WY),0))
# ---- knobs: the button of the instrument, large. Nickel collar, body of old horn, a disc of pearl
def knob(x,v):
    e=bpy.data.objects.new('k',None); s.collection.objects.link(e); X,Y=U(x,KY); e.location=(X,Y,0); k=.335; rn=random.Random(int(x))
    link(lathe([(k*1.12,0),(k*1.12,.03),(k*1.07,.06),(k*1.0,.065),(k*.97,.03)],nick,96),'collar',None,par=e)
    fl=lambda t,h:(.010*(.5+.5*math.cos(t*2*pi*40))**.7 if .10<h<.40 else 0); t=bpy.data.objects.new('t',None); s.collection.objects.link(t); t.parent=e; t.rotation_euler[2]=-v+0
    link(lathe([(k*.93,.0),(k*.95,.10),(k*.955,.13),(k*.95,.30),(k*.935,.40),(k*.90,.435),(k*.80,.455),(k*.70,.450)],ivk,320,flute=fl),'body',None,par=t)
    link(lathe([(k*.735,.44),(k*.725,.468),(k*.69,.482),(k*.655,.470),(k*.645,.44)],horn,96),'horn',None,par=t)
    link(lathe([(k*.65,.445),(k*.62,.462),(k*.35,.474),(.003,.477)],prn,96),'pearl',None,par=t)
    o=box(0,k*.83,.452,.034,k*.30,.040,ebony,.005,par=t); link(lathe([(.030,0),(.030,.012),(.018,.022),(.002,.024)],nick,20),'pin',None,(0,k*.40,.470),par=t)
for x,v in zip(KX,VAL): knob(x,v)
# ---- light: one lamp on the left, the room behind it
world((.10,.085,.07),.45); area((-8,6,7),(0,-1,0),4,2.4,560,(1,.86,.68)); area((9,3,8),(3,-2,0),3,4,120,(1,.74,.50)); area((0,-12,5),(0,-3,0),15,2,150,(1,.72,.48)); area((-2,2,15),(0,0,0),10,4,170,(1,.92,.82)); area((0,13,3.5),(0,3,0),16,2,170,(1,.84,.66))
c=bpy.data.cameras.new('c'); c.type='ORTHO'; c.ortho_scale=15; o=bpy.data.objects.new('c',c); s.collection.objects.link(o); o.location=(0,0,20); s.camera=o; r=s.render; r.resolution_x,r.resolution_y=W,H; r.resolution_percentage=int(pct); r.film_transparent=True; r.image_settings.color_mode='RGBA'; s.view_settings.exposure=float(os.environ.get('EXP','.25'))
if len(sys.argv)>4: x,y,w,h=map(float,sys.argv[4:8]); r.use_border=True; r.use_crop_to_border=True; r.border_min_x=x/W; r.border_max_x=(x+w)/W; r.border_min_y=1-(y+h)/H; r.border_max_y=1-y/H
go(out,spp)
