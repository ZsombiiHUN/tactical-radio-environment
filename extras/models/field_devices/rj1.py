"""RJ-1 Rev D, soldier-worn jammer: no screen and no keypad, like the real ones. Cast green case, cooling fins, raised ears
around the controls (OFF/STBY/JAM, preset knob, remote socket), four lamps, three band antennas. Millimetres, base at z 0, fits a radio pouch."""
import sculpt
from sculpt import *
T=172;SEAM=63;OFF=0;KZ=86.5;LZ=130.5;FY_=-24.5;HB=24
OD='3E4231'
case=moulded('P01 | CARC green case',OD,.66,1,1.25,1.7,.008);batt=moulded('P02 | CARC green battery','3B4030',.68,1.1,1.3,1.8,.008)
pad=moulded('P03 | Keypad plate','232324',.62,.8,.5,.5);keym=moulded('P04 | Keys','2C2C2D',.6,.6,.35,.4,.002);blk_=moulded('P05 | Black plastic','1F1F20',.66,.6,.6,.9)
def printed(name,c):
    g=G(name,c,.7);g.ln(g.mix(g.map(g.noise(500,5),.35,.7),col(c),shade(c,.74)),g.p.inputs['Base Color']);t_=g.nd('BsdfTransparent');mx=g.nd('MixShader')
    g.ln(g.mul(g.map(g.noise(1500,6,rough=.75),.6,.74),.75),mx.inputs[0]);g.ln(g.p.outputs[0],mx.inputs[1]);g.ln(t_.outputs[0],mx.inputs[2]);g.ln(mx.outputs[0],g.t.nodes['Material Output'].inputs[0]);return g.m
whitep=printed('P06 | White print','B9B9AE');stamp=ink('P07 | Dark stamp','1E2018',.5)
plug=metalwork('P08 | Dark nickel connector','55524B',.34,.8);silver=metalwork('P09 | Nickel TNC','827F75',.42,1.1);socket=metalwork('P10 | Black oxide screws','33322F',.45,.8);goldp=metalwork('P11 | Gold pins','A98B4A',.3,.5)
blue=mat('P12 | Blue index','2A5682',.6);band=moulded('P13 | White collar','A9AAA4',.55,.3,.5,.4)
def bezel():
    g=G('P14 | Window glass','0B0E14',.16);k=g.mix(g.map(g.noise(60,5),.4,.7),col('0A0D13'),col('12161D'));k=g.mix(g.mul(g.map(g.noise(900,5,rough=.75),.62,.72),.25),k,col('5A574E'))
    g.ln(k,g.p.inputs['Base Color']);g.ln(g.map(g.noise(45,6),.3,.7,.12,.34),g.p.inputs['Roughness']);return g.m
def lcdm():
    m=mat('P15 | LCD','5A5F55' if 'blank' in sys.argv else '7D8377',.45);t=m.node_tree;g=G.__new__(G);g.m=m;g.t=t;g.p=t.nodes['Principled BSDF'];g.geo=g.nd('NewGeometry');g.P=g.geo.outputs['Position']
    k=g.mix(g.map(g.noise(38,4),.3,.7),shade('7D8377',.93),shade('7D8377',1.05));g.ln(k,g.p.inputs['Base Color']);
    if 'lit' in sys.argv:                                                                               # backlight: pale silver, a little stronger along the lower edge like the in-game glass
        q=g.nd('SeparateXYZ');g.ln(g.P,q.inputs[0]);g.ln(g.mix(g.map(q.outputs['Z'],.118,.152),col('BCC2B2'),col('A9AFA0')),g.p.inputs['Emission Color']);g.p.inputs['Emission Strength'].default_value=.16 if 'night' in sys.argv else .75
    g.p.inputs['Coat Weight'].default_value=.6;g.p.inputs['Coat Roughness'].default_value=.12;return m
bez=bezel();lcd_=lcdm()
amber=mat('J01 | Transmit lens','7A3A08' if BLANK else 'C25A08',.25);greenl=mat('J02 | Power lens','17401F' if BLANK else '2C8A3C',.25)
if not BLANK:
    for m_,c_,e_ in ((amber,'FF6A08',1.1),(greenl,'28C044',.4)):q_=m_.node_tree.nodes['Principled BSDF'];q_.inputs['Emission Color'].default_value=col(c_);q_.inputs['Emission Strength'].default_value=e_
# ---------------------------------------------------------------- case
HB=22.5
def hw(z):return 34.6+1.9*ss(146,176,z)
def hf(z):return 24.5
def ears(X,Y):
    """Collar: high at the sides, low in front and behind so the controls can be read and reached."""
    return T+13.5*ss(25.5,33,np.abs(X))*(1-.35*ss(6,20,np.abs(Y)))
