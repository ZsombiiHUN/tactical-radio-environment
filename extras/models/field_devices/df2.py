"""DF-2 homing receiver, laid out like the L-Tronics Little L-Per: a wide receiver with two folding blades at each end and a
pistol grip. The two pairs of blades are switched left and right, and the bar on the screen shows the stronger side.
Middle of the case is the zero point, the operator looks along +y. Pass fold for the blades and grip folded away."""
from sculpt import *
GL['F']='1F10101E101010'
T=35;FY=-17.8;PIV=(143,22);GP=(0,1,-54);FOLD='fold' in sys.argv;BL=256
spring=metalwork('D01 | Blackened spring steel','4A4A45',.42,.8,.1)                                    # worn a little bright
plac=moulded('M21 | Instruction plate','232421',.5,.3,.5,1)
HOLES=[(x,z) for z,n in ((12,3),(4,4),(-4,5),(-12,5),(-20,5)) for x in [-127+8.2*k for k in range(n)]]
def body(X,Y,Z_):
    d=ext(rr(X,Z_,150,T,10),Y-.5,19.5,3.4)
    d=sub(d,np.maximum(np.abs(Y-6)-.45,-(rr(X,Z_,150,T,10)+1.4)),.5)                                    # joint of the two halves
    d=sub(d,ext(rr(X,Z_,135.5,30.5,6),Y+19,1.2,.3),.8)                                                  # front plate
    d=add(d,ext(np.abs(rr(X,Z_-7.5,32.6,17.4,4))-1.5,Y+18.2,1.3,.5),.5)                                 # rim of the window
    d=sub(d,ext(rr(X,Z_-7.5,30.6,15.4,2.4),Y+18.2,2,.3),.5)
    d=sub(d,ext(rr(X,Z_+20.6,32.5,6.9,3),Y+18.2,3,.8),1)                                                # key well
    for x,z in HOLES:d=sub(d,ext(rr(X-x,Z_-z,3.3,2.3,.9),Y+18,2.2,.2),.45)
    for x in KX:d=add(d,ext(np.hypot(X-x,Z_-KNZ)-12.6,Y+17.9,.55,.25),.5)                               # knob seats
    for x in(-52,52):
        for k in range(5):d=sub(d,np.maximum(np.maximum(np.abs(X-x-(k-2)*5)-.9,np.abs(Y)-12),T-.9-np.abs(Z_)),.6)   # ribs on top and below
    d=add(d,ext(rr(X,Y-1,20,17,5),Z_+36.5,3.4,1),1.4)                                                   # pad of the grip
    d=sub(d,ext(rr(X,Z_,50,13.2,3),Y-20,.8,.2),.5)                                                      # bed of the back label
    return d
KX=(62,108);KNZ=-5
group('01   /   Case');volume('Case',(-152,-22,-42),(152,23,38),.42,body,case)
box('Speaker cloth',(-110.6,-15.7,-4),(42,40,.3),cloth,0,F,1)
def cap(s):
    def f(X,Y,Z_):
        U=s*X;o=ext(rr(U,Z_,153.6,T+3.4,13),Y-.5,22.4,6);d=-smin(-o,-(137-U),-1.5) if 0 else np.maximum(o,137-U)
        for u in(143.2,148.4):d=sub(d,np.maximum(np.abs(U-u)-.75,-(o+1)),.7)
        if s>0:d=sub(d,ext(np.hypot(Y,Z_)-14.6,U-154,2.4,.5),.8)                                        # seat of the battery cap
        return sub(d,ext(rr(Z_,U-145,31,8.5,3),Y-23,1.1,.2),.5)                                         # seat of the hinge plate
    return f
