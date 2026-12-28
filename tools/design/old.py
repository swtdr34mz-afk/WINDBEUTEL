"""Wood that has been played for a hundred years, brass, printed paper; and the carver's lines (whiplash curves)"""
from kit import *
from shapely.geometry import Polygon,Point,LineString,MultiPolygon
from shapely.ops import unary_union
from shapely import affinity
class G:     # short names for shader nodes
    def __init__(g,name): g.m=bpy.data.materials.new(name); g.m.use_nodes=True; g.nt=g.m.node_tree; g.b=g.nt.nodes['Principled BSDF']
    def n(g,k,**v):
        q=g.nt.nodes.new('ShaderNode'+k)
        for a,x in v.items(): setattr(q,a,x)
        return q
    def L(g,a,b): g.nt.links.new(a,b)
    def put(g,s_,v): g.L(v,s_) if hasattr(v,'node') else setattr(s_,'default_value',(*v,1) if isinstance(v,tuple) and len(v)==3 and s_.type=='RGBA' else v)
    def set(g,**v):
        for a,x in v.items(): g.put(g.b.inputs[a.replace('_',' ')],x)
        return g
    def op(g,o,a,b=0.,clamp=False): q=g.n('Math',operation=o,use_clamp=clamp); g.put(q.inputs[0],a); g.put(q.inputs[1],b); return q.outputs[0]
    def rng(g,v,a,b,c=0.,d=1.,smooth=True): q=g.n('MapRange',interpolation_type='SMOOTHSTEP' if smooth else 'LINEAR'); g.put(q.inputs[0],v); [g.put(q.inputs[i+1],x) for i,x in enumerate((a,b,c,d))]; return q.outputs[0]
    def mix(g,f,a,b,mode='MIX'): q=g.n('Mix',data_type='RGBA',blend_type=mode); g.put(q.inputs[0],f); g.put(q.inputs[6],a); g.put(q.inputs[7],b); return q.outputs[2]
    def co(g,scale=(1,1,1),loc=None): q=g.n('Mapping'); q.inputs['Scale'].default_value=scale; g.L(g.rest(),q.inputs[0]); (g.L(loc,q.inputs['Location']) if loc else None); return q.outputs[0]
    def rest(g):      # where a point lies on the thing itself: the folds move, their print must stay on the paper (attribute 'rest', where 'laid' is 1; else the object's own place)
        if not hasattr(g,'_rest'): t=g.n('TexCoord'); a=g.n('Attribute',attribute_name='rest'); q=g.n('Mix',data_type='VECTOR'); k=g.n('Attribute',attribute_name='laid'); g.L(k.outputs['Fac'],q.inputs[0]); g.L(t.outputs['Object'],q.inputs[4]); g.L(a.outputs['Vector'],q.inputs[5]); g._rest=q.outputs[1]
        return g._rest
    def noise(g,vec,scale,det=6,ro=.6,dist=0.): q=g.n('TexNoise'); g.L(vec,q.inputs['Vector']); [q.inputs[k].__setattr__('default_value',v) for k,v in (('Scale',scale),('Detail',det),('Roughness',ro),('Distortion',dist))]; return q.outputs['Fac']
    def ramp(g,f,cols): return ramp(g.nt,f,cols)
    def bump(g,h,k,d,n=None): q=g.n('Bump'); q.inputs['Strength'].default_value=k; q.inputs['Distance'].default_value=d; g.L(h,q.inputs['Height']); (g.L(n,q.inputs['Normal']) if n else None); return q.outputs[0]
    def random(g): return g.n('ObjectInfo').outputs['Random']