SX,SY=21.5,-9.5;FZ=104.5
def body(X,Y,Z_):
    f=23.2;c=(HB-f)/2;w=hw(Z_);d2=rr(X,Y-c,w,(HB+f)/2,8);e=2.2
    a=d2+e;q=Z_-ears(X,Y)+e;d=np.hypot(np.maximum(a,0),np.maximum(q,0))+np.minimum(np.maximum(a,q),0)-e
    a=d2+.8;q=SEAM+1.2-Z_+.8;d=np.maximum(d,np.hypot(np.maximum(a,0),np.maximum(q,0))+np.minimum(np.maximum(a,q),0)-.8)
    d=sub(d,np.maximum(rr(X,Y-c,w-4.2,(HB+f)/2-4.2,5),T-1.6-Z_),1.1)                                    # sunk control deck
    cov=np.maximum(np.maximum(np.abs(X)-31.2,np.abs(Z_-(SEAM+T)/2-.3)-51.6),(np.abs(X)+np.abs(Z_-(SEAM+T)/2-.3))-76.5)
    d=add(d,ext(cov,Y+15,9.4,1.3),.7)                                                                  # raised front cover
    d=sub(d,ext(rr(X,Z_-FZ,26.4,31,3.5),Y+26.6,5,.6),.6)                                                # fin bay in the front
    for k in range(8):d=add(d,ext(rr(X-(k-3.5)*6.3,Z_-FZ,1.35,29.4,1.3),Y+21,3.1,.7),.7)
    for s in (-1,1):
        for z in (T-14.5,):d=sub(d,ext(np.hypot(X-s*(24.6 if z<100 else 26.4),Z_-z)-2.9,Y+25,2.3,.3),.4)
        for k in range(6):d=sub(d,ext(rr(Y-c-(k-2.5)*5.6,Z_-114.5,1.55,37,1.5),X-s*(w+.2),3.1,.5),.55)     # cooling fins along the sides
    for k in range(9):d=sub(d,ext(rr(X-(k-4)*6,Z_-139,1.7,22.5,1.6),Y-HB,3.3,.5),.55)                       # and on the back
    for s in (-1,1):d=sub(d,np.maximum(np.abs(Y-18.6)-.28,-(d2+.5)),.3)
    return d
group('01   /   Case');volume('Case',(-39,-28,SEAM-1),(39,25,T+16),.27,body,case)
# ---------------------------------------------------------------- battery
def cell(X,Y,Z_):
    c=-.3;s2=rr(X,Y-c,33.8-.3*ss(30,0,Z_),22.2,7);d=ext(s2,Z_-31.1,31.1,1.6);d=sub(d,np.maximum(np.abs(Z_-3.6)-.3,-(s2+.45)),.3)
    d=sub(d,ext(rr(X,Z_-31,22,20,3),Y+22.5,1.3,.6),1.4)
    for s in (-1,1):
        d=add(d,ext(rr(X-s*22.5,Y+13,2.8,3.4,1),Z_+.6,2,.5),.7)
        for k in range(5):d=sub(d,np.maximum(np.abs(Z_-16-k*5)-.7,np.maximum(np.abs(Y)-12,-(np.abs(X)-33))),.4)
    d=sub(d,ext(rr(X,Z_-61,15,5,1),Y+22,4.5,.4),.6);return d
group('02   /   Battery');volume('Battery',(-36,-25,-3),(36,24,63.2),.32,cell,batt)
volume('Battery catch',(-12,-3,-4),(12,3,4),.18,lambda X,Y,Z_:sub(ext(rr(X,Z_,10.5,2.6,1),Y,2,.5),ext(rr(X,Z_,8,.5,.4),Y+2,.5,.1),.3),blk_,(0,-20.2,58.8))
for t,z,s in (('LI-ION  14.4 V  6.8 AH',34,3.3),('RECHARGEABLE',29,2.3)):txt(t,(0,-21.23,z),s,whitep,F,'arialbd')
PAGE=None
# ---------------------------------------------------------------- front hardware and lettering
group('05   /   Front');yf=-24.43
for s in (-1,1):
    for z in (T-14.5,):
        q=s*26.4;cyl('Screw head',(q,-23.3,z),2.4,1.8,socket,.35,F,36);cyl('Hex recess',(q,-24.21,z),1.25,.04,gap,0,(90,rng.uniform(0,60),0),6)
