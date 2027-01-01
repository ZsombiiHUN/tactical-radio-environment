"""Rev E shaders: everything is driven by position, edges and crevices, so it can be baked to game textures."""
import parts
from parts import *
class G:
    def __init__(s,name,c,rough,metal=0):
        s.m=mat(name,c,rough,metal);s.t=s.m.node_tree;s.p=s.t.nodes['Principled BSDF'];s.geo=s.nd('NewGeometry');s.P=s.geo.outputs['Position']
        q=s.nd('SeparateXYZ');s.ln(s.geo.outputs['Normal'],q.inputs[0]);s.nz=q.outputs['Z']
        q=s.nd('SeparateXYZ');s.ln(s.P,q.inputs[0]);s.z=q.outputs['Z']
    def nd(s,k,**kw):
        n=s.t.nodes.new('ShaderNode'+k)
        for a,v in kw.items():setattr(n,a,v)
        return n
    def ln(s,a,b_):s.t.links.new(a,b_)
    def put(s,v,i):
        if isinstance(v,(int,float,tuple)):i.default_value=v
        else:s.ln(v,i)
    def noise(s,scale,d=4,stretch=None,turn=(0,0,0),rough=.55):
        n=s.nd('TexNoise');n.inputs['Scale'].default_value=scale;n.inputs['Detail'].default_value=d;n.inputs['Roughness'].default_value=rough
        if stretch:
            q=s.nd('Mapping');s.ln(s.P,q.inputs['Vector']);q.inputs['Rotation'].default_value=tuple(map(rad,turn));q.inputs['Scale'].default_value=stretch;s.ln(q.outputs[0],n.inputs['Vector'])
        else:s.ln(s.P,n.inputs['Vector'])
        return n.outputs[0]
    def map(s,v,a,b_,c=0,d=1):
        n=s.nd('MapRange');s.put(v,n.inputs[0])
        for i,x in zip((1,2,3,4),(a,b_,c,d)):n.inputs[i].default_value=x
        return n.outputs[0]
    def op(s,o,a,b_):
        n=s.nd('Math',operation=o);s.put(a,n.inputs[0]);s.put(b_,n.inputs[1]);return n.outputs[0]
    def mul(s,*v):
        r=v[0]
        for x in v[1:]:r=s.op('MULTIPLY',r,x)
        return r
    def mix(s,f,a,b_):
        n=s.nd('MixRGB');s.put(f,n.inputs[0]);s.put(a,n.inputs[1]);s.put(b_,n.inputs[2]);return n.outputs[0]
    def edge(s,w=.0013):
        q=s.nd('Bevel');q.samples=6;q.inputs[0].default_value=w;d=s.nd('VectorMath',operation='DOT_PRODUCT')
        s.ln(q.outputs[0],d.inputs[0]);s.ln(s.geo.outputs['Normal'],d.inputs[1]);return s.map(d.outputs['Value'],.995,.93)
    def ao(s,dist=.011):
        q=s.nd('AmbientOcclusion');q.samples=6;q.inputs['Distance'].default_value=dist;return q.outputs['AO']
def shade(c,f,g=0):
    k=col(c)[:3];a=sum(k)/3;return tuple(min(1,(v*(1-g)+a*g)*f) for v in k)+(1,)