def oldwood(name,along,deep,mid,light,bare,figure=1.,cracks=1.,wear=1.,gloss=.5,edge=.10):
    """deep/mid/light = the figure, bare = the wood where the varnish is gone"""
    g=G(name); perp=[i for i in range(3) if i!=along]; o=g.n('CombineXYZ'); r=g.random(); [g.L(g.op('MULTIPLY',r,k),o.inputs[i]) for i,k in enumerate((37.,53.,71.))]
    st=[1.]*3; st[along]=.16; p=g.co(tuple(st),o.outputs[0]); w=g.noise(p,.62,3,.5); w2=g.noise(p,2.1,4,.55)
    sp=g.n('SeparateXYZ'); g.L(p,sp.inputs[0]); a,b=[sp.outputs[i] for i in perp]
    # years: rings of a trunk whose heart lies outside the board, bent by its growth
    rad=g.op('SQRT',g.op('ADD',g.op('POWER',g.op('ADD',g.op('MULTIPLY',a,.55),1.3),2.),g.op('POWER',g.op('ADD',g.op('MULTIPLY',b,1.),.7),2.))); rad=g.op('ADD',g.op('ADD',rad,g.op('MULTIPLY',w,1.9*figure)),g.op('MULTIPLY',w2,.22)); fr=g.op('FRACT',g.op('MULTIPLY',rad,5.2)); ring=g.op('MULTIPLY',g.rng(fr,.0,.82),g.rng(fr,1.,.90))
    sf=[34.]*3; sf[along]=1.0; fib=g.noise(g.co(tuple(sf),o.outputs[0]),1.,5,.62); sq=[70.]*3; sq[along]=2.6; por=g.noise(g.co(tuple(sq),o.outputs[0]),1.,2,.5); pore=g.rng(por,.34,.43)
    f=g.op('ADD',g.op('MULTIPLY',ring,.50),g.op('ADD',g.op('MULTIPLY',fib,.34),g.op('MULTIPLY',g.noise(g.co(),.8,4,.6),.34))); col=g.ramp(f,((.30,light),(.52,mid),(.86,deep)))
    col=g.mix(g.op('MULTIPLY',g.op('SUBTRACT',1.,pore),.62),col,tuple(x*.30 for x in deep))
    # cracks along the grain, a few long ones
    sc=[1.35]*3; sc[along]=.10; c0=g.noise(g.co(tuple(sc),o.outputs[0]),1.35,5,.55,.25); cl=g.op('ABSOLUTE',g.op('SUBTRACT',c0,.5)); where=g.rng(g.noise(g.co((.5,.5,.5),o.outputs[0]),1.1,2,.5),.46,.55); crack=g.op('MULTIPLY',g.rng(cl,.013,.003),where) if cracks else g.op('MULTIPLY',0.,0.)
    # where hands, straps and tables took the varnish away: the edges first
    be=g.n('Bevel',samples=6); be.inputs['Radius'].default_value=edge; geo=g.n('NewGeometry'); dot=g.n('VectorMath',operation='DOT_PRODUCT'); g.L(be.outputs[0],dot.inputs[0]); g.L(geo.outputs['Normal'],dot.inputs[1]); ed=g.rng(dot.outputs['Value'],.997,.86); n1=g.noise(g.co(),1.7,9,.70); n2=g.noise(g.co(),5.5,8,.72)
    worn=g.op('MULTIPLY',g.rng(g.op('ADD',g.op('MULTIPLY',ed,.40*wear),g.op('ADD',g.op('MULTIPLY',n1,.55),g.op('MULTIPLY',n2,.32))),.60,.70),.92)
    ss=[.9,.9,.9]; sv=[60.]*3; sv[(along+1)%3]=1.; scr1=g.rng(g.noise(g.co((3.,46.,9.)),1.,2,.5),.70,.735); scr2=g.rng(g.noise(g.co((44.,5.,3.)),1.,2,.5),.715,.745); scr=g.op('MAXIMUM',scr1,scr2)
    raw=g.mix(g.op('MULTIPLY',ring,.55),bare,tuple(x*.55 for x in bare)); raw=g.mix(g.op('MULTIPLY',g.op('SUBTRACT',1.,pore),.7),raw,tuple(x*.22 for x in bare)); col=g.mix(worn,col,raw); col=g.mix(g.op('MULTIPLY',scr,.42),col,bare)
    # dirt where no cloth ever came
    ao=g.n('AmbientOcclusion',samples=4); ao.inputs['Distance'].default_value=.45; dirt=g.op('MULTIPLY',g.rng(g.op('ADD',ao.outputs['AO'],g.op('MULTIPLY',g.op('SUBTRACT',n2,.5),.5)),.85,.35),.80); col=g.mix(dirt,col,(.010,.006,.004)); stain=g.rng(g.noise(g.co(),.55,6,.65),.60,.42); col=g.mix(g.op('MULTIPLY',stain,.45),col,tuple(x*.30 for x in deep)); col=g.mix(crack,col,(.004,.002,.0015))
    h=g.op('ADD',g.op('MULTIPLY',pore,.35),g.op('MULTIPLY',ring,.18)); h=g.op('SUBTRACT',h,g.op('MULTIPLY',crack,5.)); h=g.op('SUBTRACT',h,g.op('MULTIPLY',worn,.55)); h=g.op('SUBTRACT',h,g.op('MULTIPLY',scr,.35)); nr=g.bump(h,.55,.014); dent=g.bump(g.noise(g.co(),1.3,3,.5),.22,.09,nr)
    # old varnish: thick, netted with fine cracks
    v=g.n('TexVoronoi',feature='DISTANCE_TO_EDGE'); v.inputs['Scale'].default_value=9.; vs=[1.]*3; vs[along]=.55; g.L(g.co(tuple(vs)),v.inputs['Vector']); net=g.rng(v.outputs['Distance'],.0,.035)
    g.set(Base_Color=col,Roughness=g.op('ADD',.50,g.op('MULTIPLY',worn,.22)),Normal=dent,Coat_Weight=g.op('MULTIPLY',g.op('SUBTRACT',1.,g.op('MAXIMUM',worn,g.op('MAXIMUM',crack,dirt)),True),gloss),Coat_Roughness=g.rng(n1,.3,.7,.07,.26),Coat_Normal=g.bump(net,.16,.008,g.bump(g.noise(g.co(),3.1,3,.5),.10,.05))); return g.m