for s,n in((-1,'End cap'),(1,'End cap battery')):volume(n,(min(s*136,s*156),-24,-40),(max(s*136,s*156),25,40),.34,cap(s),rub)
group('02   /   Window')
box('LCD window',(0,-16.7,7.5),(60.6,30.2,.6),win,.1,F,2.2);LY=-17.04;PX=58/128
def seg_box(u,v,w,h):return box('Bar',((u+w/2-64)*PX,LY,7.5+(30-v-h/2)*PX),(w*PX,h*PX,.02),seg,0,F)
if not BLANK:
    def line(u0,v0,u1,v1):
        n=max(abs(u1-u0),abs(v1-v0))
        for i in range(n+1):seg_box(round(u0+(u1-u0)*i/n),round(v0+(v1-v0)*i/n),1.02,1.02)
    at=lambda u:(u-64)*PX
    for q in((8,1,3,6),(8,1,13,6),(3,6,13,6),(5,6,5,58),(11,6,11,58),(5,58,11,58)):line(*q)            # strength
    seg_box(5,31,7,28);dots('121.500',at(20),LY,7.5+22.5*PX,PX);dots('DF',at(122),LY,7.5+22.5*PX,PX,'R');dots('612',at(20),LY,7.5+2*PX,2*PX);dots('A20',at(20),LY,7.5-22*PX,PX)
    for q in((62,30,70,22),(62,30,70,38),(70,22,70,26),(70,34,70,38),(70,26,92,26),(70,34,92,34),(92,24,92,36),(92,26,114,26),(92,34,114,34),(114,22,114,26),(114,34,114,38),(114,22,122,30),(114,38,122,30)):line(*q)
    seg_box(78,27,14,7)
group('03   /   Keys')
for i,(t_,u) in enumerate((('DF / REC','MODE'),('MHZ','121.5 / 243'),('LT','LAMP'))):key(20.8*(i-1),-15.3,-20.6,19,10.6,[(t_,0,1.7,3.5),(u,0,-2.5,2.2)])
KNOBS={}
def front_knob(name,x,title,marks):
    """Skirted knob with a white index line; turned by its front axis."""
    def f(X,Y,Z_):
        r=np.hypot(X,Y);a=np.arctan2(Y,X);d=ext(r-10.8,Z_-1.9,1.9,.8);g=9-.9*ss(4,13,Z_);d=add(d,ext(r-g,Z_-7,7,1.2),.8)
        d=sub(d,np.maximum(np.maximum(-(r-g+.7),.2-.55*np.cos(a*14)),4.6-Z_),.5);return sub(d,ext(r-5.6,Z_-14,.5,.2),.4)
    o=volume('Front knob',(-12,-12,-.5),(12,12,15),.18,f,knobm,(x,FY-.6,KNZ));o.rotation_euler=rot(F)
    i=[box('Index',(x,FY-14.63,KNZ+7),(1.5,2.6,.06),legend,0,F),box('Index',(x,FY-4.44,KNZ+9.75),(1.5,1.9,.06),legend,0,F)];KNOBS[name]=[o]+i
    for t_,a in marks:
        u,w=sin(rad(a)),cos(rad(a));q=box('Tick',(x+13.9*u,FY-.02,KNZ+13.9*w),(.55,1.9,.03),legend,0,F);q.rotation_euler=(rot(F).to_matrix()@Matrix.Rotation(rad(-a),3,'Z')).to_euler()
        txt(t_,(x+18.1*u+(1.1*u if len(t_)>2 else 0),FY-.04,KNZ+17.9*w),3.3,legend,F,'arialbd')
    txt(title,(x,FY-.04,23.3),3.5,legend,F,'ARIALN',stretch=1.08)
STEPS=(-78,-26,26,78)
front_knob('volume',KX[0],'PWR / VOLUME',list(zip(('OFF','1','2','3'),STEPS)))
front_knob('attenuator',KX[1],'ATTENUATOR DB',list(zip(('0','20','40','60'),STEPS)))
for o,x,a in((KNOBS['volume'],KX[0],STEPS[2]),(KNOBS['attenuator'],KX[1],STEPS[0])):                 # as set by the operator
    if BLANK:a=STEPS[0]
    M0=Matrix.Translation(tr((x,0,KNZ)))@Matrix.Rotation(rad(a),4,'Y')@Matrix.Translation(tr((-x,0,-KNZ)))
    for q in o:b.context.view_layer.update();q.matrix_basis=M0@q.matrix_basis
