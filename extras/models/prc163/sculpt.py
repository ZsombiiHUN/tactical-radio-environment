"""Moulded parts as solid volumes: every edge and fillet is rounded the way a mould makes it. Millimetres."""
import sys
from pathlib import Path
HERE=Path(__file__).resolve().parent
sys.path[:0]=[str(HERE)]
from common import *
import numpy as np, openvdb
BLANK='blank' in sys.argv;DRAFT='draft' in sys.argv
def ss(a,b_,x):t=np.clip((x-a)/(b_-a),0,1);return t*t*(3-2*t)
def rr(u,v,hu,hv,r):
    a=np.abs(u)-hu+r;c=np.abs(v)-hv+r;return np.hypot(np.maximum(a,0),np.maximum(c,0))+np.minimum(np.maximum(a,c),0)-r
def ext(d,w,h,e):
    """Extrude a 2D distance d to half height h, edge radius e."""
    a=d+e;c=np.abs(w)-h+e;return np.hypot(np.maximum(a,0),np.maximum(c,0))+np.minimum(np.maximum(a,c),0)-e
def smin(a,c,k):h=np.clip(.5+.5*(c-a)/k,0,1);return c+(a-c)*h-k*h*(1-h)
def add(a,c,k=.8):return smin(a,c,k)
def sub(a,c,k=.8):return -smin(-a,c,k)
def volume(name,lo,hi,res,fn,m,at=None):
    if DRAFT:res*=1.6
    n=[int((h-l)/res)+3 for l,h in zip(lo,hi)];X,Y,Z_=np.ogrid[tuple(slice(0,k) for k in n)]
    X,Y,Z_=[(q*res+l-res).astype(np.float32) for q,l in zip((X,Y,Z_),lo)]
    d=np.clip(np.broadcast_to(fn(X,Y,Z_),n),-3*res,3*res).astype(np.float32)
    g=openvdb.FloatGrid(3*res);g.copyFromArray(d);p,_,q=g.convertToPolygons(0.0,0.0) if hasattr(g,'convertToPolygons') else (*g.convertToQuads(0.0),None)
    tri=_;p=p*res+np.array(lo)-res
    me=b.data.meshes.new(name);f=[tuple(x) for x in q]+([tuple(x) for x in tri] if tri is not None else []);me.from_pydata((p*.001).tolist(),[],f);me.update()
    a=p[np.asarray(q)[:,0]];c=p[np.asarray(q)[:,1]];e=p[np.asarray(q)[:,2]]
    if np.einsum('ij,ij->i',a-p.mean(0),np.cross(c-a,e-a)).sum()<0:me.flip_normals()
    me.polygons.foreach_set('use_smooth',[True]*len(me.polygons));me.materials.append(m)
    o=obj(name,me,at or (0,0,0));print('CHECK volume',name,len(me.polygons),'faces');return o
