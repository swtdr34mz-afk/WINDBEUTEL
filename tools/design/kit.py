"""Materials and meshes for both pictures of the panel"""
import warnings; warnings.filterwarnings("ignore")
import sys,os,math,random,numpy as np,bpy
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import common as C
from common import *
from mathutils import Vector,Matrix
s=C.reset(11); pi=math.pi
# ------------------------------------------------------------------ materials
def nodes(m): nt=m.node_tree; return nt,nt.nodes['Principled BSDF'],nt.links.new
def noise(nt,scale,stretch=(1,1,1),det=8,ro=.6,dist=0.,co='Object'):
    t=nt.nodes.new('ShaderNodeTexCoord'); mp=nt.nodes.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value=stretch; nt.links.new(t.outputs[co],mp.inputs[0]); n=nt.nodes.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value=scale; n.inputs['Detail'].default_value=det; n.inputs['Roughness'].default_value=ro; n.inputs['Distortion'].default_value=dist; nt.links.new(mp.outputs[0],n.inputs['Vector']); return n.outputs['Fac']
def ramp(nt,f,cols):
    q=nt.nodes.new('ShaderNodeValToRGB'); e=q.color_ramp.elements; e[0].position,e[0].color=cols[0][0],(*cols[0][1],1); e[1].position,e[1].color=cols[-1][0],(*cols[-1][1],1)
    for p,c in cols[1:-1]: k=e.new(p); k.color=(*c,1)
    nt.links.new(f,q.inputs[0]); return q.outputs[0]
def mul(nt,a,b,f=1.):
    q=nt.nodes.new('ShaderNodeMix'); q.data_type='RGBA'; q.blend_type='MULTIPLY'; q.inputs[0].default_value=f; nt.links.new(a,q.inputs[6]); nt.links.new(b,q.inputs[7]); return q.outputs[2]
def bump(nt,h,k,d=.02):
    q=nt.nodes.new('ShaderNodeBump'); q.inputs['Strength'].default_value=k; q.inputs['Distance'].default_value=d; nt.links.new(h,q.inputs['Height']); return q.outputs[0]
def mahogany(name,along,dark=1.):
    m=bpy.data.materials.new(name); m.use_nodes=True; nt,b,L=nodes(m); st=[5.5]*3; st[along]=.32; big=[1.3]*3; big[along]=.16; por=[42.]*3; por[along]=1.9
    a=ramp(nt,noise(nt,1.6,st,10,.62,.9),((.30,(.050*dark,.010*dark,.0045*dark)),(.52,(.150*dark,.034*dark,.012*dark)),(.74,(.30*dark,.082*dark,.026*dark))))
    c=ramp(nt,noise(nt,1.1,big,4,.5,1.8),((.30,(.45,.42,.40)),(.70,(1.15,1.1,1.05)))); p=noise(nt,1.,por,3,.5); d=ramp(nt,p,((.36,(.35,.30,.28)),(.47,(1,1,1))))
    L(mul(nt,mul(nt,a,c),d,.85),b.inputs['Base Color']); b.inputs['Roughness'].default_value=.33; b.inputs['Coat Weight'].default_value=.75; b.inputs['Coat IOR'].default_value=1.5
    L(ramp(nt,noise(nt,2.2,(1,1,1),9,.66),((.35,(.06,)*3),(.62,(.20,)*3),(.8,(.42,)*3))),b.inputs['Coat Roughness']); L(bump(nt,p,.10,.006),b.inputs['Normal']); L(bump(nt,noise(nt,1.6,(1,1,1),5,.5),.05,.05),b.inputs['Coat Normal']); return m
def nickel(name='nickel',col=(.74,.68,.56),r0=.17,r1=.46):
    m=bpy.data.materials.new(name); m.use_nodes=True; nt,b,L=nodes(m); b.inputs['Metallic'].default_value=1
    f=noise(nt,5.2,(1,1,1),10,.74); L(ramp(nt,f,((.24,tuple(x*.66 for x in col)),(.37,tuple(x*.92 for x in col)),(.62,col))),b.inputs['Base Color']); L(ramp(nt,f,((.32,(r1+.18,)*3),(.5,(r1*.8,)*3),(.7,(r0,)*3))),b.inputs['Roughness']); L(bump(nt,noise(nt,26,(1,1,1),6,.7),.10,.01),b.inputs['Normal']); return m