hx,hz=-14.9,149.3;tube('Maker mark',[(hx+2.5*cos(rad(a)),yf+.02,hz+2.5*sin(rad(a))) for a in range(30,390,60)],.16,whitep,True)
for d_ in (-.95,.25):tube('Maker mark',[(hx-1.2,yf+.02,hz+d_-.35),(hx,yf+.02,hz+d_+.5),(hx+1.2,yf+.02,hz+d_-.35)],.17,whitep)
txt('TRE DYNAMICS',(hx+4,yf,hz),3.7,whitep,F,'bahnschrift','LEFT',1.03)
txt('RJ-1',(0,yf,141.6),3.3,whitep,F,'arialbi',stretch=1.05);solid('Switch index',(-SX,yf+.02,T-3.6),[(-1.1,-1),(1.1,-1),(0,1)],.03,whitep,0,F);solid('Preset index',(0,yf+.02,T-3.6),[(-.9,-.8),(.9,-.8),(0,.8)],.03,whitep,0,F)
redl=mat('J03 | Fault lens, unlit','4A1512',.25);offl=mat('J04 | Battery lens, unlit','4A3A14',.25)
for x,l,t in ((-13.8,greenl,'PWR'),(-4.6,amber,'TX'),(4.6,offl,'BATT'),(13.8,redl,'FAULT')):
    cyl('Lamp rim',(x,yf+.1,159.6),1.75,.6,blk_,.15,F,32);cyl(t+' lamp',(x,yf-.25,159.6),1.2,.5,l,.24,F,32);txt(t,(x,yf,156),2,whitep,F,'arialbd')
# ---------------------------------------------------------------- top: switch, remote socket, antennas
group('06   /   Top');DK=T-1.6
def sw(X,Y,Z_):
    R_=np.hypot(X,Y);a=np.arctan2(Y,X);d=ext(R_-9,Z_-3.6,3.6,.6);u=ext(R_-7.2+.4*ss(8,20,Z_),Z_-10.5,10.5,.9)
    u=sub(u,np.maximum(np.hypot(R_*np.cos((a+pi/9)%(2*pi/9)-pi/9)-8.5,R_*np.sin((a+pi/9)%(2*pi/9)-pi/9))-1.95,8.6-Z_),.45);return add(d,u,.5)
def around(x,y,r_,t_,z,a,s_):
    """Letters that follow the skirt of a knob."""
    w=sum(.5 if c in 'J1' else 1 for c in t_);p_=0
    for c in t_:
        k=.5 if c in 'J1' else 1;q=rad(a)+(p_+k/2-w/2)*s_*.7/r_;p_+=k;txt(c,(x+r_*sin(q),y-r_*cos(q),z),s_,whitep,(90,0,math.degrees(q)),'arialbd')
KNOBS={};CENTRE={'switch':(-SX,SY),'preset':(0,-10.6)};_n=set(S.objects)
cyl('Switch seat',(-SX,SY,DK+.4),9.6,1,blk_,.25,Z,64);volume('Mode switch',(-10,-10,-.5),(10,10,21.8),.16,sw,knobm,(-SX,SY,DK+.8))
for t,a in (('OFF',0),('STBY',62),('JAM',124)):around(-SX,SY,9.05,t,DK+4.4,a,2.6)
KNOBS['switch']=set(S.objects)-_n;_n=set(S.objects)
def pk(X,Y,Z_):
    R_=np.hypot(X,Y);a=np.arctan2(Y,X);d=ext(R_-6.5,Z_-3,3,.5);u=ext(R_-5+.3*ss(6,15,Z_),Z_-8,8,.8)
    u=sub(u,np.maximum(np.hypot(R_*np.cos((a+pi/8)%(pi/4)-pi/8)-6,R_*np.sin((a+pi/8)%(pi/4)-pi/8))-1.5,7-Z_),.4);return add(d,u,.4)
PY=-10.6;cyl('Preset seat',(0,PY,DK+.4),7,1,blk_,.25,Z,64);volume('Preset knob',(-7.2,-7.2,-.5),(7.2,7.2,16.8),.15,pk,knobm,(0,PY,DK+.8))
for k in range(5):around(0,PY,6.55,str(k+1),DK+3.9,k*40,2.9)
KNOBS['preset']=set(S.objects)-_n
def plugf(X,Y,Z_):
    R_=np.hypot(X,Y);d=ext(R_-7.1,Z_-7,7,.45);d=sub(d,ext(R_-5.9,Z_-14,1.6,.1),.15)
    for z,r in ((4.2,6.55),(8.6,6.6),(11.4,6.6)):d=sub(d,np.maximum(np.abs(Z_-z)-.7,r-R_),.35)
    return d
ca=(SX,SY,DK+.4);cyl('Socket seat',(SX,SY,DK+.5),9,1.4,blk_,.3,Z,8);volume('Remote socket',(-7.6,-7.6,-.5),(7.6,7.6,14.6),.15,plugf,plug,ca);cyl('Insert',(SX,SY,ca[2]+12.5),5.9,.5,blk_,0,Z,40)
for r,n in ((1.6,4),(4.1,9)):
    for k in range(n):q=2*pi*k/n+.2;cyl('Pin',(SX+r*cos(q),SY+r*sin(q),ca[2]+13.1),.48,1.2,goldp,.15,Z,12)