def copy(o,name,loc,r=Z):return obj(name,o.data,loc,r)
# ---- materials: dark, flat, worn by handling rather than chipped. Colours follow the PRC-152 panel art
def moulded(name,c,rough=.62,grain=1,brown=1,scratch=1,ao=.0045):
    g=G(name,c,rough);p=g.p
    k=g.mix(g.map(g.noise(16,5),.3,.7),shade(c,.86),shade(c,1.1))
    k=g.mix(g.mul(g.map(g.noise(30,8,rough=.72),.47,.66),.62*brown),k,col('43371F'))
    k=g.mix(g.mul(g.map(g.noise(1,7,(55,55,20),(0,0,12),.7),.53,.7),.4*brown),k,shade(c,1.32,.3))
    k=g.mix(g.mul(g.map(g.noise(430,5,rough=.7),.63,.72),g.map(g.noise(26,4),.46,.62),.5*brown),k,col('1F1A10'))
    k=g.mix(g.mul(g.map(g.noise(820,3),.36,.66),.3),k,shade(c,.72))
    reg=g.map(g.noise(42,3),.44,.62);ln=None
    for s_,t_,w_ in (((18,900,18),(0,0,24),.655),((950,14,950),(14,31,0),.665),((700,700,12),(20,-35,0),.67)):
        q=g.map(g.noise(1,2,s_,t_),w_,w_+.03);ln=q if ln is None else g.op('MAXIMUM',ln,q)
    k=g.mix(g.mul(ln,reg,.5*scratch),k,shade(c,2.1,.25))
    e=g.edge(.0011);k=g.mix(g.mul(e,g.map(g.noise(120,5),.3,.7),.7),k,shade(c,1.65,.25))
    gr=g.mul(g.map(g.ao(ao),.88,.35),g.map(g.noise(70,6),.2,.6));k=g.mix(g.mul(gr,.78),k,col('17140E'))
    dust=g.mul(g.map(g.ao(ao*.6),.8,.5),g.map(g.noise(260,6,rough=.7),.45,.68));k=g.mix(g.mul(dust,.3*brown),k,col('7A6C50'))
    nick=g.mul(g.map(g.noise(360,4,rough=.6),.705,.725),g.map(g.noise(33,3),.5,.62));k=g.mix(g.mul(nick,.55*scratch),k,shade(c,2.3,.4))
    g.ln(k,p.inputs['Base Color'])
    r=g.map(g.noise(60,6),.3,.7,rough*.9,min(1,rough*1.14));r=g.op('SUBTRACT',r,g.mul(e,.13));g.ln(r,p.inputs['Roughness']);p.inputs['Specular IOR Level'].default_value=.42
    h=g.op('ADD',g.mul(g.noise(2300,2),.8*grain),g.mul(g.noise(640,3),.5*grain));h=g.op('SUBTRACT',h,g.mul(ln,reg,.5*scratch))
    bp=g.nd('Bump');bp.inputs['Strength'].default_value=.6;bp.inputs['Distance'].default_value=.00012;g.ln(h,bp.inputs['Height']);g.ln(bp.outputs[0],p.inputs['Normal']);return g.m
def ink(name,c,loss):
    g=G(name,c,.7);k=g.mix(g.map(g.noise(500,5),.35,.7),col(c),shade(c,.68));g.ln(k,g.p.inputs['Base Color'])
    t_=g.nd('BsdfTransparent');mx=g.nd('MixShader');a=g.op('MAXIMUM',g.map(g.noise(1500,6,rough=.75),.66-.16*loss,.74-.1*loss),g.mul(g.map(g.noise(1,2,(18,1300,20),(0,0,35)),.64,.67),.8))
    g.ln(a,mx.inputs[0]);g.ln(g.p.outputs[0],mx.inputs[1]);g.ln(t_.outputs[0],mx.inputs[2]);g.ln(mx.outputs[0],g.t.nodes['Material Output'].inputs[0]);return g.m
def woven():
    g=G('M05 | Speaker cloth','20201F',.85);P_=.00062;q=g.nd('SeparateXYZ');g.ln(g.P,q.inputs[0])
    fr=lambda v,o=0:g.op('FRACT',g.op('ADD',g.op('DIVIDE',v,P_),500+o),0)
    w=lambda v:g.op('ABSOLUTE',g.op('SUBTRACT',fr(v),.5),0)
    a,c=w(q.outputs['X']),w(q.outputs['Z']);h=g.op('MAXIMUM',a,c);g.ln(g.mix(g.map(h,.15,.45),col('0B0B0B'),col('3A3936')),g.p.inputs['Base Color'])
    bp=g.nd('Bump');bp.inputs['Strength'].default_value=1;bp.inputs['Distance'].default_value=.0002;g.ln(h,bp.inputs['Height']);g.ln(bp.outputs[0],g.p.inputs['Normal']);return g.m
OD='3F4133'
case=moulded('M01 | Moulded case',OD);pit=moulded('M02 | Keypad floor','32322A',.7,brown=1.3)
keym=moulded('M03 | Silicone keys','3E3D3A',.66,.7,.7,.5,.003);rub=moulded('M04 | Black rubber','242423',.72,.8,.6,.5)
cloth=woven();knobm=moulded('M06 | Knob','232322',.55,.5,.5,.8)
legend=ink('M07 | Printed legend','9A9B82',.2);faint=ink('M08 | Worn lettering','A09F95',.8);redink=ink('M09 | Faded red legend','A8503C',.2)
plated=metalwork('M10 | Dull plating','8D8878',.42,1);screwm=metalwork('M11 | Dark screws','5F5D57',.42,1)
def glass():
    m=mat('M12 | LCD window','5E6455',.3);t=m.node_tree;p=t.nodes['Principled BSDF'];g=G.__new__(G);g.m=m;g.t=t;g.p=p;g.geo=g.nd('NewGeometry');g.P=g.geo.outputs['Position']
    c='5E6455';k=g.mix(g.map(g.noise(70,5),.3,.7),shade(c,.93),shade(c,1.05));k=g.mix(g.mul(g.map(g.noise(1500,4,rough=.8),.66,.74),.35),k,col('A3A692'));k=g.mix(g.mul(g.map(g.noise(1,2,(25,1000,22),(0,0,52)),.69,.71),.35),k,col('9A9E88'))
    g.ln(k,p.inputs['Base Color']);p.inputs['Coat Weight'].default_value=.7;p.inputs['Coat Roughness'].default_value=.14;return m
