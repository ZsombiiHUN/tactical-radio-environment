"""DF-2 homing receiver, gun style, Rev B. Cast receiver with a pistol grip, a radome boom with two crossed loops, and a hinged display.
Loop A lies in the aiming plane and is strongest straight ahead; loop B faces forward and goes quiet straight ahead (trigger held).
The operator looks along +y. The boom lies at z = TZ, the grip hangs below the body as on a pistol. Millimetres."""
import sculpt
from sculpt import *
GL.update({'F':'1F10101E101010','/':'01010204081010','+':'0004041F040400','X':'11110A040A1111'})
TZ=20;PX=58/128;PIV=(0,-47,36);HS=.9;TILT=-12;YC=235;HL=78;HX=74
# ---------------------------------------------------------------- materials
def chipped(m,c,wear=.5,primer='77704E',metal='9F9D93'):
    """Paint over cast aluminium: rubbed edges show primer first and then metal, dust settles on top."""
    g=G.__new__(G);g.m=m;g.t=m.node_tree;g.p=g.t.nodes['Principled BSDF'];g.geo=g.nd('NewGeometry');g.P=g.geo.outputs['Position'];q=g.nd('SeparateXYZ');g.ln(g.geo.outputs['Normal'],q.inputs[0])
    k=g.p.inputs['Base Color'].links[0].from_socket;r=g.p.inputs['Roughness'].links[0].from_socket
    k=g.mix(g.mul(g.map(q.outputs['Z'],.35,1),.3),k,shade(c,1.5,.35))
    dust=g.mul(g.map(q.outputs['Z'],.5,.95),g.map(g.noise(24,8,rough=.72),.42,.68),g.map(g.noise(300,7,rough=.75),.36,.62),.5);k=g.mix(dust,k,col('8D7F62'))
    e=g.mul(g.edge(.0008),g.map(g.ao(.004),.62,.86));s=g.op('ADD',g.mul(e,.6),g.mul(g.noise(95,9,rough=.66),.9));T=1.155-.16*wear
    k=g.mix(g.mul(g.map(s,T-.075,T-.02),.8),k,col(primer));bare=g.map(s,T,T+.02);k=g.mix(bare,k,col(metal))
    g.ln(k,g.p.inputs['Base Color']);g.ln(g.mul(bare,.9),g.p.inputs['Metallic']);g.ln(g.op('SUBTRACT',g.op('ADD',r,g.mul(dust,.25)),g.mul(bare,.27)),g.p.inputs['Roughness']);return m
OD='3C402F'
case=chipped(moulded('P01 | CARC green casting',OD,.64,1.1,1.1,1.5,.008),OD,.95);batt=moulded('P02 | CARC green battery','3A3F2F',.68,1.1,1.3,1.8,.008)
radome=chipped(moulded('P03 | Radome, green laminate','44472F',.58,.7,1.1,1.5,.007),'44472F',.45,'6F6C4B','86805F');pad=moulded('P04 | Keypad plate','222223',.62,.8,.5,.5);keym=moulded('P05 | Keys','2C2C2D',.6,.6,.35,.4,.002)
blk_=chipped(moulded('P06 | Black anodised','18191A',.5,.5,.5,1,.005),'18191A',.6,'3B3B3C','8E8D87');coat=moulded('P07 | Coated loop','161717',.55,.7,.7,.9);grp=moulded('P08 | Grip rubber','1B1B1A',.78,1.3,1,.4,.005)
def printed(name,c):
    g=G(name,c,.7);g.ln(g.mix(g.map(g.noise(500,5),.35,.7),col(c),shade(c,.74)),g.p.inputs['Base Color']);t_=g.nd('BsdfTransparent');mx=g.nd('MixShader')
    g.ln(g.mul(g.map(g.noise(1500,6,rough=.75),.6,.74),.75),mx.inputs[0]);g.ln(g.p.outputs[0],mx.inputs[1]);g.ln(t_.outputs[0],mx.inputs[2]);g.ln(mx.outputs[0],g.t.nodes['Material Output'].inputs[0]);return g.m
whitep=printed('P09 | White print','B9B9AE');yellow=printed('P10 | Yellow print','B08A22');foil=moulded('P11 | Foil label','29292A',.45,.3,.4,1)
silver=metalwork('P12 | Nickel','827F75',.4,1.1);socket=metalwork('P13 | Black oxide screws','3A3936',.42,.8);goldp=metalwork('P14 | Gold pins','A98B4A',.3,.5);steel_=metalwork('P15 | Stainless','98968D',.3,.9)
seal=moulded('P16 | Torque seal','8E4A26',.5,.2,.4,.4)
def bezel():
    g=G('P17 | Window glass','0B0E14',.16);k=g.mix(g.map(g.noise(60,5),.4,.7),col('0A0D13'),col('12161D'));k=g.mix(g.mul(g.map(g.noise(900,5,rough=.75),.62,.72),.25),k,col('5A574E'))
    g.ln(k,g.p.inputs['Base Color']);g.ln(g.map(g.noise(45,6),.3,.7,.12,.34),g.p.inputs['Roughness']);return g.m
