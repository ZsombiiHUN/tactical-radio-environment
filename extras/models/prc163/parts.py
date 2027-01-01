"""TRE RJ-4 | metric hardware, shaders and lettering. Dimensions in millimetres."""
import bpy as b, os, sys, math, random, time
from pathlib import Path
from mathutils import Vector as V, Euler, Matrix
from math import sin,cos,pi,radians as rad
root=Path(__file__).resolve().parent
os.chdir(root)
b.ops.wm.read_factory_settings(use_empty=True)
S=b.context.scene
S.unit_settings.system='METRIC'
S.unit_settings.length_unit='MILLIMETERS'
rng=random.Random(243)
Z=(0,0,0); F=(90,0,0); R=(90,0,90); L=(90,0,-90); B=(90,0,180)
def rot(a):return Euler(tuple(map(rad,a)))
def tr(pt):return V(pt)*.001
def offset(pt,r,d):return V(pt)+rot(r).to_matrix()@V(d)
def group(name):
    global C
    C=b.data.collections.get(name)
    if C is None:
        C=b.data.collections.new(name);S.collection.children.link(C)
def col(c):
    return tuple(((v+.055)/1.055)**2.4 if v>.04045 else v/12.92 for v in (int(c[i:i+2],16)/255 for i in [0,2,4]))+(1,)
def mat(name,c,rough=.52,metal=0,grain=0,dirt=0,emit=0):
    m=b.data.materials.new(name);m.use_nodes=True;m.diffuse_color=col(c)
    m.metallic=metal;m.roughness=rough
    t=m.node_tree;p=t.nodes.get('Principled BSDF')
    p.inputs['Roughness'].default_value=rough;p.inputs['Base Color'].default_value=col(c)
    p.inputs['Metallic'].default_value=metal
    if emit:
        p.inputs['Emission Color'].default_value=col(c);p.inputs['Emission Strength'].default_value=emit
    if not (grain or dirt):return m
    def node(k,x,y):
        n=t.nodes.new('ShaderNode'+k);n.location=(x,y);return n
    def link(a,i,c,j):t.links.new(a.outputs[i],c.inputs[j])
    tc=node('TexCoord',-1400,0)
    def noise(scale,x,y,detail=3):
        n=node('TexNoise',x,y);n.inputs['Scale'].default_value=scale;n.inputs['Detail'].default_value=detail
        n.inputs['Roughness'].default_value=.68;link(tc,'Object',n,'Vector');return n
    def ramp(n,x,y,lo,hi,a,c):
        q=node('ValToRGB',x,y);g,h=q.color_ramp.elements
        g.position=lo;h.position=hi;g.color=a;h.color=c;link(n,0,q,0);return q
    def tint(f):return tuple(min(1,v*f) for v in col(c)[:3])+(1,)
    broad=noise(19,-1150,600,6)
    grit=noise(1450,-1120,-350,2)
    if dirt:
        base=ramp(broad,-840,640,.22,.78,tint(.53),tint(1.38))
        scratches=node('TexVoronoi',-1100,220);scratches.feature='DISTANCE_TO_EDGE'
        scratches.inputs['Scale'].default_value=39;link(tc,'Object',scratches,'Vector')
        width=ramp(scratches,-835,240,.0007,.0058,(1,1,1,1),(0,0,0,1))
        breakup=noise(165,-1120,-65,4)
        wear=ramp(breakup,-835,-40,.54,.66,(0,0,0,1),(1,1,1,1))
        mult=node('Math',-500,275);mult.operation='MULTIPLY';link(width,0,mult,0);link(wear,0,mult,1)
        mix=node('MixRGB',-220,475);link(mult,0,mix,0);link(base,0,mix,1);mix.inputs[2].default_value=tint(2+4*dirt)
        link(mix,0,p,'Base Color')
        rr=ramp(broad,-550,850,.33,.68,(rough*.72,)*3+(1,),(min(1,rough*1.21),)*3+(1,))
        link(rr,0,p,'Roughness')
    if grain:
        bp=node('Bump',-330,-290);bp.inputs['Strength'].default_value=grain;bp.inputs['Distance'].default_value=.00019
        link(grit,0,bp,'Height');link(bp,0,p,'Normal')
    return m
olive=mat('01 | Olive drab  •  textured HDPE','4C5539',.54,0,.38,1)
rib=mat('02 | Polished rib crests','596242',.49,0,.33,.85)
dark=mat('03 | Armoured edges','353B2D',.52,0,.4,.7)
black=mat('04 | Glass-filled nylon','212427',.45,0,.28,.8)
rubber=mat('05 | EPDM rubber','181B1D',.66,0,.24,.55)
gap=mat('06 | Recess','080B0C',.85)
panel=mat('07 | Gunmetal powder coat','303835',.47,.34,.28,.8)
metal=mat('08 | Black zinc','393E40',.37,.78,.12,.75)
steel=mat('09 | Brushed nickel','9A9D98',.33,.87,.13,.8)
worn=mat('10 | Worn phosphate','626961',.43,.68,.19,.95)
alloy=mat('11 | Dull aluminium','BABBB4',.41,.7,.15,.4)
ink=mat('12 | Warm screenprint','DBDCC7',.56,0,.12,.3)
paint=mat('13 | Sand stencil','C9C692',.62,0,.28,.25)
gold=mat('14 | Amber identification','E7A432',.42,.09,.13,.4)
red=mat('15 | Safety vermilion','B82916',.33,.17,.22,.85)
brass=mat('16 | Cadmium','92754A',.34,.74,.1,.4)
green=mat('17 | Ready lens','56EB73',.22,.12,0,0,1.9)
amber=mat('18 | Transmit lens','FE8410',.26,.15,0,0,1.7)
fault=mat('19 | Fault lens','771713',.2,.35)
glass=mat('20 | Smoked glass','101815',.28,.13)
lcd=mat('21 | Backlit segments','D7F68A',.29,0,0,0,.95)
scrape=mat('22 | Rubbed polymer','94906A',.62,0,.3,.2)
def obj(name,data,loc,r=Z):
    o=b.data.objects.new(name,data);C.objects.link(o);o.location=tr(loc);o.rotation_euler=rot(r);return o