def paintwork(name,c,rough=.56,wear=.5,dirt=.6,metal='B9B7AE',primer='77765A',peel=.1,base_metal=0):
    g=G(name,c,rough);p=g.p
    k=g.mix(g.map(g.noise(5,5),.33,.67),shade(c,.84),shade(c,1.13))
    k=g.mix(g.mul(g.map(g.noise(60,6),.4,.7),.35),k,shade(c,.78,.2))
    k=g.mix(g.mul(g.map(g.nz,.4,1),.28),k,shade(c,1.42,.35))                    # sun-faded top faces
    region=g.map(g.noise(8,3),.47,.62)
    lines=g.op('MAXIMUM',g.map(g.noise(1,2,(5,330,9),(0,0,24)),.685,.70),g.map(g.noise(1,2,(260,7,300),(14,31,0)),.69,.705))
    scr=g.mul(lines,region,.55*min(1,.4+wear))
    k=g.mix(scr,k,shade(c,2.3,.3))
    # crevice grime, rain streaks, settled dust
    grime=g.mul(g.map(g.ao(),.82,.38),g.map(g.noise(42,5),.3,.62),.85*dirt);k=g.mix(grime,k,col('241F16'))
    side=g.map(g.op('ABSOLUTE',g.nz,0),.6,.2)
    streak=g.mul(g.map(g.noise(1,5,(75,75,3.2)),.52,.7),side,.34*dirt);k=g.mix(streak,k,col('2C281D'))
    dust=g.op('MAXIMUM',g.mul(g.map(g.nz,.6,.97),g.map(g.noise(11,8,rough=.72),.42,.7),g.map(g.noise(170,8,rough=.75),.36,.62),.5*dirt),g.mul(g.map(g.z,.085,.004),g.map(g.noise(30,8,rough=.7),.34,.6),g.map(g.noise(210,6,rough=.75),.28,.56),1.05*dirt))
    k=g.mix(dust,k,col('97886A'))
    # paint rubbed through at the edges, plus a few chips
    e=g.edge();s=g.op('ADD',g.mul(e,.6),g.noise(75,8,rough=.62));T=1.235-.19*wear
    halo=g.map(s,T-.10,T);k=g.mix(g.mul(halo,.55 if wear else 0),k,col(primer))
    bare=g.op('MAXIMUM',g.map(s,T,T+.018),g.mul(g.map(g.noise(330,6,rough=.72),.715,.73),region)) if wear else 0
    k=g.mix(bare,k,col(metal));g.ln(k,p.inputs['Base Color'])
    if wear:g.ln(bare,p.inputs['Metallic'])
    r=g.map(g.noise(17,6),.32,.68,rough*.82,min(1,rough*1.2));r=g.op('ADD',r,g.mul(dust,.4));r=g.op('SUBTRACT',r,g.mul(bare,.22)) if wear else r
    g.ln(r,p.inputs['Roughness'])
    h=g.op('ADD',g.mul(g.noise(1100,2),peel),g.mul(g.noise(190,3),peel*1.3))
    if wear:h=g.op('SUBTRACT',h,g.mul(bare,.5))
    bp=g.nd('Bump');bp.inputs['Strength'].default_value=.55;bp.inputs['Distance'].default_value=.00016;g.ln(h,bp.inputs['Height']);g.ln(bp.outputs[0],p.inputs['Normal'])
    return g.m
def metalwork(name,c,rough=.32,dirt=.6,brush=0):
    g=G(name,c,rough,1);p=g.p
    k=g.mix(g.map(g.noise(55,5),.35,.7),col(c),shade(c,.68))
    f=g.mul(g.map(g.ao(.006),.85,.4),.85*dirt);k=g.mix(f,k,col('2A251B'));g.ln(k,p.inputs['Base Color'])
    g.ln(g.op('SUBTRACT',1,g.mul(f,.8)),p.inputs['Metallic'])
    r=g.map(g.noise(95,7,rough=.7),.33,.67,rough*.7,min(1,rough*1.55))
    if brush:r=g.op('ADD',r,g.mul(g.noise(1,2,(20,1800,20)),brush))
    g.ln(r,p.inputs['Roughness'])
    bp=g.nd('Bump');bp.inputs['Strength'].default_value=.25;bp.inputs['Distance'].default_value=.0001;g.ln(g.noise(480,4),bp.inputs['Height']);g.ln(bp.outputs[0],p.inputs['Normal'])
    return g.m
def print_ink(name,c,loss=.5):
    g=G(name,c,.62);k=g.mix(g.map(g.noise(90,5),.35,.7),col(c),shade(c,.7));g.ln(k,g.p.inputs['Base Color'])
    tr_=g.nd('BsdfTransparent');mx=g.nd('MixShader');a=g.op('MAXIMUM',g.map(g.noise(420,6,rough=.7),.69-.13*loss,.72-.13*loss),g.mul(g.map(g.noise(1,2,(9,380,12),(0,0,40)),.66,.67),.9))
    g.ln(a,mx.inputs[0]);g.ln(g.p.outputs[0],mx.inputs[1]);g.ln(tr_.outputs[0],mx.inputs[2]);g.ln(mx.outputs[0],g.t.nodes['Material Output'].inputs[0]);return g.m
def lens(name,c,power):
    m=mat(name,c,.12);p=m.node_tree.nodes['Principled BSDF'];p.inputs['Emission Color'].default_value=col(c);p.inputs['Emission Strength'].default_value=power;p.inputs['Coat Weight'].default_value=1;p.inputs['Coat Roughness'].default_value=.05;return m