def lcdm():
    m=mat('P18 | LCD','5A5F55' if BLANK else '7F866F',.45);g=G.__new__(G);g.m=m;g.t=m.node_tree;g.p=g.t.nodes['Principled BSDF'];g.geo=g.nd('NewGeometry');g.P=g.geo.outputs['Position']
    g.ln(g.mix(g.map(g.noise(38,4),.3,.7),shade('8A907F',.93),shade('8A907F',1.05)),g.p.inputs['Base Color'])
    if not BLANK:g.p.inputs['Emission Color'].default_value=col('A0A888');g.p.inputs['Emission Strength'].default_value=.1
    g.p.inputs['Coat Weight'].default_value=.6;g.p.inputs['Coat Roughness'].default_value=.12;return m
bez=bezel();lcd_=lcdm();lampg=mat('P19 | Battery lamp','1D3A20' if BLANK else '2C8A3C',.25)
# ---------------------------------------------------------------- shared shapes and fittings
def rx(Y,Z_,a,y0,z0):c,s=cos(rad(a)),sin(rad(a));return (Y-y0)*c-(Z_-z0)*s,(Y-y0)*s+(Z_-z0)*c
def octa(u,v,w,h,r,ch):return np.maximum(rr(u,v,w,h,r),(np.abs(u)+np.abs(v))*.7071-((w+h)*.7071-ch))
def hexs(pt,r,a=2.4,m=None,paint_=False):
    """Socket head screw on a washer, some with a stripe of torque seal."""
    cyl('Washer',offset(pt,r,(0,0,.15)),a*1.5,.5,socket,.12,r,28);cyl('Screw head',offset(pt,r,(0,0,.95)),a,1.5,m or socket,.32,r,32);t=rng.uniform(0,60)
    spin(cyl('Hex recess',offset(pt,r,(0,0,1.71)),a*.54,.04,gap,0,r,6),t)
    if paint_:spin(box('Torque seal',offset(pt,r,(0,0,.9)),(a*2.5,a*.38,1.62),seal,.2,r),t+20)
def matrix_code(pt,r,s=8,n=14):
    """Square part code as on real gear; the pattern is random and holds nothing."""
    v=[];f=[];q=s/n
    for i in range(n):
        for j in range(n):
            if i==0 or j==0 or (i==n-1 and j%2==0) or (j==n-1 and i%2==0) or (i<n-1 and j<n-1 and rng.random()<.48):x,y=-s/2+i*q,-s/2+j*q;k=len(v);v+=[(x,y,0),(x+q,y,0),(x+q,y+q,0),(x,y+q,0)];f.append((k,k+1,k+2,k+3))
    return mesh('Part code',v,f,pt,whitep,r)
def lines(rows,x,y0,r,al='LEFT',f='ARIALN'):
    for t,z,s_ in rows:txt(t,(x,y0,z),s_,whitep,r,f,al,1.05)
# ---------------------------------------------------------------- receiver body, y -40 to 112
def sec(X,Z_):
    a=np.abs(X);v=Z_-17;d=rr(X,v,24,25,3.2);return np.maximum(np.maximum(d,a*.7071+v*.7071-27.6),a*.7071-v*.7071-30.6)
def body(X,Y,Z_):
    s2=sec(X,Z_);d=ext(s2,Y-36,76,1.6)
    for y in(-31.5,101.5):d=sub(d,np.maximum(np.abs(Y-y)-.45,-(s2+1.1)),.35)                               # bulkhead joints
    d=sub(d,ext(rr(Y-39,Z_-15,60,14.5,3),np.abs(X)-24,1.1,.4),.7)                                          # both sides sunk, parts are bolted into them
    d=sub(d,ext(rr(X,Y-66,15.4,33,3),Z_-42,4.6,.5),.7)                                                    # heat sink
    for k in range(6):d=add(d,ext(rr(X-(k-2.5)*5.3,Y-66,1.05,31.5,1),Z_-39.4,2.8,.6),.5)
    d=add(d,ext(np.hypot(X,Y-15)-11,Z_-42.2,1.9,.7),1.4)                                                   # seat of the cable plug
    for k in range(5):d=sub(d,ext(rr(rx(Y+9,Z_-15,0,0,0)[0]-(k-2)*4.6-(Z_-15)*.3,Z_-15,1.15,9.6,1.1),X-23,5,.3),.45)   # speaker slots, right side
    g_,h_=rx(Y,Z_,14,-14,-10);d=add(d,ext(rr(X,g_+1,14.8,20,9),h_+.5,8,3),5)                                # shoulder of the grip
    c=np.clip(((Y+47)*13+(Z_-36)*-8)/(13*13+8*8),0,1);d=add(d,ext(np.hypot(Y+47-13*c,Z_-36+8*c)-7.6,np.abs(X)-17.6,2.7,.9),1.2)   # hinge lugs
    d=sub(d,ext(rr(X,Z_-10,16.5,11,2),Y+40,.8,.3),.5)                                                     # rear label seat
    return d