def oldbrass(name='oldbrass',col=(.80,.53,.22),dark=(.10,.055,.022),r=.24):
    g=G(name); n=g.noise(g.co(),4.6,10,.74); ao=g.n('AmbientOcclusion',samples=4); ao.inputs['Distance'].default_value=.16; be=g.n('Bevel',samples=4); be.inputs['Radius'].default_value=.03; geo=g.n('NewGeometry'); dot=g.n('VectorMath',operation='DOT_PRODUCT'); g.L(be.outputs[0],dot.inputs[0]); g.L(geo.outputs['Normal'],dot.inputs[1]); ed=g.rng(dot.outputs['Value'],.99,.88)
    pat=g.op('MAXIMUM',g.rng(n,.56,.40),g.rng(ao.outputs['AO'],.85,.45)); pat=g.op('MULTIPLY',pat,g.op('SUBTRACT',1.,g.op('MULTIPLY',ed,.8))); c=g.mix(pat,col,dark); g.set(Base_Color=c,Metallic=1.,Roughness=g.op('ADD',r,g.op('MULTIPLY',pat,.32)),Normal=g.bump(g.noise(g.co(),21.,6,.7),.14,.012)); return g.m
def cloth(name,c0,c1,sc=5.): g=G(name); n=g.noise(g.co(),sc,9,.72); g.set(Base_Color=g.ramp(n,((.34,c0),(.60,c1))),Roughness=.78,Normal=g.bump(g.noise(g.co(),60.,3,.6),.35,.012)); return g.m
# ------------------------------------------------------------------ the carver's lines
def whip(x,y,a,l,k0,k1,w0,w1,n=70,tip=.0):   # a clothoid that swells and thins; -> outline, end point, end angle
    X,Y,A=[x],[y],a; P=[(x,y,a)]; d=l/n
    for i in range(n): t=(i+.5)/n; A+=(k0+(k1-k0)*t)*d; x+=d*math.cos(A); y+=d*math.sin(A); P.append((x,y,A))
    w=lambda t:(w0+(w1-w0)*t)*(1+.9*math.sin(pi*t)**2*.6); return unary_union([Polygon([(P[i][0]-s_*math.sin(P[i][2])*w(i/n)/2*1.,P[i][1]+s_*math.cos(P[i][2])*w(i/n)/2) for s_,i in ((1,j),(1,j+1),(-1,j+1),(-1,j))]).buffer(.002) for j in range(n)]+[Point(P[-1][0],P[-1][1]).buffer(max(w1/2,tip))]),(x,y,A),P