AY=10
def tncp(x,y):
    cyl('TNC flange',(x,y,DK+.7),7.4,1.5,silver,.3,Z,48);cyl('TNC nut',(x,y,DK+2.4),6.2,2.2,silver,.35,Z,6);cyl('TNC barrel',(x,y,DK+6),4.9,7,silver,.3,Z,48)
    for k in range(4):ring('TNC thread',(x,y,DK+4.4+k*.9),4.9,.24,silver,Z,48)
def sleeve(L_,r0,r1,neck):
    def f(X,Y,Z_):
        R_=np.hypot(X,Y);d=ext(R_-r0+.5*ss(0,L_,Z_),Z_-L_/2,L_/2,1.4);a=np.arctan2(Y,X);d=sub(d,np.maximum(np.maximum(-(R_-r0+.45),.15-.5*np.cos(a*16)),np.abs(Z_-6)-4.2),.35)
        return add(d,ext(R_-r1,Z_-(L_+neck)/2,(L_+neck)/2,.9),2.4)
    return f
group('07   /   Antennas');AZ=DK+6;AX=(-22,0,22)
for x in AX:tncp(x,AY)
def goose(X,Y,Z_):
    R_=np.hypot(X,Y);d=ext(R_-2.8-.28*np.cos(Z_*2*pi/2.1),Z_-16,18,.5);d=add(d,ext(rr(X,Y,4.3-.9*ss(30,128,Z_),1.5,1.4),Z_-78,50,.6),1.2)
    d=add(d,ext(rr(X,Y,5,3.1,2.6),Z_-34,6,1.2),1.5);return add(d,ext(rr(X,Y,4.8,3.2,3),Z_-124,8,2),1.5)
volume('Antenna sleeve',(-9,-9,-.5),(9,9,44),.24,sleeve(34,7.2,4.2,8),rub,(AX[0],AY,AZ));volume('Low band blade',(-6.6,-5,-3),(6.6,5,133.5),.25,goose,rub,(AX[0],AY,AZ+40))
def tubef(r,L_,cut):return lambda X,Y,Z_:sub(ext(np.hypot(X,Y)-r,Z_-L_/2,L_/2,2),np.maximum(np.abs(Z_-cut)-.25,r-.45-np.hypot(X,Y)),.3)
volume('Antenna sleeve',(-9,-9,-.5),(9,9,34),.24,sleeve(26,7.2,5.6,6),rub,(AX[1],AY,AZ));volume('Mid band tube',(-7.5,-7.5,-.5),(7.5,7.5,62.5),.25,tubef(6.4,62,54),rub,(AX[1],AY,AZ+30))
volume('High band stub',(-9.5,-9.5,-.5),(9.5,9.5,50.6),.24,lambda X,Y,Z_:add(sleeve(20,7.4,6,4)(X,Y,Z_),tubef(8,31,6)(X,Y,Z_-19),1.6),rub,(AX[2],AY,AZ))
def tag(x,z,r,rows):
    for tt,dz in rows:
        for i,c in enumerate(tt):q=(i-(len(tt)-1)/2)*1.42/r;txt(c,(x+r*sin(q),AY-r*cos(q),z+dz),2.3,whitep,(90,0,math.degrees(q)),'arialbd')
tag(AX[0],AZ+21,7.0,(('LOW',2),('30-88',-2)));tag(AX[1],AZ+18,7.03,(('MID',1.5),('118-174',-2)));tag(AX[2],AZ+36,8.04,(('HIGH',1.5),('225-512',-2)))
# ---------------------------------------------------------------- back
group('08   /   Back');foil=moulded('P20 | Foil label','29292A',.45,.3,.4,1)
box('Back label',(0,22.56,97-3),(50,26,.14),foil,0,B,1)
for t,z,s in (('JAMMER, RADIO, SOLDIER-WORN   RJ-1',103,2.5),('FREQ  30-512 MHZ     POWER  10 W',98.5,2),('INPUT  14.4 VDC     SER NO.  01-260734',94.5,2),('KEEP 20 CM FROM FACE WHEN JAMMING',90.5,2),('TRE DYNAMICS',84.5,2.8)):txt(t,(22.5,22.65,z),s,whitep,B,'ARIALN','LEFT',1.05)
for s in(-1,1):
    for z in(112,70):cyl('Back screw',(s*28,22.5,z),2.1,.9,socket,.25,B,28);cyl('Hex recess',(s*28,22.97,z),1.1,.04,gap,0,B,6)