group('01   /   Receiver');volume('Case',(-26,-57,-21),(26,113.5,46),.3,body,case)
for y in(-36,106.5):
    for s in(-1,1):
        for z in(-1,31):hexs((s*23.8,y,z),R if s>0 else L,1.9,None,rng.random()<.3)
for s in(-1,1):
    for z in(-1,35):hexs((s*(18 if z<0 else 14.5),112,z),B,1.9)
# left: bolted cover with the data plate
def cover(X,Y,Z_):
    d=ext(octa(Y,Z_,46,13,2.5,2.5),X,1.9,.7);d=sub(d,ext(rr(Y-1,Z_,34,9.8,1),X+1.9,.5,.15),.25)
    for s in(-1,1):d=sub(d,ext(rr(Y-s*41.3,Z_,2.2,5,2),X+1.9,.9,.3),.4)
    return d
volume('Left cover',(-2.4,-47,-14),(2.4,47,14),.24,cover,case,(-23.9,51,15))
box('Data plate',(-25.45,52,15),(67,19,.16),foil,0,L,.8);xl=-25.56
lines((('RECEIVER, DIRECTION FINDER   DF-2',21.4,2.7),('121.5 / 243.0 MHZ      6-28 VDC  0.4 A',17.2,2),('P/N TRE-5826-DF2      SER NO. 000417',13.7,2),('TRE DYNAMICS',8.3,2.6)),xl,83,L);matrix_code((xl,26.5,15),L,13,16)
for y in(5.9,96.1):
    for z in(4.6,25.4):hexs((-25.7,y,z),L,1.7,None,y<10 and z>20)
hx,hz=-10,15                                                                                          # maker's mark, left rear
tube('Maker mark',[(-23.0,hx+4.6*cos(rad(a)),hz+4.6*sin(rad(a))) for a in range(30,390,60)],.28,whitep,True)
for d_ in(-1.7,.5):tube('Maker mark',[(-23.0,hx-2.2,hz+d_-.6),(-23.0,hx,hz+d_+.95),(-23.0,hx+2.2,hz+d_-.6)],.3,whitep)
# right: connectors, vent
def plugseat(X,Y,Z_):
    d=ext(octa(Y,Z_,39,12.6,2.5,2.5),X,1.6,.6)
    for y,r_ in((-24,9.6),(1,9.6)):d=sub(d,ext(np.hypot(Y-y,Z_-1.3)-r_,X-1.6,.5,.15),.25)
    return d
volume('Connector plate',(-2.1,-40,-13.5),(2.1,40,13.5),.24,plugseat,blk_,(23.9,59,15));xr=25.53
def cap_(y,name,r=8.4):
    """Screw cap with a knurled rim on its lanyard."""
    def f(X,Y,Z_):
        q=np.hypot(X,Y);a=np.arctan2(Y,X);d=ext(q-r,Z_-5.5,5.5,1.1);d=sub(d,np.maximum(np.maximum(-(q-r+.55),.1-np.cos(a*26)),np.abs(Z_-4.6)-3.2),.3);d=sub(d,ext(q-r*.62,Z_-11,.7,.2),.35);return add(d,ext(rr(X,Y,r*.62,1,.9),Z_-10.6,.7,.3),.3)
    cyl('Socket flange',(26.3,y,16.3),r+.9,1.5,silver,.3,R,64);volume(name,(-r-1,-r-1,-.5),(r+1,r+1,12),.2,f,blk_,(27,y,16.3)).rotation_euler=rot(R)
    tube('Cap lanyard',[(36.5,y,16.3),(38.4,y-3,11),(35,y-7,4.6),(28,y-10.5,5.2),(25.9,y-11.4,6.2)],.62,cord,smooth=True);ring('Lanyard eye',(37.9,y,16.3),1.5,.4,steel_,(0,0,0),24);hexs((25.5,y-11.6,6.3),R,1.2)
cap_(35,'Phones cap');cap_(60,'Antenna cap')
for y,t in((35,'PHONES'),(60,'EXT ANT')):txt(t,(xr,y,4.9),2.3,whitep,R,'arialbd')
cyl('Vent body',(26.6,82,18),5.2,2.2,silver,.4,R,48);spin(cyl('Vent nut',(28.1,82,18),3.7,1.6,silver,.3,R,6),11);cyl('Vent hole',(28.95,82,18),1.2,.05,gap,0,R,20);txt('VENT',(xr,82,9.6),2,whitep,R,'arialbd')
for y in(23.4,94.6):
    for z in(4.8,25.2):
        if y>60 or z>20:hexs((25.5,y,z),R,1.7)