def mesh(name,verts,faces,loc,m,r=Z,bev=0,seg=3):
    d=b.data.meshes.new(name);d.from_pydata([tr(v) for v in verts],[],faces);d.update()
    o=obj(name,d,loc,r);d.materials.append(m)
    if bev:
        for f in d.polygons:f.use_smooth=True
        q=o.modifiers.new('Tool radius','BEVEL');q.width=bev*.001;q.segments=seg;q.limit_method='ANGLE';q.angle_limit=.49
        q.harden_normals=True
        n=o.modifiers.new('Face normals','WEIGHTED_NORMAL');n.keep_sharp=True
    return o
def solid(name,loc,pts,h,m,bev=0,r=Z,seg=3):
    n=len(pts);verts=[(x,y,z) for z in (-h/2,h/2) for x,y in pts]
    faces=[tuple(reversed(range(n))),tuple(range(n,2*n))]+[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)]
    return mesh(name,verts,faces,loc,m,r,bev,seg)
def outline(w,d,cr,n=6):
    x=w/2;y=d/2
    if not cr:return [(-x,-y),(x,-y),(x,y),(-x,y)]
    return [(u*(x-cr)+cr*cos((j+i/n)*pi/2),v*(y-cr)+cr*sin((j+i/n)*pi/2)) for j,(u,v) in enumerate([(1,1),(-1,1),(-1,-1),(1,-1)]) for i in range(n+1)]
def box(name,loc,size,m,bev=0,r=Z,cr=0,seg=3):
    w,d,h=size
    return solid(name,loc,outline(w,d,cr),h,m,bev,r,seg)
def cyl(name,loc,radius,h,m,bev=0,r=Z,n=40,top=None):
    pts=[(radius*cos(2*pi*i/n),radius*sin(2*pi*i/n)) for i in range(n)]
    o=solid(name,loc,pts,h,m,bev,r,2)
    if top is not None:
        for v in list(o.data.vertices)[n:]:v.co.x*=top/radius;v.co.y*=top/radius
    if n>12:
        for i in range(2,n+2):o.data.polygons[i].use_smooth=True
    return o
def tube(name,coords,a,m,closed=False,smooth=False):
    d=b.data.curves.new(name,'CURVE');d.dimensions='3D';d.resolution_u=12;d.bevel_depth=a*.001;d.bevel_resolution=3;d.use_fill_caps=True
    sp=d.splines.new('BEZIER' if smooth else 'POLY')
    if smooth:
        sp.bezier_points.add(len(coords)-1)
        for q,p in zip(sp.bezier_points,coords):
            q.co=tr(p);q.handle_left_type='AUTO';q.handle_right_type='AUTO'
    else:
        sp.points.add(len(coords)-1)
        for q,p in zip(sp.points,coords):q.co=(*tr(p),1)
    sp.use_cyclic_u=closed
    d.materials.append(m)
    return obj(name,d,(0,0,0))
def ring(name,pt,a,w,m,r=Z,n=56):
    return tube(name,[offset(pt,r,(a*cos(2*pi*i/n),a*sin(2*pi*i/n),0)) for i in range(n)],w,m,True)
def screw(pt,r=Z,a=2.65,m=steel):
    cyl('Countersink',pt,a*1.23,.38,gap,.135,r,24)
    cyl('Socket screw',offset(pt,r,(0,0,.42)),a,.87,m,.29,r,24)
    cyl('Hex drive',offset(pt,r,(0,0,.87)),a*.48,.055,gap,0,r,6)
font={}
def txt(s,pt,size,m=ink,r=Z,f='ARIALNB',align='CENTER',stretch=1):
    if f not in font:font[f]=b.data.fonts.load('C:/Windows/Fonts/'+f+'.ttf')
    d=b.data.curves.new(s,'FONT');d.body=s;d.font=font[f]
    d.align_x=align;d.align_y='CENTER';d.size=.001*size;d.space_character=stretch;d.resolution_u=5
    o=obj(s,d,pt,r);d.materials.append(m)
    return o
def bar(pt,w,d,m,r=Z):return box('Screen print',pt,(w,d,.045),m,0,r)
def barcode(pt,w,h,r=Z):
    x=-w/2
    while x<w/2-.6:
        d=rng.choice([.2,.36,.38,.55,.72,1.12])
        bar(offset(pt,r,(x+d/2,0,.1)),d,h,gap,r)
        x+=d+rng.choice([.28,.45,.65])
def frame(name,loc,w,d,cr,t,h,m,r=Z,bev=.5):
    inner=outline(w-2*t,d-2*t,cr-t,10);outer=outline(w,d,cr,10);n=len(inner)
    verts=[(x,y,z) for z in [-h/2,h/2] for path in [outer,inner] for x,y in path]
    faces=[]
    for i in range(n):
        j=(i+1)%n
        for a,b1 in [(0,2),(2,3),(3,1),(1,0)]:faces.append((i+n*a,j+n*a,j+n*b1,i+n*b1))
    return mesh(name,verts,faces,loc,m,r,bev)