O='4A4C36'
carc=paintwork('E01 | Olive paint on aluminium',O,.52,.74,.75)
carc2=paintwork('E02 | Olive paint, panels','474934',.5,.45,.55)
base=paintwork('E03 | Olive paint, base plate',O,.55,.85,1)
fins=paintwork('E04 | Painted heat sink','42442F',.55,.8,.8)
blk=paintwork('E05 | Black anodised','1D1E1F',.42,.62,.65,'9D9C95','3A3A38',.05)
black=paintwork('E06 | Black nylon','17181A',.48,0,.7,peel=.2)
rubber=paintwork('E07 | Rubber','141516',.68,0,.8,peel=.25)
tubeskin=paintwork('E08 | Glass fibre radome','50523D',.5,.12,.5,'8A8A74','6A6B52',.05)
red=paintwork('E09 | Faded red enamel','8E1D12',.42,.7,.7,'A9A7A0','5A2018',.06)
sheet=paintwork('E10 | Repaired olive','53543B',.6,.5,.6)
coax=paintwork('E11 | Coax jacket','101112',.42,0,.55,peel=.03)
bare=metalwork('E12 | Stainless bar','C2C1BB',.2,.5,.12)
nickel=metalwork('E13 | Nickel plate','B9B4A4',.25,.8)
steel=metalwork('E14 | Stainless screws','B2B1AB',.28,.9)
worn=metalwork('E15 | Zinc plate','8E8C80',.4,.9)
alloy=metalwork('E16 | Cast aluminium','A9A9A3',.42,.7)
plate=metalwork('E17 | Etched data plate','B5B4AC',.36,.5,.25)
brass=metalwork('E18 | Brass','9C7B3E',.32,.9)
metal=blk;dark=blk
white=print_ink('E19 | White panel lettering','CFCDBA',.42)
stencil=print_ink('E20 | Sprayed stencil','C6C3A6',.42)
etched=print_ink('E21 | Black etch','121210',.35)
paper=paintwork('E22 | Paper label','C6C2B2',.7,0,.7,peel=.02)
tape=paintwork('E23 | Yellow band','A8781E',.55,.2,.7,'50523D','8A6A2A',.05)
green=lens('E24 | Green lamp','12A02C',.9);amber=lens('E25 | Amber lamp','D94E00',.75);fault=lens('E26 | Unlit red lamp','4A0A07',0)
for n in ('black','rubber','metal','dark','red','brass','alloy','steel','worn','green','amber','fault'):setattr(parts,n,globals()[n])
def spin(o,a):o.matrix_basis=o.matrix_basis@Matrix.Rotation(rad(a),4,'Z');return o
def screw(pt,r=Z,a=2.65,m=None):
    """Cross-recessed pan head on a washer. No two are turned the same way."""
    m=m or steel;t=rng.uniform(0,90)
    cyl('Washer',offset(pt,r,(0,0,.3)),a*1.85,.7,worn,.16,r,28)
    cyl('Pan head',offset(pt,r,(0,0,1.35)),a*1.38,1.7,m,.62,r,28)
    for k in (0,90):spin(box('Cross recess',offset(pt,r,(0,0,2.19)),(a*1.35,a*.27,.1),gap,0,r),t+k)
def cut(o,tools):
    for t in tools:
        q=o.modifiers.new('Hole','BOOLEAN');q.object=t;q.operation='DIFFERENCE';q.solver='EXACT';o.modifiers.move(len(o.modifiers)-1,0)
    b.context.view_layer.objects.active=o
    for q in [q.name for q in o.modifiers if q.type=='BOOLEAN']:b.ops.object.modifier_apply(modifier=q)
    for t in tools:b.data.objects.remove(t,do_unlink=True)
    return o
CH=(340,450,132);ZC=80;FY=-228.5
def moved(fn,M):
    old=set(S.objects);fn()
    for o in [o for o in S.objects if o not in old]:o.matrix_basis=M@o.matrix_basis
def front(dz=0):return Matrix.Translation(tr((0,FY,ZC)))@Matrix.Rotation(pi/2,4,'X')@Matrix.Translation(tr((0,0,-dz)))
def rear():return Matrix.Translation(tr((0,225,ZC)))@Matrix.Rotation(pi,4,'Z')@Matrix.Rotation(pi/2,4,'X')