box('Speaker cloth',(20.6,-9,15),(26,21,.3),cloth,0,R)
# rear plate under the display
box('Rear label',(0,-39.35,10),(32,21,.16),foil,0,F,.8);lines((('HOLD AT EYE LEVEL, ARM OUT',17.3,1.75),('1  TURN FOR THE HIGHEST NUMBER',13.6,1.6),('2  HOLD TRIGGER, TURN TO THE',10.6,1.6),('    LOWEST NUMBER: BEARING',8.1,1.6),('3  TOO STRONG: ATT DB',5.1,1.6)),-14.8,-39.45,F)
for s in(-1,1):hexs((s*19.6,-40,0),F,1.8)
# ---------------------------------------------------------------- grip, trigger, battery
group('02   /   Grip')
def grip(X,Y,Z_):
    u,t_=rx(Y,Z_,14,-14,-10);t_=-t_;en=ss(20,30,t_)*ss(97,88,t_);fr=17+1.4*np.cos((t_-34)/19*2*pi)*en;bk=17.5-2.6*np.sin(np.clip((t_-8)/60,0,1)*pi)+2.2*ss(80,102,t_)+6*ss(12,-4,t_)**2
    hx_=14.2+1.5*np.sin(np.clip((t_-10)/90,0,1)*pi);d=ext(rr(X,u-(fr-bk)/2,hx_,(fr+bk)/2,10.5),t_-50,52,2)
    P_=2.9;a=(u+t_*.62)/P_;c=(u-t_*.62)/P_;w=np.maximum(np.abs(a-np.round(a)),0);q=np.maximum(np.abs(c-np.round(c)),0);pn=rr(u+1,t_-55,11,30,5)
    m=ss(.2,-.5,pn)*ss(8,10,np.abs(X));d=d+m*(.1+.75*(1-2*np.minimum(w,q))**2.2)                            # cut checkering on both panels
    d=sub(d,np.maximum(np.abs(pn-1.1)-.4,-(np.abs(X)-hx_+.9)),.35)
    d=d+.38*(.5+.5*np.cos(t_*2*pi/3))*ss(-9,-13,u-(fr-bk)/2+1)*ss(16,24,t_)*ss(94,86,t_)                       # ribs down the back
    return sub(d,np.maximum(np.maximum(np.abs(np.abs(X)-.0)-.25,-d-.5),t_-90),.3)
volume('Grip',(-18,-66,-119),(18,22,0),.27,grip,grp)
GM=Matrix.Translation(tr((0,-14,-10)))@Matrix.Rotation(rad(-14),4,'X')                                    # local frame of the grip: z up along it
def gripfit():
    volume('Grip plate',(-17,-24,-6),(17,24,3),.25,lambda X,Y,Z_:sub(ext(rr(X,Y+1.2,15.9,19.3,10),Z_+1.2,3.1,1.2),ext(rr(X,Y+1.2,20,1,.9),Z_+4.3,.9,.3),.4),blk_,(0,0,-102.5))
    cyl('Lanyard post',(0,-15,-107.3),2.6,3,blk_,.4,Z,24);ring('Lanyard ring',(0,-15,-111.6),4.6,.85,steel_,(90,0,20),36);hexs((0,8,-106.7),(180,0,0),2.2)
    for s in(-1,1):cyl('Grip medallion',(s*15.5,-1,-28),4.2,.9,blk_,.25,R if s>0 else L,40);spin(box('Screw slot',(s*16,-1,-28),(5.6,.9,.06),gap,0,R if s>0 else L),rng.uniform(0,90))
moved(gripfit,GM)
def guard(X,Y,Z_):
    o=octa(Y-22.5,Z_+23.5,30.5,19.5,7,3.5);d=ext(np.maximum(np.abs(o+1.7)-1.9,Z_+5),X,5.8-1.2*ss(-34,-43,Z_),1.1)
    for k in range(7):d=sub(d,np.maximum(np.maximum(np.abs(Y-43.5-k*0)-.0-20,np.abs(Y-28-k*3)-.55),Z_+42.9),.3)
    return d
volume('Trigger guard',(-7,-10,-45),(7,55,-3),.25,guard,case)
def trig(X,Y,Z_):
    c=np.hypot(Y-31,Z_+20);d=ext(np.maximum(np.abs(c-18)-2.5,np.maximum(Y-22,np.abs(Z_+20)-15.5)),X,4,1.3);s_=(Z_+50)%2.5-1.25;return sub(d,np.maximum(np.maximum(np.abs(s_)-.4,c-16.1),np.abs(Z_+21)-10),.3)
volume('Trigger',(-5.5,7,-38),(5.5,25,-3),.18,trig,blk_);cyl('Trigger pin',(0,12,-4.6),1.7,31,steel_,.3,R,24)
group('03   /   Battery')
def cell(X,Y,Z_):
    s2=octa(Y,Z_,29,18.6,3,4.5);s2=np.maximum(s2,(Y-Z_)*.7071-26.5);d=ext(s2,X,19.4,2.6)
    d=sub(d,ext(octa(Y+1,Z_-1,21.5,11.5,2,2.5),np.abs(X)-19.4,1.1,.5),.9)
    for k in range(5):d=add(d,ext(rr(Y-15.4,Z_-7.5+k*3.4,3.6,.75,.7),np.abs(X)-18.4,1,.4),.5)
    d=sub(d,np.maximum(np.abs(Z_-14.4)-.35,-(ext(s2,X,19.4,2.6)+.8)),.3)
    for k in range(6):d=sub(d,ext(rr(Y+18-k*6,X,1,12,1),Z_+18.6,1.1,.3),.5)
    d=sub(d,ext(rr(X,Z_-12,9.4,7.6,1.4),Y-28,4,.5),.6);return d
