"""AN/PRC-163 after the public datasheet photos: cast upper case with a raised front cover, glass window and keypad set
slightly to the right, two double knobs, 19-pin connector, mission antenna, two TNC ports. Millimetres, base at z 0."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import sculpt
from sculpt import *
T=204;SEAM=71;OFF=2.4;KZ=93.2;LZ=133.5;FY_=-24.5;HB=24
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
# ---------------------------------------------------------------- case
def hw(z):return 34.2+3.3*ss(84,170,z)
def hf(z):return -FY_-1.1
def top(Y):return 196.5+(T-196.5)*ss(-21,-11,Y)
SLOTS=((180.6,19.2,1),(176.6,20,1),(172.3,20.4,0),(168.1,20,0),(163.9,19.6,0),(159.9,16.8,0))
KX,KY_,TX,TY=27.2,-11.5,28,12.5
def cover(X,Z_):
    """Raised front cover: shield outline with sloping shoulders."""
    a=np.abs(X);lim=199.4-8.2*ss(12,26,a)-3.5*ss(26,34,a)
    return np.maximum(-smin(-(a-(hw(Z_)-3.4)),-(Z_-lim),4),75.2-Z_)
def body(X,Y,Z_):
    f=23.4;c=(HB-f)/2;w=hw(Z_)
    d=rr(X,Y-c,w,(HB+f)/2,7.5);zt=top(Y);e=2.6
    a=d+e;q=Z_-zt+e;d=np.hypot(np.maximum(a,0),np.maximum(q,0))+np.minimum(np.maximum(a,q),0)-e
    a=d+.8;q=SEAM+1.2-Z_+.8;d=np.hypot(np.maximum(a,0),np.maximum(q,0))+np.minimum(np.maximum(a,q),0)-.8
    d=add(d,ext(cover(X,Z_),Y+15,9.5,1.3),.7)                                                            # cover
    d=add(d,ext(np.hypot(X,Y-10.5)-13,Z_-200,9.6,1.6),3.2)                                              # antenna boss
    d=add(d,ext(np.hypot(X,Y+10)-9.3,Z_-200,4.9,.8),1.5)                                                # connector seat
    for s in (-1,1):
        d=add(d,ext(np.hypot(X-s*KX,Y-KY_)-11.6,Z_-190,9.5,1.2),1.6)                                     # knob collar
        d=sub(d,np.maximum(np.hypot(X-s*KX,Y-KY_)-10,194.2-Z_),.7)
        d=sub(d,ext(rr(X-s*(KX+1),Y+24,7.6,13,2.5),Z_-205,8.2,1),1)                                      # open front of the collar
        d=sub(d,ext(rr(X-s*(KX+12),Y-KY_,5,6,2),Z_-207,8.2,1),1)
        d=sub(d,ext(np.hypot(X-s*32.2,Z_-163)-3.1,Y+25,2.6,.3),.5);d=sub(d,ext(np.hypot(X-s*31.3,Z_-79)-3.1,Y+25,2.6,.3),.5)
    d=sub(d,ext(np.hypot(X+34.4,Z_-190)-1.9,Y+24,2,.3),.5)
    d=sub(d,ext(rr(X-OFF,Z_-LZ,32.4,18.9,1.6),Y+25,1.4,.3),.5)                                          # window seat
    d=sub(d,ext(plate2(X-OFF,Z_),Y+25,2.3,.3),.6)                                                       # keypad seat
    for z,h,bend in SLOTS:
        ax=np.abs(X);zz=Z_-z-bend*1.5*ss(14.5,21.5,ax)
        d=sub(d,np.maximum(ext(rr(X,zz-.1,h+4.6,1.45,1.4),Y+25.1,1.25,.5),-(zz+4)),.55)                  # thumb-wide scoop
        d=sub(d,ext(rr(X,zz+.15,h,.5,.2),Y+24,8,.05),.12)                                             # opening
    d=sub(d,ext(rr(Y-1.5,Z_-145,12.5,43,5),X+38.5,2.6+.0*Z_,.4),.7)                                      # side control pad
    d=sub(d,ext(rr(Y-2,Z_-148,11.5,36,2.5),X-38.5,1.9,.3),.6)                                           # module cover
    for s in (-1,1):d=sub(d,np.maximum(np.abs(Y-19.4)-.28,-(rr(X,Y-c,w,(HB+f)/2,7.5)+.55)),.3)           # back cover joint
    return d
def plate2(X,Z_):
    a=np.abs(X);d=rr(X,Z_-KZ,30,19.3,1.6);return np.maximum(d,(a*.78-(Z_-KZ)*.62)-(30*.78+19.3*.62-7.5))
group('01   /   Case');volume('Case',(-41,-27,SEAM-1),(41,26,T+8),.27,body,case)
# ---------------------------------------------------------------- battery
def cell(X,Y,Z_):
    c=.4;d=ext(rr(X,Y-c,33.4-.3*ss(30,0,Z_),23.1,6.5),Z_-35.1,35.1,1.6)
    d=sub(d,np.maximum(np.abs(Z_-3.6)-.3,-(rr(X,Y-c,33.2,23.1,6.5)+.45)),.3)
    for s in (-1,1):
        d=sub(d,ext(rr(X-s*10.2,Z_-36,4.9,23.5,3),Y+23.4,1.9,.9),2.2)
        d=add(d,ext(rr(X-s*22.5,Y+13,2.8,3.4,1),Z_+.6,2,.5),.7)
        d=sub(d,ext(rr(X-s*33.5,Z_-58,.9,7,.4),Y-2,9,.3),.5)
        for k in range(4):d=sub(d,np.maximum(np.abs(Z_-16-k*5)-.7,np.maximum(np.abs(Y-1)-12,-(np.abs(X)-32.6))),.4)
    d=sub(d,ext(rr(X,Z_-71,23.5,4.4,.8),Y+24,2.6,.4),.6);d=sub(d,ext(rr(X,Z_-72,13.6,8.6,1.2),Y+22,9,.4),.6)   # latch opening
    return d
group('02   /   Battery');volume('Battery',(-35,-25,-3),(35,25,71.5),.32,cell,batt)
cyl('Battery contact disc',(0,-7.8,67.6),14.2,1.2,plated,.3,Z,72);cyl('Battery latch ring',(0,-7.8,69.4),12.6,2.6,goldp,.4,Z,72);cyl('Latch core',(0,-7.8,70.5),10,2.6,blk_,.3,Z,48)
txt('7.0Ah',(-20,-22.79,7.4),3.1,stamp,F,'arial');txt('11/26',(20,-22.79,7.4),3.1,stamp,F,'arial')
# ---------------------------------------------------------------- window
group('03   /   Window');y0=-23.95
box('Window glass',(OFF,y0+.2,LZ),(64,37,1.1),bez,.25,F,1.3);LW,LH=54.4,31.2;LCZ=LZ+1.3;y=y0-.38
box('LCD',(OFF,y0-.33,LCZ),(LW,LH,.05),lcd_,0,F,.5);frame('LCD edge',(OFF,y0-.33,LCZ),LW+1,LH+1,.7,.5,.07,blk_,F,0)
txt('AN/PRC-163',(OFF,y0-.37,LZ-16.5),2.5,whitep,F,'arialbi',stretch=1.05)
GL.update({'F':'1F10101E101010','+':'0004041F040400','X':'11110A040A1111','J':'0702020202120C','W':'11111115151B11','+':'0004041F040400','/':'01010204081010'})
PAGE=next((a[5:] for a in sys.argv if a.startswith('page=')),None)                                # a page drawn by lcd.py
if PAGE:
    m=mat('P16 | Screen','FFFFFF',.3);t=m.node_tree;q=t.nodes['Principled BSDF'];n=t.nodes.new('ShaderNodeTexImage');LIT='lit' in sys.argv;n.image=b.data.images.load(str(Path(__file__).resolve().parent/'screens'/f"{PAGE}_glass_{'high' if LIT else 'off'}.png"))
    t.links.new(n.outputs[0],q.inputs['Base Color']);q.inputs['Coat Weight'].default_value=.6;q.inputs['Coat Roughness'].default_value=.12
    if LIT:t.links.new(n.outputs[0],q.inputs['Emission Color']);q.inputs['Emission Strength'].default_value=.3 if 'night' in sys.argv else .55
    x0,x1,z0,z1=OFF-LW/2,OFF+LW/2,LCZ-LH/2,LCZ+LH/2;o=mesh('Screen page',[(x0,y,z0),(x1,y,z0),(x1,y,z1),(x0,y,z1)],[(0,1,2,3)],(0,0,0),m);u=o.data.uv_layers.new()
    for k,v in enumerate(((0,0),(1,0),(1,1),(0,1))):u.data[k].uv=v
elif not BLANK:
    seg=sculpt.seg;P=LW/160;X0=OFF-LW/2;Z0=LCZ+LH/2;Q=LH/96
    def line(t,x,r,px=.27,al='L'):dots(t,X0+x*P,y,Z0-r*Q,px,al)
    def rule(x,r,w,h):box('LCD bar',(X0+(x+w/2)*P,y,Z0-(r+h/2)*Q),(w*P,h*Q,.02),seg,0,F)
    def lbox(x,r,w,h,t=.9):rule(x,r,w,t);rule(x,r+h-t,w,t);rule(x,r,t,h);rule(x+w-t,r,t,h)
    line('XB:OFF',3,6);line('14:33:06',80,6,.27,'C');lbox(141,3,15,6);rule(142,4,11,4)
    rule(3,12,60,11);y-=.03
    for o in (dots('VULOS',X0+6*P,y,Z0-17.5*Q,.27),dots('PT',X0+60*P,y,Z0-17.5*Q,.27,'R')):o.data.materials[0]=lcd_       # channel in focus: inverted
    y+=.03;lbox(64,12,59,11);line('VULOS',67,17.5);line('PT',120,17.5,.27,'R');lbox(124,12,32,11);line('MM',127,17.5)
    for a,r in ((96,14),(142,14)):
        for k in range(5):rule(a+k*2.2,r+1,1,6)
    line('B VOL',3,30);lbox(35,27,25,7);rule(36,28,15,5);line('VULOS TON -----',64,30)
    line('01-FMLOSVOC01',3,43,.37);lbox(127,39,28,9)
    for t,x in (('LOS',3),('VOC',34),('FM',65),('---',96),('--',127)):line(t,x,57,.37)
    for t,x in (('TYPE',3),('TRF',34),('MOD',65),('CHAN',96),('KEY',127)):line(t,x,69)
    lbox(1,78,34,14);line('M1',18,85,.27,'C');lbox(125,78,34,14);line('M2',142,85,.27,'C');line('FP',80,84,.27,'C');rule(36,76,88,.9)
# ---------------------------------------------------------------- keypad
group('04   /   Keys');KF=-23.3
volume('Keypad plate',(-31,-1.2,-20.5),(31,1.6,20.5),.2,lambda X,Y,Z_:ext(plate2(X,Z_+KZ)+.25,Y,1,.45),pad,(OFF,KF,KZ))
yk=KF-1;_k={}
def pkey(x,z,w=9.1,h=7.6):
    if (w,h) not in _k:
        o=volume('Key',(-w/2-.4,-2,-h/2-.4),(w/2+.4,.5,h/2+.4),.11,lambda X,Y,Z_:np.maximum(ext(rr(X,Z_,w/2,h/2,1.5),Y,1.35,.55),Y-.3),keym);o.location=tr((x,yk,z));_k[w,h]=o
    else:copy(_k[w,h],'Key',(x,yk,z))
yl=yk-1.375;COL=[OFF-16.6+.2,OFF-5.5,OFF+5.6,OFF+16.9];ROW=[KZ+13.6-k*9.05 for k in range(4)];KEYS={}
def lab(t,x,z,s,f='arial',al='CENTER'):txt(t,(x,yl,z),s,whitep,F,f,al,1.04)
def poly(x,z,p):solid('Key symbol',(x,yl,z),p,.02,whitep,0,F)
up=[(-1.75,-.75),(1.75,-.75),(1.75,-.1),(.8,.75),(-.8,.75),(-1.75,-.1)]
for i,(n,l,f) in enumerate((('1','ABC','CALL'),('2','DEF','LT'),('3','GHI','MODE'),('4','JKL','SQL'),('5','MNO','ZERO'),('6','PQR',0),('7','STU','OPT'),('8','VWX','PGM'),('9','YZ?',0))):
    x,z=COL[i%3],ROW[i//3];pkey(x,z);KEYS[n]=(x,z,9.1,7.6);lab(n,x-2.55,z+.95,4.3);lab(l,x+1.5,z+1.55,2.15)
    if f:lab(f,x+.5,z-2.05,2.15)
    else:poly(x+.5,z-1.9,up if n=='6' else [(a,-c) for a,c in up][::-1])
x,z=COL[0],ROW[3];pkey(x,z);KEYS['0']=(x,z,9.1,7.6);lab('0',x-2.4,z+.6,4.3)
for s in (0,180):
    pts=[(x+2+1.35*cos(rad(a+s)),yl,z-1.3+1.1*sin(rad(a+s))) for a in range(25,160,15)];tube('Cycle arrow',pts,.14,whitep);e=rad(160+s);poly(x+2+1.35*cos(e),z-1.3+1.1*sin(e),[(u*cos(e)-v*sin(e),u*sin(e)+v*cos(e)) for u,v in ((-.62,-.1),(.62,-.1),(0,.85))])
for c,s in ((1,-1),(2,1)):
    x,z=COL[c],ROW[3];pkey(x,z);KEYS['left' if s<0 else 'right']=(x,z,9.1,7.6);q=[(-.9,1.6),(-.9,-1.6),(.1,-1.6),(.95,-.7),(.95,.7),(.1,1.6)];poly(x,z,q if s>0 else [(-a,c_) for a,c_ in q][::-1])
for t,r in (('CLR',0),('ENT',1)):x,z=COL[3],ROW[r];pkey(x,z);KEYS[t]=(x,z,9.1,7.6);lab(t,x,z,3.3)
x,z=COL[3],(ROW[2]+ROW[3])/2;pkey(x,z,9.1,16.65);KEYS['PRE']=(x,z,9.1,16.65);lab('PRE',x,z,3.2)
for dz,v in ((5.1,1),(-5.1,0)):
    box('Sign',(x,yl,z+dz),(2.6,.42,.02),whitep,0,F)
    if v:box('Sign',(x,yl,z+dz),(.42,2.6,.02),whitep,0,F)
# ---------------------------------------------------------------- front hardware and lettering
group('05   /   Front');yf=-24.53
def hexscrew(x,y,z,a=2.5):
    o=cyl('Screw head',(x,y,z),a,1.8,socket,.35,F,36);cyl('Hex recess',(x,y-.91,z),a*.52,.04,gap,0,(90,rng.uniform(0,60),0),6)
for s in (-1,1):hexscrew(s*32.2,-23.2,163);hexscrew(s*31.3,-23.2,79)
cyl('Vent screw',(-34.4,-22.4,190),1.4,.8,plated,.2,F,24);cyl('Vent recess',(-34.4,-22.82,190),.7,.04,gap,0,F,6)
hx,hz=-14.6,187.6;tube('Maker mark',[(hx+2.5*cos(rad(a)),yf+.02,hz+2.5*sin(rad(a))) for a in range(30,390,60)],.16,whitep,True)
for d_ in (-.95,.25):tube('Maker mark',[(hx-1.2,yf+.02,hz+d_-.35),(hx,yf+.02,hz+d_+.5),(hx+1.2,yf+.02,hz+d_-.35)],.17,whitep)
txt('TRE DYNAMICS',(hx+4,yf,hz),4,whitep,F,'bahnschrift','LEFT',1.03);txt('MERIDIAN II',(0,yf,155.1),3.5,whitep,F,'ariblk',stretch=1.0).data.shear=.3
# ---------------------------------------------------------------- top
group('06   /   Top')
def dknob(x,y,z,marks,name):
    def f(X,Y,Z_):
        R_=np.hypot(X,Y);a=np.arctan2(Y,X);r1=9.1-3.1*np.clip((Z_-6.4)/3,0,1)
        d=ext(R_-r1,Z_-4.7,4.7,.6);d=sub(d,np.maximum(np.hypot(R_*np.cos((a+pi/10)%(pi/5)-pi/10)-11,R_*np.sin((a+pi/10)%(pi/5)-pi/10))-2.7,Z_-6.1),.5)
        u=ext(R_-(5.5-.35*ss(9,20,Z_)),Z_-10,10,.8);u=sub(u,np.maximum(np.hypot(R_*np.cos((a+pi/8)%(pi/4)-pi/8)-6.8,R_*np.sin((a+pi/8)%(pi/4)-pi/8))-1.9,10.6-Z_),.45);return add(d,u,.4)
    cyl('Knob seat',(x,y,z+.3),9.4,1,blk_,.2,Z,64);volume('Knob',(-10,-10,-.5),(10,10,21),.16,f,knobm,(x,y,z+.7))
    for t,a in marks:
        q=rad(a-90);rr_=7.75;txt(t,(x+rr_*cos(q),y+rr_*sin(q),z+.7+8.0),2.3,whitep,(44,0,a),'arialbd')
    return z
KB=194.3;PLATE=(147,158,95)
KNOBS={};_n=set(S.objects)                                                                        # parts of each knob, for turning it in knobs.py
dknob(-KX,KY_,KB,[('O',-48)],'vol');tube('Volume arc',[(-KX+6.9*cos(rad(a)),KY_+6.9*sin(rad(a)),KB+9.35) for a in range(-118,20,6)],.3,whitep)
KNOBS['volume']=set(S.objects)-_n;_n=set(S.objects)
dknob(KX,KY_,KB,[('FP' if p_==0 else str(p_) if p_%2 else '\u2022',(p_-12)*15.5) for p_ in range(16)],'pre')
KNOBS['preset']=set(S.objects)-_n
def plugf(X,Y,Z_):
    R_=np.hypot(X,Y);d=ext(R_-7.1,Z_-8,8,.45);d=sub(d,ext(R_-5.9,Z_-16,1.6,.1),.15)
    for z,r in ((4.6,6.55),(9.6,6.6),(12.9,6.6)):d=sub(d,np.maximum(np.abs(Z_-z)-.7,r-R_),.35)
    return d
group('07   /   Audio connector');ca=(0,-10,204.8)
volume('Connector shell',(-7.6,-7.6,-.5),(7.6,7.6,16.6),.15,plugf,plug,ca);cyl('Insert',(0,-10,ca[2]+14.5),5.9,.5,blk_,0,Z,40)
def nutf(X,Y,Z_):
    R_=np.hypot(X,Y);a=np.arctan2(Y,X);d=ext(R_-9,Z_-1.5,1.5,.4);return sub(d,np.maximum(-(R_-8),np.cos(a*8)*-1+.55),.3)
volume('Connector nut',(-9.6,-9.6,-.4),(9.6,9.6,3.4),.16,nutf,blk_,ca)
for r,n in ((0,1),(2.05,6),(4.2,12)):
    for k in range(n):q=2*pi*k/n+.2;cyl('Pin',(r*cos(q),-10+r*sin(q),ca[2]+15.1),.48,1.2,goldp,.15,Z,12)
moved(lambda:box('Blue index',(0,0,0),(4.2,1.5,.12),blue,.05,F,.3),Matrix.Translation(tr((0,-17.1,ca[2]+8.1))))
for s,t in ((-1,'RT1'),(1,'RT2')):
    txt(t,(s*13.6,-7.5,T+.03),2.7,whitep,Z,'arialbd');q=[(-1.6,-.25),(.5,-.25),(.5,-.8),(1.7,0),(.5,.8),(.5,.25),(-1.6,.25)];solid('Port arrow',(s*14.2,-4.6,T+.03),q if s>0 else [(-a,c) for a,c in q][::-1],.02,whitep,0,(0,0,s*25))
# ---------------------------------------------------------------- antennas
group('08   /   Antennas')
def tncp(x,y):
    box('TNC flange',(x,y,T+.9),(15.4,15.4,1.9),silver,.35,Z,2.5)
    for u in(-1,1):
        for v in(-1,1):cyl('Flange screw',(x+u*5.7,y+v*5.7,T+2),1.35,.7,socket,.2,Z,20)
    cyl('TNC nut',(x,y,T+2.9),6.2,2.2,silver,.35,Z,6);cyl('TNC barrel',(x,y,T+8),4.9,9,silver,.3,Z,48)
    for k in range(6):ring('TNC thread',(x,y,T+5+k*.9),4.9,.24,silver,Z,48)
def sleeve(L_,r0,r1,neck):
    def f(X,Y,Z_):
        R_=np.hypot(X,Y);d=ext(R_-r0+.5*ss(0,L_,Z_),Z_-L_/2,L_/2,1.4);a=np.arctan2(Y,X);d=sub(d,np.maximum(np.maximum(-(R_-r0+.45),.15-.5*np.cos(a*16)),np.abs(Z_-6)-4.2),.35)
        return add(d,ext(R_-r1,Z_-(L_+neck)/2,(L_+neck)/2,.9),2.4)
    return f
for s in (-1,1):tncp(s*TX,TY)
AZ=T+7.5
# RT1: broadband blade on a stiff sleeve
volume('Antenna sleeve',(-9,-9,-.5),(9,9,64),.24,sleeve(52,7.3,5.3,10),rub,(-TX,TY,AZ))
def blade(X,Y,Z_):
    d=ext(rr(X,Y,4.4-.9*ss(0,150,Z_),1.5,1.4),Z_-76,76,.6);d=add(d,ext(rr(X,Y,5.4,3.1,2.6),Z_-4,5.5,1.2),1.5);d=add(d,ext(rr(X,Y,5,3.3,3),Z_-146,11,2),1.5);return d
volume('Antenna blade',(-7,-5,-2),(7,5,158.5),.26,blade,rub,(-TX,TY,AZ+57))
# RT2: gooseneck and tube
volume('Antenna sleeve',(-9,-9,-.5),(9,9,46),.24,sleeve(36,7.3,4.2,8),rub,(TX,TY,AZ))
def goose(X,Y,Z_):
    R_=np.hypot(X,Y);d=ext(R_-2.9-.28*np.cos(Z_*2*pi/2.1),Z_-16,18,.5);d=add(d,ext(R_-6.1,Z_-66,33,2),1.8);return sub(d,np.maximum(np.abs(Z_-92)-.25,5.7-R_),.3)
volume('Antenna tube',(-7.4,-7.4,-3),(7.4,7.4,100),.25,goose,rub,(TX,TY,AZ+42))
for s,t in ((-1,'1'),(1,'2')):
    def tag(s=s,t=t):
        for tt,z in (('50 OHM',2),('ANT '+t,-2)):
            for i,c in enumerate(tt):q=(i-(len(tt)-1)/2)*.235;txt(c,(s*TX+7.34*sin(q),TY-7.34*cos(q),AZ+22+z),2.3,whitep,(90,0,math.degrees(q)),'arialbd')
    tag()
# mission antenna in the middle
def podf(X,Y,Z_):
    R_=np.hypot(X,Y);d=ext(R_-10,Z_-29,29,2);return sub(d,np.maximum(np.abs(Z_-46)-.25,9.55-R_),.3)
cyl('Pod collar',(0,10.5,T+5.9),11.4,1.4,band,.35,Z,72);volume('Mission antenna',(-10.6,-10.6,-.5),(10.6,10.6,58.6),.28,podf,blk_,(0,10.5,T+6))
for s in(-1,1):cyl('Pod hole',(s*3.6,10.5,T+64.03),.7,.05,gap,0,Z,16)
# ---------------------------------------------------------------- sides and back
group('09   /   Sides')
def sidepad(X,Y,Z_):
    d=ext(rr(Y,Z_,12.2,42.7,4.8),X,1.6,.5)
    for y,z,w,h in ((-5.6,33.5,4.6,5.6),(5.6,33.5,4.6,5.6),(0,8.5,9.4,15.5),(0,-19.5,8.4,8.5)):
        d=sub(d,np.maximum(np.abs(rr(Y-y,Z_-z,w+.7,h+.7,2.4))-.35,-X-1.0-.0),.3);d=add(d,ext(rr(Y-y,Z_-z,w,h,1.9),X+1.2,1.3,.7),.3)
    for k in range(5):d=add(d,ext(rr(Y,Z_-2.5-k*3,5.5,.45,.4),X+2.4,.45,.3),.4)
    return d
volume('Side controls',(-3.6,-13,-43.5),(2,13,43.5),.2,sidepad,rub,(-35.6,1.5,145));
for y,z,t,s in ((-4.1,178.5,'+',4.4),(7.1,178.5,'-',4.4)):txt(t,(-38.16,y,z),s,whitep,L,'arialbd')
MY,MZ=2,148
def modcover(X,Y,Z_):
    d=ext(rr(Y,Z_,11.2,35.7,2.2),X,1.4,.5)
    for k in range(9):d=sub(d,ext(rr(Y,Z_+16-k*4,7.5,.8,.7),X-1.6,.9,.2),.4)
    for u in(-1,1):
        for v in(-1,1):d=sub(d,ext(np.hypot(Y-u*8,Z_-v*32)-2.3,X-1.6,.9,.1),.3)
    return d
volume('Module cover',(-2,-12,-36.5),(2,12,36.5),.2,modcover,blk_,(37.0,MY,MZ))
for u in(-1,1):
    for v in(-1,1):cyl('Cover screw',(37.9,MY+u*8,MZ+v*32),1.8,1.1,socket,.25,R,28);cyl('Hex recess',(38.47,MY+u*8,MZ+v*32),.95,.04,gap,0,R,6)
txt('MISSION MODULE',(38.42,MY,MZ+25.5),2,whitep,R,'arialbd');txt('REMOVE POWER FIRST',(38.42,MY,MZ+22.7),1.45,whitep,R,'arialbd')
group('10   /   Back');foil=moulded('P20 | Foil label','29292A',.45,.3,.4,1)
box('Back label',(0,24.06,150),(50,34,.14),foil,0,B,1)
for t,z,s in (('RECEIVER-TRANSMITTER, RADIO',162,2.7),('TYPE  AN/PRC-163   MULTI-CHANNEL HANDHELD',157.5,2),('RT 1  30-512 MHZ     RT 2  225-450 MHZ',153.5,2),('POWER  9.6-34.3 VDC     5 W',149.5,2),('SER NO.  M2-000163',145.5,2),('TRE DYNAMICS',138,3)):txt(t,(22.5,24.15,z),s,whitep,B,'ARIALN','LEFT',1.05)
for s in(-1,1):
    for z in(192,110,84):cyl('Back screw',(s*28,24,z),2.1,.9,socket,.25,B,28);cyl('Hex recess',(s*28,24.47,z),1.1,.04,gap,0,B,6)
box('Battery label',(0,23.56,36),(44,26,.14),foil,0,B,1)
for t,z,s in (('BATTERY, LITHIUM-ION, RECHARGEABLE',45,2.3),('10.8 V   7.0 AH   75 WH',40.5,2.2),('DO NOT BURN, CRUSH OR OPEN',36.5,2),('TRE DYNAMICS',28,2.8)):txt(t,(19.5,23.65,z),s,whitep,B,'ARIALN','LEFT',1.05)