group('04   /   Lettering')
txt('TRE',(-130,FY-.04,22.4),6.6,faint,F,'ariblk','LEFT');txt('DF-2',(-97,FY-.04,22.2),3.4,legend,F,'ariali','LEFT',1.1)
box('Instruction plate',(-62,FY-.1,-1),(45,54,.5),plac,.15,F,1.6)
for t_,z,s_ in (('TO FIND A BEACON',20.4,3.5),('1  HOLD AT EYE LEVEL, ARM OUT',12.6,2.55),('2  DF: TURN TOWARDS THE BAR',7.2,2.55),('    UNTIL IT IS CENTERED',3.4,2.55),('3  TURN A FULL CIRCLE. MORE',-2,2.55),('    THAN 2 CENTERS: BAD SPOT',-5.8,2.55),('4  CLOSE IN: REC, FOLLOW THE',-11.2,2.55),('    STRENGTH. TOO STRONG: DB',-15,2.55)):txt(t_,(-82.2,FY-.38,z),s_,legend,F,'ARIALNB' if s_>3 else 'ARIALN','LEFT',1.05)
frame('Plate line',(-62,FY-.37,-1),42.6,51.6,1.1,.22,.02,faint,F,0)
txt('INTERNATIONAL DISTRESS  121.5 / 243 MHZ',(85,FY-.04,-24.6),2.5,faint,F,'ARIALN',stretch=1.08)
cyl('Status rim',(39.6,FY-.1,20),1.9,.5,rub,.15,F,28);cyl('Status lamp',(39.6,FY-.3,20),1.25,.5,mat('M22 | Status lens, unlit','2A2E26',.2),.2,F,24)
for x in(-131,131):
    for z in(-26,26):
        if (x,z)!=(-131,26):cyl('Case screw',(x,FY-.15,z),2,.7,screwm,.25,F,28);spin(box('Cross',(x,FY-.52,z),(2.1,.45,.05),gap,0,F),rng.uniform(0,90))
group('05   /   Top')
tab=capped(-104,2,T);cordrun('Cap tether',[tab,(tab[0]-4,4,T+15),(tab[0]-7,8,T+8),(tab[0]-6,11,T+1.5),(tab[0]-2,12,T+.4)],.95)
tnc(104,2,T)
def dust(X,Y,Z_):r=np.hypot(X,Y);a=np.arctan2(Y,X);d=ext(r-6.9,Z_-6.5,6.5,1.1);d=sub(d,np.maximum(np.maximum(-(r-6.5),.15-.5*np.cos(a*16)),np.abs(Z_-4)-3),.4);return sub(d,ext(r-4.6,Z_-13,.5,.2),.4)
volume('Dust cap',(-8,-8,-.5),(8,8,14),.2,dust,knobm,(104,2,T+3.2));cordrun('Dust cap cord',[(97,3.5,T+6),(91,6,T+9),(86,9,T+5),(85,11,T+.6)],.8)
txt('PHONES',(-104,-12,T+.06),3,legend,Z,'arialbd');txt('EXT ANT',(104,-12,T+.06),3,legend,Z,'arialbd')
group('06   /   Ends')
def batt(X,Y,Z_):
    r=np.hypot(Y,Z_);a=np.arctan2(Z_,Y);d=ext(r-13.2,X-3.4,3.4,1.1);d=sub(d,np.maximum(np.maximum(-(r-12.7),.1-.5*np.cos(a*26)),np.abs(X-3.2)-2.2),.35);return sub(d,ext(rr(Y,Z_,9,1.3,.5),X-6.8,1.8,.2),.5)