volume('Battery',(-20.5,-30.5,-20),(20.5,30.5,19.6),.28,cell,batt,(0,82.6,-28))
volume('Battery latch',(-9,-4,-8),(9,3,8),.2,lambda X,Y,Z_:add(ext(rr(X,Z_,7.8,6,1.4),Y+1,1.5,.5),sub(ext(rr(X,Z_+4,7.8,2,1),Y-.6,1.7,.5),np.maximum(np.abs((X+30)%2.4-1.2)-.35,1.9-Y),.25),.6),blk_,(0,109.6,-16))
for s in(-1,1):
    r_=R if s>0 else L;box('Battery label',(s*18.42,78.5,-27.2),(27,17,.16),foil,0,r_,.8);x=s*18.53;y=78.5-s*12
    lines((('BATTERY, LITHIUM-ION',-21.6,2),('10.8 V    5.2 AH    56 WH',-25.1,1.75),('DO NOT BURN OR CRUSH',-28.3,1.6),('11/26     TRE DYNAMICS',-32.6,1.6)),x,y,r_)
    box('Warning stripe',(x,78.5,-34.9),(25,.7,.02),yellow,0,r_)
# ---------------------------------------------------------------- collar, boom
group('04   /   Boom')
def along(name,rad_,y0,y1,m,res=.3,gr=None):
    def f(X,Y,Z_):
        q=np.hypot(X,Z_);a=np.arctan2(Z_,X);d=ext(q-rad_,Y-(y0+y1)/2,(y1-y0)/2,.9);return gr(d,q,a,Y) if gr else d
    return volume(name,(-rad_-1,y0-.6,-rad_-1),(rad_+1,y1+.6,rad_+1),res,f,m,(0,0,TZ))
along('Boom flange',21.4,111.6,115.2,silver);along('Seal',19.4,115,117,rub)
def lobes(d,q,a,Y):
    c=np.cos(a*8);d=sub(d,np.maximum(np.maximum(-(q-20.2),.62+c*-1),np.abs(Y-127)-8.6),.6)
    return sub(d,np.maximum(np.maximum(np.maximum(-(q-21.5),.2-np.cos(Y*2*pi/2.2)),c+.1),np.abs(Y-127)-7.2),.3)
along('Lock collar',22,117,137.4,grp,.25,lobes);along('Lock ring',20.6,137.2,140.2,silver)
solid('Lock index',(0,114,TZ+21.45),[(-1.8,-1.3),(1.8,-1.3),(0,1.5)],.05,whitep);txt('LOCK',(10.5,106.5,41.4),2,whitep,(0,26,0),'arialbd')
def bsec(X,Z_,Y):k=ss(150,330,Y);return octa(X,Z_,13.2-1.4*k,16.4-1.8*k,3.5,4.6)
YA,YB=YC-76,YC+76
def boom(X,Y,Z_):
    s2=bsec(X,Z_,Y);d=ext(s2,Y-236,96,2);d=add(d,ext(np.hypot(X,Z_)-18.4,Y-144,6,1.6),5)
    for y in(YA,YB):d=add(d,ext(octa(X,Y-y,9.8,12.5,2,2.2),np.abs(Z_)-15.2,2.5,.8),1.2)                     # saddles of the loop
    for s in(-1,1):d=sub(d,ext(rr(Y-YC,Z_,46,7.6,1.6),np.abs(X)-12.6,.8,.3),.45)                           # label seats
    for k in range(3):d=add(d,ext(rr(Y-YC,X-(k-1)*5,52,.95,.9),np.abs(Z_)-15.6,1,.5),.5)                       # stiffening ribs
    return sub(d,np.maximum(np.abs(X)-.28,-(s2+.7)),.3)
volume('Boom',(-20,137,-20),(20,333.5,20),.3,boom,radome,(0,0,TZ))
def nose(X,Y,Z_):
    d=ext(octa(X,Z_,13.9,16.7,4,5),Y-337,11.5,5.5)
    for k in range(3):d=sub(d,np.maximum(np.abs(Y-329.5-k*3.6)-.7,-(octa(X,Z_,13.9,16.7,4,5)+.9)),.4)
    return d