win=glass();seg=mat('M13 | LCD segments','1C2018',.6)
def cordm():
    g=G('M14 | Cord','3D3A2B',.9);a=g.nd('TexChecker');a.inputs['Scale'].default_value=1600;g.ln(g.P,a.inputs['Vector']);g.ln(g.mix(a.outputs[1],col('2A281E'),col('4B4735')),g.p.inputs['Base Color'])
    bp=g.nd('Bump');bp.inputs['Strength'].default_value=.8;bp.inputs['Distance'].default_value=.0003;g.ln(a.outputs[1],bp.inputs['Height']);g.ln(bp.outputs[0],g.p.inputs['Normal']);return g.m
cord=cordm()
# ---- dot-matrix readout
GL={'0':'0E11131519110E','1':'040C040404040E','2':'0E11010204081F','3':'1F02040201110E','4':'02060A121F0202','5':'1F101E0101110E','6':'0608101E11110E','7':'1F010204080808','8':'0E11110E11110E','9':'0E11110F01020C',
'A':'0E11111F111111','B':'1E11111E11111E','C':'0E11101010110E','D':'1C12111111121C','E':'1F10101E10101F','G':'0E11101711110F','H':'1111111F111111','I':'0E04040404040E','K':'11121418141211','L':'1010101010101F','M':'111B1515111111','N':'11191513111111','O':'0E11111111110E','P':'1E11111E101010','R':'1E11111E141211','S':'0F10100E01011E','T':'1F040404040404','U':'1111111111110E','V':'11111111110A04','Y':'11110A04040404','Z':'1F01020408101F',
'-':'0000001F000000','.':'00000000000C0C',' ':'00000000000000','z':'00001F0204081F','d':'01010D1311110F','m':'00001A15151111',':':'000C0C000C0C00'}
def dots(t,x,y,z,px,al='L'):
    w=(len(t)*6-1)*px;x0=x-(0 if al=='L' else w if al=='R' else w/2);v=[];f=[]
    for i,c in enumerate(t):
        for r in range(7):
            b_=int(GL[c][2*r:2*r+2],16)
            for k in range(5):
                if b_&(16>>k):
                    X=x0+(i*6+k)*px;Z1=z+(3-r)*px;h=px*.45;n=len(v);v+=[(X-h+px/2,y,Z1-h),(X+h+px/2,y,Z1-h),(X+h+px/2,y,Z1+h),(X-h+px/2,y,Z1+h)];f.append((n,n+1,n+2,n+3))
    return mesh('LCD '+t,v,f,(0,0,0),seg)
# ---- shared fittings
_key={}
def key(x,y,z,w,h,label=None,size=2.5,m=None,ik=None):
    """Silicone key with a printed outline, as on the 152. y is the keypad floor."""
    if (w,h) not in _key:
        _key[w,h]=volume('Key',(-w/2-.5,-3.2,-h/2-.5),(w/2+.5,.5,h/2+.5),.13,lambda X,Y,Z_:np.maximum(ext(rr(X,Z_,w/2,h/2,2.1),Y,2.3,.75),Y-.3),m or keym);o=_key[w,h]
        o.location=tr((x,y,z))
    else:copy(_key[w,h],'Key',(x,y,z))
    frame('Key outline',(x,y-2.31,z),w-1.1,h-1.1,1.6,.2,.02,ik or legend,F,0)
    for t,dx,dz,s in (label if isinstance(label,list) else [(label,0,0,size)]):txt(t,(x+dx,y-2.33,z+dz),s,ik or legend,F,'arial' if s<2.3 else 'ARIALN',stretch=1.06)