volume('Battery cap',(-.5,-14.5,-14.5),(7.6,14.5,14.5),.2,batt,plated,(152.2,0,0));txt('BATT  6 X AA',(155.25,0,-22),2.8,legend,R,'arialbd')
box('Lanyard plate',(-154.4,0,0),(15,22,1.6),plated,.4,L,2);ring('Lanyard ring',(-157.6,0,-4),7.2,1.05,plated,(90,0,90),40)
for z in(-7.6,7.6):cyl('Plate screw',(-155.5,0,z),1.7,.7,screwm,.25,L,24)
tube('Ring saddle',[(-155,-4.5,3.2),(-157.6,-4,3.2),(-158.6,0,3.2),(-157.6,4,3.2),(-155,4.5,3.2)],1.1,plated,smooth=True)
# ---------------------------------------------------------------- blades: pairs on a hinge plate behind each end
group('07   /   Blades')
def strip(name,z0,z1,hw,sag,th,m,n=8,taper=0):
    """Curved like the tape of a measuring tape, which keeps it stiff."""
    v=[];f=[];zs=[z0+(z1-z0)*k/10 for k in range(11)]
    for z in zs:
        for side in(0,1):
            for i in range(n+1):u=-1+2*i/n;v.append((hw*u,sag*(u*u-.5)+(th if side else 0),z))
    k=n+1;q=2*k
    for j in range(10):
        a=j*q
        for i in range(n):f.append((a+i+1,a+i,a+q+i,a+q+i+1));f.append((a+k+i,a+k+i+1,a+q+k+i+1,a+q+k+i))
        f.append((a,a+k,a+q+k,a+q));f.append((a+n+k,a+n,a+q+n,a+q+n+k))
    for a,r in((0,0),(10*q,1)):
        for i in range(n):w=(a+i,a+i+1,a+k+i+1,a+k+i);f.append(w if not r else w[::-1])
    return mesh(name,v,[q[::-1] for q in f],(0,0,0),m)
def blade():
    strip('Blade',12,BL-3,5.6,1.5,.55,spring)
    volume('Blade root',(-8,-2.6,-8),(8,3.6,30),.2,lambda X,Y,Z_:sub(add(np.maximum(ext(np.hypot(X,Z_)-7,Y-.3,1.9,.5),-9),ext(rr(X,Z_-13,6.5,15,2.5),Y-.3,1.9,.7),1),np.maximum(np.abs(Z_-22)-.5,1.1-np.abs(Y-.3)),.4),knobm)
    volume('Blade tip',(-8,-3,BL-20),(8,3.6,BL+2),.2,lambda X,Y,Z_:ext(rr(X,Z_-(BL-8.5),6.9,9,5.5),Y-.3,1.75,1),rub)
    cyl('Blade rivet',(0,-1.7,0),3.6,.9,plated,.35,F,28)
    for z in(17,25):cyl('Root rivet',(0,2.4,z),1.3,.5,plated,.2,B,18);cyl('Root rivet',(0,-1.8,z),1.3,.5,plated,.2,F,18)
def part(fn):
    old=set(S.objects);fn();return [o for o in S.objects if o not in old]
BLADES=[]                                                                                               # objects, pivot, angle when folded
for s in(-1,1):
    y=27.6 if s<0 else 32.2
    box('Hinge plate',(s*145,23.2,0),(14,59,2),screwm,.4,B,2.4)
    for z in(-7,7):cyl('Hinge screw',(s*145,24.6,z),2.2,1,screwm,.3,B,28);spin(box('Cross',(s*145,25.14,z),(2.4,.5,.05),gap,0,B),rng.uniform(0,90))
    for v in(-1,1):
        p=(s*PIV[0],y,v*PIV[1]);cyl('Pivot post',(p[0],(24+y-1.5)/2,p[2]),5,y-1.5-24,plated,.2,B,32);cyl('Pivot nut',(p[0],y+3.2,p[2]),4.2,2,plated,.4,B,6);cyl('Pivot end',(p[0],y+4.6,p[2]),2.2,1.2,screwm,.3,B,20)
        q=part(blade);b.context.view_layer.update();a=(0 if v>0 else 180)+(-s*v*90 if FOLD else 0);BLADES.append((q,p,-s*v*90))
        for o in q:o.matrix_basis=Matrix.Translation(tr(p))@Matrix.Rotation(rad(a),4,'Y')@o.matrix_basis
def clip(X,Y,Z_):
    d=ext(rr(X,Z_,8,9.5,2.5),Y-25.5,5.8,1);d=add(d,ext(rr(X,Z_,8,2.2,1),Y-31,6,1),1)                     # a rib between two slots
    return sub(d,np.maximum(np.maximum(np.abs(Z_)-6.4,26.1-Y),Y-50)+0*X,.5) if 0 else sub(d,ext(rr(Y-31.4,Z_,5.3,6.3,.8),X,20,.2),.5)