volume('Nose bumper',(-15.5,324,-18),(15.5,350,18),.28,nose,grp,(0,0,TZ))
for s in(-1,1):
    r_=R if s>0 else L;x=s*11.98;box('Boom label',(x,YC,TZ),(89,13.4,.16),foil,0,r_,.8);x=s*12.08;q=YC-s*42
    lines((('ANTENNA, DIRECTION FINDING   AS-2',TZ+3.9,2.4),('100-250 MHZ    CROSSED LOOP, ACTIVE',TZ+.3,1.9),('CAUTION: DO NOT LIFT OR CARRY BY THE LOOPS',TZ-3.9,1.7)),x,q,r_);matrix_code((x,YC+s*36.5,TZ),r_,9.5)
    box('Caution stripe',(x,YC-s*7,TZ-5.9),(70,.6,.02),yellow,0,r_)
    for y in(YA-4,YB+1):
        for z in(-7,7):hexs((s*(12.9-.9*ss(150,330,y)),y,TZ+z),r_,1.6,None,y<200 and z>0)
# ---------------------------------------------------------------- crossed loops
group('05   /   Loops')
def rect(hu,hv,rc,n=9):
    p=[]
    for cu,cv,a0 in((hu-rc,hv-rc,90),(hu-rc,-hv+rc,0),(-hu+rc,-hv+rc,-90),(-hu+rc,hv-rc,-180)):
        for k in range(n):a=rad(a0-90*k/(n-1));p.append((cu+rc*cos(a),cv+rc*sin(a)))
    return p
tube('Loop A',[(0,YC+u,TZ+v) for u,v in rect(76,HL,24)],3,coat,True);tube('Loop B',[(u,YC,TZ+v) for u,v in rect(HX,HL,24)],3,coat,True)
def boot(X,Y,Z_):
    q=np.hypot(X,Y);r_=6.6-2.3*ss(3,17,Z_);d=ext(q-r_,Z_-9,9,.8);return sub(d,np.maximum(np.abs((Z_+.3)%3-1.5)-.55,np.maximum(3.4-Z_,-(q-r_+.9))),.4)
for y in(YA,YB):
    for s in(-1,1):
        z=TZ+s*17.5;r_=Z if s>0 else (180,0,0);o=volume('Loop boot',(-7.5,-7.5,-.5),(7.5,7.5,18.6),.2,boot,grp) if '_bt' not in globals() else copy(globals()['_bt'],'Loop boot',(0,0,0));globals()['_bt']=o;o.location=tr((0,y,z));o.rotation_euler=rot(r_)
        cyl('Ferrule',(0,y,z+s*20),4.2,6,silver,.5,r_,40);ring('Ferrule crimp',(0,y,z+s*20),4.15,.35,silver,Z,40);cyl('Loop sleeve',(0,y,z+s*26),3.5,7,rub,.5,r_,32)
        for u in(-1,1):hexs((u*7.2,y-9,z-s*.1),r_,1.2);hexs((u*7.2,y+9,z-s*.1),r_,1.2)
def joint(X,Y,Z_):
    d=add(ext(octa(X,Y,8.4,19,2,2.2),Z_,6.9,1.8),ext(octa(X,Y,19,8.4,2,2.2),Z_,6.9,1.8),2.4);s2=np.minimum(octa(X,Y,8.4,19,2,2.2),octa(X,Y,19,8.4,2,2.2));d=sub(d,np.maximum(np.abs(Z_)-.35,-(s2+.9)),.3)
    return sub(d,ext(np.hypot(X,Y)-5.2,np.abs(Z_)-6.9,.6,.15),.3)
for s in(-1,1):
    o=volume('Loop joint',(-20,-20,-8),(20,20,8),.25,joint,blk_,(0,YC,TZ+s*HL)) if s<0 else copy(o,'Loop joint',(0,YC,TZ+s*HL));r_=Z if s>0 else (180,0,0);z=TZ+s*(HL+6.9)
    for x,y in((13.6,0),(-13.6,0),(0,13.6),(0,-13.6)):hexs((x,YC+y,z),r_,1.7)
    txt('A',(0,YC,z-s*.52),4.2,whitep,r_,'arialbd') if s>0 else None
for u,v in((-1,0),(1,0)):
    cyl('Tuning sleeve',(u*HX,YC,TZ),5,26,blk_,.9,Z,40);txt('B',(u*(HX)+u*5.03,YC,TZ+5),3.2,whitep,R if u>0 else L,'arialbd')
    for z in(-15,15):cyl('Loop sleeve',(u*HX,YC,TZ+z),3.9,7,rub,.6,Z,32)