wx,wz,wy=mahogany('mahX',0),mahogany('mahZ',2),mahogany('mahY',1,.9); nick=nickel(); brass=nickel('brass',(.62,.43,.19),.18,.5)
ebony=mat('ebony',(.010,.008,.008),.30,0,.08,60,rvar=.12,coat=.5)
def ivory():
    m=bpy.data.materials.new('ivory'); m.use_nodes=True; nt,b,L=nodes(m); o=nt.nodes.new('ShaderNodeObjectInfo'); mix=nt.nodes.new('ShaderNodeMix'); mix.data_type='RGBA'; mix.inputs[6].default_value=(.80,.62,.34,1); mix.inputs[7].default_value=(.88,.76,.54,1); L(o.outputs['Random'],mix.inputs[0])
    L(mul(nt,mix.outputs[2],ramp(nt,noise(nt,4.,(1,1,.2),8,.7),((.34,(.52,.40,.26)),(.55,(1,1,1)))),.7),b.inputs['Base Color']); b.inputs['Roughness'].default_value=.27; b.inputs['Coat Weight'].default_value=.45; b.inputs['Coat Roughness'].default_value=.10; b.inputs['Subsurface Weight'].default_value=.22; b.inputs['Subsurface Radius'].default_value=(.10,.055,.025); b.inputs['Subsurface Scale'].default_value=1; return m
ivo=ivory()
def paper():    # what the folds are papered with: nearly black green, marbled, rubbed
    m=bpy.data.materials.new('paper'); m.use_nodes=True; nt,b,L=nodes(m); v=noise(nt,2.6,(1,1,1),9,.72,2.6); L(ramp(nt,v,((.36,(.004,.010,.013)),(.49,(.014,.050,.060)),(.53,(.095,.135,.095)),(.56,(.014,.050,.056)),(.72,(.006,.018,.026)))),b.inputs['Base Color']); b.inputs['Roughness'].default_value=.42; b.inputs['Specular IOR Level'].default_value=.45; L(bump(nt,noise(nt,30,(1,1,1),4,.6),.22,.01),b.inputs['Normal']); return m
def linen(): m=mat('linen',(.62,.52,.36),.55,0,.28,55,rvar=.12); nt,b,L=nodes(m); L(ramp(nt,noise(nt,4.5,(1,1,1),9,.72),((.33,(.12,.085,.05)),(.46,(.42,.33,.20)),(.66,(.72,.63,.46)))),b.inputs['Base Color']); return m
pap,lin=paper(),linen()
def leather(name,c0,c1,r=.5): m=mat(name,c1,r,0,.5,46,rvar=.14); nt,b,L=nodes(m); L(ramp(nt,noise(nt,3.6,(1,1,1),9,.7),((.33,c0),(.62,c1))),b.inputs['Base Color']); return m
strapm=leather('strap',(.055,.024,.010),(.19,.085,.034),.42)
# ------------------------------------------------------------------ meshes
def mesh(V,F,m,name,sm=True,ang=38):
    me=bpy.data.meshes.new(name); me.from_pydata([tuple(map(float,v)) for v in V],[],[tuple(map(int,f)) for f in F]); me.validate(); me.update(); me.materials.append(m)
    if sm:
        for p in me.polygons: p.use_smooth=True
        me.set_sharp_from_angle(angle=math.radians(ang))
    o=bpy.data.objects.new(name,me); s.collection.objects.link(o); return o
def loft(R,m,name,caps=(False,False),closed=True,**k):
    R=[np.asarray(r,float) for r in R]; n=len(R[0]); V=np.concatenate(R); F=[]
    for i in range(len(R)-1):
        for j in range(n if closed else n-1): a,b=i*n+j,i*n+(j+1)%n; F.append((a,b,b+n,a+n))
    if caps[0]: F.append(tuple(range(n))[::-1])
    if caps[1]: F.append(tuple(range((len(R)-1)*n,len(R)*n)))
    return mesh(V,F,m,name,**k)
def outline(h,c,sub=1):   # a square with cut corners, in y,z
    P=[(-h+c,-h),(h-c,-h),(h,-h+c),(h,h-c),(h-c,h),(-h+c,h),(-h,h-c),(-h,-h+c)]; o=[]
    for a,b in zip(P,P[1:]+P[:1]):
        for i in range(sub): t=i/sub; o.append((a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t))
    return np.array(o)