def capped(x,y,top,side=-1):
    """Audio connector under a tethered rubber cap."""
    cyl('Connector flange',(x,y,top+.6),9.3,1.6,case,.4,Z,64);cyl('Connector shell',(x,y,top+4),8.1,6,plated,.3,Z,64)
    for z in (2.6,3.9,5.2):ring('Shell ring',(x,y,top+z),8.1,.22,plated,Z,64)
    def f(X,Y,Z_):
        r=np.hypot(X,Y);d=ext(r-8.9,Z_-5.6,5.6,1.3);d=add(d,ext(rr(X-side*9,Y,8,3.6,3.4),Z_-7.4,1.8,.9),2);d=sub(d,ext(np.hypot(X-side*14,Y)-1.5,Z_-7.4,5,.1),.5);return sub(d,ext(r-7.2,Z_-11.6,.6,.3),.5)
    volume('Rubber cap',(-19,-10,-.5),(19,10,12),.22,f,rub,(x,y,top+5.6));return (x+side*14,y,top+13)
def knob(x,y,top,marks,turn=0,r=8.2,h=15):
    def f(X,Y,Z_):
        R_=np.hypot(X,Y);a=np.arctan2(Y,X);rad_=r-1.5*ss(h*.38,h,Z_)-.0*a
        d=ext(R_-rad_,Z_-h/2,h/2,1);fl=np.cos(a*12);d=sub(d,np.maximum(np.maximum(-(R_-(rad_-.1)+.55),-.5*fl+.15)-.0,h*.40-Z_),.45);return sub(d,ext(np.abs(Z_-h*.37),R_-r,.28,.05),.3)
    cyl('Knob seat',(x,y,top+.5),r+1.5,1.2,case,.3,Z,64);volume('Knob',(-r-1,-r-1,-.5),(r+1,r+1,h+.6),.16,f,knobm,(x,y,top+1))
    for t,a in marks:
        q=rad(a+turn-90);txt(t,(x+(r+.04)*cos(q),y+(r+.04)*sin(q),top+1+h*.19),3,legend,(90,0,a+turn),'arialbd')
def tnc(x,y,top):
    cyl('TNC flange',(x,y,top+.7),7.6,1.5,plated,.3,Z,64);spin(cyl('TNC nut',(x,y,top+2.2),6.6,1.8,plated,.3,Z,6),17);cyl('TNC barrel',(x,y,top+6),4.7,7,plated,.3,Z,48)
    for k in range(7):ring('TNC thread',(x,y,top+4+k*.85),4.7,.24,plated,Z,48)
def whip(x,y,z,L_,r0=7.4,r1=3.9,lean=0):
    """Short flexible antenna with a moulded boot, same kind as on the 152."""
    def f(X,Y,Z_):
        t=Z_/L_;r=r1+(r0-r1)*(1-ss(.08,.52,t));d=ext(np.hypot(X-lean*t*t,Y)-r,Z_-L_/2,L_/2,2.2);a=np.arctan2(Y,X);d=sub(d,np.maximum(np.maximum(-(np.hypot(X,Y)-r0+.5),.1-.5*np.cos(a*14)),np.abs(Z_-7)-4.6),.5);return sub(d,np.maximum(np.abs(Z_-L_*.9)-.25,-(np.hypot(X-lean*t*t,Y)-r+.35)),.3)
    return volume('Antenna',(-r0-2,-r0-2,-.5),(r0+2+abs(lean),r0+2,L_+.6),.22,f,rub,(x,y,z))
def side_plate(x,y,z,s):
    """Accessory contacts behind a screwed plate."""
    r=R if s>0 else L
    box('Side plate',(x,y,z),(13.5,40,1.2),case,.35,r,1.4)
    for u in (-17,17):
        cyl('Side screw',(x+s*.75,y,z+u),1.9,.7,screwm,.25,r,28);q=rng.uniform(0,90)
        for a in (0,90):spin(box('Cross',(x+s*1.12,y,z+u),(2,.45,.05),gap,0,r),q+a)
    for u in (-8,8):
        box('Contact block',(x+s*.6,y,z+u),(8.6,8.6,.8),rub,.25,r,1)
        for i in range(4):
            for j in range(4):cyl('Contact',(x+s*1.02,y-3+2*i,z+u-3+2*j),.55,.3,brass,.08,r,14)
    cyl('Guide',(x+s*.7,y,z),1.7,.6,plated,.15,r,28)
def cordrun(name,pts,a=1.1):return tube(name,pts,a,cord,smooth=True)