for z in(-22,22):
    volume('Blade clip',(-10,18,-11),(10,39,11),.24,lambda X,Y,Z_:np.minimum(ext(rr(X,Z_,8,9.3,2),Y-22.5,2.6,.8),np.minimum(ext(rr(X,Z_-7.7,8,1.3,.8),Y-28.5,8,.6),ext(rr(X,Z_+7.7,8,1.3,.8),Y-28.5,8,.6))),knobm,(0,0,z))
group('08   /   Back')
box('Back label',(0,19.35,0),(97,24,.14),moulded('M20 | Foil label','2B2B29',.5,.3,.6,1),0,B,1)
for t_,x,z,s_,al in (('RECEIVER, DIRECTION FINDER   DF-2',45,7.6,3,'LEFT'),('FREQ  121.5 / 243.0 MHZ  AM',45,2.2,2.4,'LEFT'),('POWER  6 X AA, 6-28 VDC EXT',45,-2,2.4,'LEFT'),('SER NO.  00263',45,-6.2,2.4,'LEFT'),('TRE',-45,-6.5,3.6,'RIGHT')):txt(t_,(x,19.43,z),s_,legend,B,'ARIALN',al,1.05)
for x in(-120,-62,62,120):
    for z in(-28.5,28.5):cyl('Back screw',(x,20.1,z),2.1,.7,screwm,.25,B,28);spin(box('Cross',(x,20.47,z),(2.2,.45,.05),gap,0,B),rng.uniform(0,90))
# ---------------------------------------------------------------- grip: local zero is its pivot
group('09   /   Grip')
def yoke(X,Y,Z_):
    d=np.minimum(ext(rr(X,Z_+46,13,13,6),Y+13.3,2,.7),ext(rr(X,Z_+46,13,13,6),Y-15.3,2,.7));d=np.minimum(d,ext(np.hypot(X,Z_+54)-11,Y+13.3,2,.7));d=np.minimum(d,ext(np.hypot(X,Z_+54)-11,Y-15.3,2,.7))
    return add(d,ext(rr(X,Y-1,15,16.3,4),Z_+40.3,2,.7),1.5)
volume('Yoke',(-18,-19,-67),(18,21,-37),.25,yoke,knobm)
def grip(X,Y,Z_):
    t_=-Z_;w=ss(9,24,t_);yc=-.1*np.maximum(t_-12,0);fr=11+w*(6.5+1.5*np.cos((t_-27)/18.5*2*np.pi)*ss(18,26,t_)*ss(104,96,t_));bk=11+w*(6+1.2*np.sin((t_-20)/90*np.pi))
    hx=10.5+w*(4.2+1.6*ss(100,112,t_));d=ext(rr(X,Y-yc-(fr-bk)/2,hx,(fr+bk)/2,10.3),Z_+51,62,3)
    u=(Y-yc+t_)/5;v=(Y-yc-t_)/5;g_=np.minimum(np.abs(u-np.round(u)),np.abs(v-np.round(v)))*5-.42
    d=sub(d,np.maximum(np.maximum(g_,rr(Y-yc-.5,t_-62,10.6,34,4)),-(np.abs(X)-hx+.75)),.45)                # chequering
    return sub(d,np.maximum(np.abs(t_-106)-.35,-(d+.8)),.4)
def handle():
    volume('Grip',(-19,-34,-115),(19,22,13),.3,grip,rub)
    for y,r in((-15.6,F),(17.6,B)):cyl('Grip pivot',(0,y-1,0),5.2,1.4,plated,.4,r,32);box('Slot',(0,y-1+(-.72 if r is F else .72),0),(7,1.1,.05),gap,0,r)
    cyl('Grip foot',(0,-10,-113.3),6,1,knobm,.3,Z,32)
GRIP=part(handle);b.context.view_layer.update()
for o in GRIP:o.matrix_basis=Matrix.Translation(tr((0,1,GP[2])))@Matrix.Rotation(rad(90 if FOLD else 0),4,'Y')@o.matrix_basis
def hw(z):return 150.
def hf(z):return 19.
HB=20;SEAM=0;KZ=-20;LZ=7.5