def tube(P,r,m,name,n=10,closed=False,flat=1.):
    P=[Vector(p) for p in P]; N=len(P); R=[]; up=None
    for i,p in enumerate(P):
        a=P[(i-1)%N] if closed or i else p; b=P[(i+1)%N] if closed or i<N-1 else p; t=(b-a).normalized()
        if up is None: up=t.orthogonal().normalized()
        up=(up-t*up.dot(t)).normalized(); q=t.cross(up); rr=r(i/(N-1)) if callable(r) else r
        R.append([p+up*(rr*math.cos(2*pi*k/n))+q*(rr*flat*math.sin(2*pi*k/n)) for k in range(n)])
    if closed: R.append(R[0])
    return loft(R,m,name,(not closed,not closed),ang=60)
def bead(a,b,r,m=None): return tube([a,b],r,m or nick,'bead',12)
def pale(name,along,c0,c1,k=1.):   # raw wood, brown with age and fingers
    m=bpy.data.materials.new(name); m.use_nodes=True; nt,b,L=nodes(m); st=[7.*k]*3; st[along]=.35*k; por=[60.]*3; por[along]=2.5
    g=ramp(nt,noise(nt,1.7,st,9,.6,.7),((.30,c0),(.70,c1))); d=ramp(nt,noise(nt,.75,(1,1,1),9,.70),((.30,(.36,.25,.16)),(.52,(.88,.80,.70)),(.72,(1.08,1.04,1.0)))); p=noise(nt,1.,por,3,.5); q=ramp(nt,p,((.36,(.55,.45,.38)),(.46,(1,1,1)))); o=nt.nodes.new('ShaderNodeObjectInfo'); r=nt.nodes.new('ShaderNodeMapRange'); r.inputs[3].default_value=.72; r.inputs[4].default_value=1.12; L(o.outputs['Random'],r.inputs[0]); h=nt.nodes.new('ShaderNodeHueSaturation'); L(r.outputs[0],h.inputs['Value']); L(mul(nt,mul(nt,g,d),q,.8),h.inputs['Color'])
    L(h.outputs[0],b.inputs['Base Color']); b.inputs['Roughness'].default_value=.46; b.inputs['Coat Weight'].default_value=.12; b.inputs['Coat Roughness'].default_value=.3; L(bump(nt,p,.16,.006),b.inputs['Normal']); return m
spruce=pale('spruce',2,(.40,.255,.135),(.68,.50,.31)); beech=pale('beech',1,(.46,.315,.195),(.80,.62,.43),1.3); beechz=pale('beechz',2,(.32,.20,.115),(.58,.42,.26))
def pearl():
    m=bpy.data.materials.new('pearl'); m.use_nodes=True; nt,b,L=nodes(m); o=nt.nodes.new('ShaderNodeObjectInfo'); t=nt.nodes.new('ShaderNodeTexCoord'); mp=nt.nodes.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value=(9,9,3); L(t.outputs['Object'],mp.inputs[0]); cx=nt.nodes.new('ShaderNodeCombineXYZ'); mm=nt.nodes.new('ShaderNodeMath'); mm.operation='MULTIPLY'; mm.inputs[1].default_value=60; L(o.outputs['Random'],mm.inputs[0]); L(mm.outputs[0],cx.inputs[0]); L(mm.outputs[0],cx.inputs[1]); L(cx.outputs[0],mp.inputs['Location']); n=nt.nodes.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value=.8; n.inputs['Detail'].default_value=4; n.inputs['Distortion'].default_value=2.2; L(mp.outputs[0],n.inputs['Vector'])
    L(ramp(nt,n.outputs['Fac'],((.26,(.30,.27,.24)),(.38,(.80,.62,.50)),(.47,(.42,.60,.58)),(.54,(.88,.80,.66)),(.62,(.78,.52,.50)),(.72,(.92,.86,.74)))),b.inputs['Base Color']); b.inputs['Metallic'].default_value=.35; b.inputs['Roughness'].default_value=.22; b.inputs['Coat Weight'].default_value=1; b.inputs['Coat Roughness'].default_value=.05; L(bump(nt,n.outputs['Fac'],.35,.03),b.inputs['Normal']); return m
prl=pearl(); horn=pale('horn',2,(.17,.075,.022),(.50,.32,.15),.8); horn.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value=.28; horn.node_tree.nodes['Principled BSDF'].inputs['Coat Weight'].default_value=.5; pad=leather('pad',(.10,.035,.016),(.24,.10,.05),.7); hole=mat('hole',(.006,.003,.002),.9,rvar=0); wire=mat('wire',(.52,.50,.46),.28,1,rvar=.1); felt=mat('felt',(.012,.10,.055),.95,0,.5,60,rvar=0,sheen=.4)
scr=lathe([(.045,0),(.045,.010),(.036,.018),(.012,.020)],nick,20)