# ---------------------------------------------------------------- display
group('06   /   Display');KNOBS={}
HCL=Matrix.Translation(tr(PIV))@Matrix.Rotation(rad(TILT),4,'X')@Matrix.Scale(HS,4)@Matrix.Translation(tr((0,-4,45)))           # head frame: z 0 in the middle, operator side at y -17
CX,WZ=-18,9.6;DX,D1,D2=39.5,16.6,-13.2
def headf(X,Y,Z_):
    w=60-4.5*ss(3,13,Y);h=38-3*ss(3,13,Y);s2=octa(X,Z_,w,h,4,5);d=ext(s2,Y,17,2.4);d=sub(d,np.maximum(np.abs(Y-1)-.45,-(s2+1.2)),.35)
    d=sub(d,ext(octa(X,Z_,56,34,3,2),Y+17,1.5,.4),.7)
    d=sub(d,ext(rr(X-CX,Z_-WZ,33.2,19.8,1.8),Y+15.5,1.2,.25),.45);d=sub(d,ext(octa(X-CX,Z_+21,33.2,8.6,1.6,1.8),Y+15.5,1.2,.25),.45)
    for z in(D1,D2):d=sub(d,ext(np.hypot(X-DX,Z_-z)-12.7,Y+15.5,.8,.25),.5)
    for k in range(9):d=sub(d,ext(rr(X-(k-4)*8.6,Z_-9,2.5,18,2.2),Y-17.5,5,.6),.7)                            # heat sink on the back
    d=add(d,ext(np.maximum(np.hypot(Y-4,np.minimum(Z_+45,0))-7.4,Z_+34),X,14.2,1),1.6);return sub(d,ext(np.hypot(Y-4,Z_+45)-3,X,20,.2),.3)
def bump(X,Y,Z_):
    d=ext(octa(X,Z_,62,40,5,5.6),Y,13.5,2.6);d=sub(d,octa(X,Z_,59.6,37.6,4,5),.3);d=sub(d,np.abs(X)-44,.9);d=sub(d,np.abs(Z_)-23,.9)
    for k in(-1,0,1):d=sub(d,np.maximum(np.abs(Y-k*6)-.8,-(octa(X,Z_,62,40,5,5.6)+1)),.4)
    return d
def hoodf(X,Y,Z_):
    o=octa(X-CX,Z_-WZ,36.4,23,2.5,2.5);d=ext(np.abs(o+.8)-.8,Y+21,6.5,.5);d=sub(d,Z_+4-20*ss(-16,-27,Y),.5)
    return d
def knob_(X,Y,Z_):
    q=np.hypot(X,Y);a=np.arctan2(Y,X);n=12;b_=(a+pi/n)%(2*pi/n)-pi/n;r_=7.9-1.1*ss(4,13,Z_);d=ext(q-r_,Z_-6.5,6.5,.9);d=sub(d,np.maximum(np.hypot(q*np.cos(b_)-9.1,q*np.sin(b_))-1.75,3.4-Z_),.5)
    d=sub(d,ext(q-4.9,Z_-13,.5,.15),.3);return sub(d,np.maximum(np.abs(Z_-2.7)-.3,-(q-r_+.5)),.25)