def leafP(x,y,l,w,a,bend=0.,n=18):
    T=np.linspace(0,1,n); c=[]; d=[]
    for t in T: b=a+bend*(t-.5); cx=x+l*t*math.cos(a+bend*(t-1)*.5); cy=y+l*t*math.sin(a+bend*(t-1)*.5); q=w*math.sin(pi*t**.8)**.9; c.append((cx-q*math.sin(b),cy+q*math.cos(b))); d.append((cx+q*math.sin(b),cy-q*math.cos(b)))
    return Polygon(c+d[::-1]).buffer(.003)
def rings_(g): return [np.array(p.exterior.coords)[:-1] for p in (g.geoms if isinstance(g,MultiPolygon) else [g]) if p.area>.002]
def panel(w,h):    # pierced panel of a box: width x height round 0,0. -> (outline of the opening, carving)
    top=h/2; O=unary_union([Polygon([(-w/2,-h/2),(w/2,-h/2),(w/2,top-w/2*.8),(-w/2,top-w/2*.8)]),affinity.scale(Point(0,top-w/2*.8).buffer(w/2,64),1,.8,origin=(0,top-w/2*.8))]).buffer(-.10).buffer(.10); H=[]; b=-h/2-.05; add=lambda *a:H.append(whip(*a)[0]); R_=lambda *a:whip(*a)
    def chain(x,y,a,segs,w0,w1,leaves=()):     # several whips in one stroke; leaves: (where 0..1, length, width, turn, bend)
        L=sum(q[0] for q in segs); at=0; Q=[]
        for l,k0,k1 in segs: g,(x,y,a),P=whip(x,y,a,l,k0,k1,w0+(w1-w0)*at/L,w0+(w1-w0)*(at+l)/L,60,w1*.5 if at+l<L-1e-6 else w1*1.05); H.append(g); Q+=P[:-1]; at+=l
        for t,l,wd,tu,bd in leaves: p=Q[int(t*(len(Q)-1))]; H.append(leafP(p[0],p[1],l,wd,p[2]+tu,bd))
        return Q
    g,e,P=whip(0,b,pi/2,h*.56,0,0,.13,.10); H.append(g)      # the stem
    # up along the side and home in a volute
    chain(.02,b+.10,.10,((1.25,.9,1.25),(1.35,.10,-.05),(1.9,.4,6.4)),.15,.055,((.17,.34,.06,-.75,.7),(.36,.50,.075,.80,-.9),(.52,.55,.08,.62,-.9),(.66,.36,.055,-.8,.8)))
    # from the stem outwards, a great curl
    chain(.01,b+.42,pi/2-.12,((.95,-.25,-1.5),(1.75,-1.7,-7.2)),.11,.045,((.30,.42,.065,.55,-.7),(.46,.30,.05,.8,-.8)))
    chain(.01,b+1.15,pi/2-.05,((.60,-.1,-1.9),(1.15,-2.0,-9.)),.085,.04,((.36,.32,.05,.7,-.8),))
    y0=b+h*.555      # a lily
    for l,wd,a_,bd in ((h*.255,.095,pi/2-.36,-.75),(h*.215,.085,pi/2-.90,-1.35),(h*.14,.06,pi/2-1.55,-1.7)): H.append(leafP(0,y0-.02,l,wd,a_,bd))
    # the crown under the arch
    chain(0,top-.05,-.12,((.50,-.9,-1.2),(.95,-1.6,-9.)),.085,.04,((.40,.30,.05,.75,-.8),))
    half=unary_union(H); c=unary_union([half,affinity.scale(half,-1,1,origin=(0,0)),leafP(0,y0-.05,h*.31,.12,pi/2)]); c=c.buffer(.012).buffer(-.012); c=Polygon(c.exterior,[r for r in c.interiors if Polygon(r).area>.005]) if not hasattr(c,'geoms') else c; return O,c.intersection(O).simplify(.004)
if __name__=='__main__':
    from PIL import Image,ImageDraw
    O,c=panel(2.45,3.9); k=180; im=Image.new('L',(500,760),0); d=ImageDraw.Draw(im); f=lambda P:[(250+x*k,380-y*k) for x,y in P]; [d.polygon(f(r),fill=90) for r in rings_(O)]; h_=O.difference(c)
    for p in (h_.geoms if hasattr(h_,'geoms') else [h_]):
        d.polygon(f(p.exterior.coords),fill=255); [d.polygon(f(r.coords),fill=90) for r in p.interiors]
    im.save('/home/claude/g/carve.png')