STEPS=(-78,-26,26,78)
def head():
    volume('Display case',(-62,-18.5,-54),(62,18.5,39.5),.32,headf,case);volume('Corner bumpers',(-63.5,-15,-41.5),(63.5,15,41.5),.32,bump,grp);volume('Sun hood',(-57,-33.6,-16),(21,-14.5,35),.26,hoodf,blk_)
    for x in(-52.9,53.1):
        for z in(30.6,-30.6):hexs((x,-15.5,z),F,1.55)
    for x in(-48,48):
        for z in(28.5,-28.5):hexs((x,17,z),B,1.9,None,x>0 and z>0)
    for s in(-1,1):
        for z in(-30,30):hexs((s*62,0,z),R if s>0 else L,1.7)
    box('Window glass',(CX,-14.9,WZ),(65,38.2,1.1),bez,.25,F,1.6);y=-15.48;z0=WZ+1.5;box('LCD',(CX,y,z0),(60,29.2,.05),lcd_,0,F,.5);y-=.05;txt('DF-2   HOMING RECEIVER',(CX,y,WZ-16.4),2.3,whitep,F,'arialbi',stretch=1.06)
    at=lambda u:CX+(u-64)*PX
    def sb(u,v,w,h):return box('Bar',(at(u+w/2),y,z0+(30-v-h/2)*PX),(w*PX,h*PX,.02),seg,0,F)
    if not BLANK:
        row=lambda v:z0+(30-v)*PX;dots('121.500',at(3),y,row(7),PX);dots('ATT 20',at(73),y,row(7),PX,'C');dots('PEAK',at(125),y,row(7),PX,'R');sb(2,13,124,1);dots('612',at(3),y,row(28),2.7*PX);dots('MAX 644',at(125),y,row(20),PX,'R');dots('MIN 418',at(125),y,row(31),PX,'R')
        for q in((2,43,124,1),(2,55,124,1),(2,44,1,11),(125,44,1,11)):sb(*q)
        for k in range(30):
            if k<17 or k==20:sb(4.5+k*4,45.5,3,8)
    volume('Keypad plate',(-34,-1.5,-9.5),(34,1.6,9.5),.22,lambda X,Y,Z_:ext(octa(X,Z_,32.8,8.2,1.6,1.8),Y,1,.4),pad,(CX,-15.1,-21));k_=None;yk=-16.1
    for i,(t,u) in enumerate((('MODE','PEAK / NULL'),('MHZ','121.5 / 243'),('LT','LAMP'))):
        x=CX+(i-1)*21.4
        if k_ is None:k_=volume('Key',(-10.4,-2.2,-6.6),(10.4,.5,6.6),.14,lambda X,Y,Z_:np.maximum(sub(ext(octa(X,Z_,9.7,5.9,1.5,1.3),Y,1.6,.6),ext(rr(X,Z_,7.8,4.2,2),Y+2.6,1.25,.6),.8),Y-.3),keym);k_.location=tr((x,yk,-21))
        else:copy(k_,'Key',(x,yk,-21))
        txt(t,(x,yk-1.43,-19.3),3.5,whitep,F,'arialbd',stretch=1.04);txt(u,(x,yk-1.43,-23),1.95,whitep,F,'arialbd',stretch=1.04)
    for name,z,t_,ms,on in(('volume',D1,'PWR / VOL',('OFF','1','2','3'),2),('att',D2,'ATT DB',('0','20','40','60'),1)):
        old=set(S.objects);cyl('Knob seat',(DX,-15,z),8.6,.9,silver,.2,F,56);o=volume('Knob',(-9,-9,-.5),(9,9,13.6),.17,knob_,knobm,(DX,-15.4,z));o.rotation_euler=rot(F);a=rad(STEPS[on])
        q=box('Index',(DX+4.3*sin(a),-28.33,z+4.3*cos(a)),(1,3.4,.06),whitep,0,F);q.rotation_euler=(rot(F).to_matrix()@Matrix.Rotation(-a,3,'Z')).to_euler();KNOBS[name]=set(S.objects)-old
        for m_,a in zip(ms,STEPS):
            a=rad(a);txt(m_,(DX+10.6*sin(a),-14.76,z+10.6*cos(a)),2.1 if len(m_)>2 else 2.7,whitep,F,'arialbd')
        txt(t_,(DX,-15.55,z+14.5),2.3,whitep,F,'arialbd')
    cyl('Battery lamp ring',(33,-15.7,-29.6),1.9,.9,silver,.2,F,32);cyl('Battery lamp',(33,-16.2,-29.6),1.25,.7,lampg,.3,F,24);txt('BATT',(40.3,-15.55,-29.6),2.2,whitep,F,'arialbd')
    def gland(X,Y,Z_):q=np.hypot(X,Y);a=np.arctan2(Y,X);d=ext(q-6.4,Z_-2,2,.4);return add(d,sub(ext(q-5,Z_-6,6,1),np.maximum(-(q-4.5),.3-np.cos(a*14)),.3),.5)
    o=volume('Cable gland',(-7.5,-7.5,-.5),(7.5,7.5,12.6),.22,gland,silver,(30,16,-22));o.rotation_euler=rot(B)
    box('Back label',(0,0,0),(1,1,.01),foil,0,B)
    cyl('Hinge bolt',(0,4,-45),2.8,46,steel_,.4,R,32)
    def thumb(X,Y,Z_):q=np.hypot(X,Y);a=np.arctan2(Y,X);d=ext(q-8,Z_-4,4,.9);d=sub(d,np.maximum(-(q-7.35),.15-np.cos(a*24)),.3);return sub(d,ext(q-4.6,Z_-8,.9,.3),.4)
    volume('Tilt knob',(-9,-9,-.5),(9,9,8.6),.2,thumb,blk_,(-20.6,4,-45)).rotation_euler=rot(L);spin(cyl('Hinge nut',(22.3,4,-45),5,3.6,socket,.4,R,6),14)
moved(head,HCL)
# ---------------------------------------------------------------- cable from the display to the receiver
group('07   /   Cable')
def plugf(X,Y,Z_):
    q=np.hypot(X,Y);a=np.arctan2(Y,X);d=ext(q-8.6,Z_-5,5,.7);d=sub(d,np.maximum(np.maximum(-(q-8.05),.1-np.cos(a*22)),np.abs(Z_-4.6)-3),.3);d=add(d,ext(q-6.6,Z_-10,5,1),.6)
    c=ext(q-(5.6-1.8*ss(14,28,Z_)),Z_-19,9,.8);return add(d,sub(c,np.maximum(np.abs((Z_)%3-1.5)-.55,np.maximum(15.5-Z_,-(q-3.4))),.4),.4)
volume('Cable plug',(-10,-10,-.5),(10,10,28.6),.22,plugf,blk_,(0,15,44));cyl('Plug flange',(0,15,44.3),9.8,1.2,silver,.25,Z,56)
e=HCL@tr((30,27.5,-22));e=tuple(v*1000 for v in e);e2=HCL@tr((30,36,-22));e2=tuple(v*1000 for v in e2)
tube('Display cable',[(0,15,70),(1,15.5,80),(13,14,88),(26,8,78),e2,e],2.7,coat,smooth=True)
txt('J1',(-14,24,42.1),2.2,whitep,Z,'arialbd')
T=130;PANEL=(0,-6,140)                                                         # panel picture: middle of the head (x, z) and width in mm
