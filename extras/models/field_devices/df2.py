"""DF-2 homing receiver, gun style: pistol grip and trigger, tube with a loop antenna in front, screen towards the operator.
The operator looks along +y. The tube lies at z = TZ, the grip hangs below it as on a pistol."""
from sculpt import *
GL['F']='1F10101E101010'
TZ=22;HC=(0,-52,64);TILT=-12;PX=58/128
def rx(Y,Z_,a,y0,z0):c,s=cos(rad(a)),sin(rad(a));return (Y-y0)*c-(Z_-z0)*s,(Y-y0)*s+(Z_-z0)*c
# ---------------------------------------------------------------- receiver, tube, loop
group('01   /   Receiver')
def body(X,Y,Z_):
    d=ext(rr(X,Z_-16,23-3*ss(60,118,Y),26,8),Y-34,86,4)
    d=sub(d,ext(rr(Y-62,Z_-18,42,13,5),np.abs(X)-23,1.3,.4),.8)                                          # side panels
    d=sub(d,np.maximum(np.abs(X)-.4,-(ext(rr(X,Z_-16,23,26,8),Y-34,86,4)+1.2)),.5)                     # joint of the two halves
    for k in range(6):d=sub(d,np.maximum(np.maximum(np.abs(Y-22-k*6)-1.2,np.abs(X)-13),40.4-Z_),.7)      # cooling ribs on top
    g_,h_=rx(Y,Z_,-14,-14,-10);d=add(d,ext(rr(X,g_,14.5,19,9),h_+1,8,3),5)                               # shoulder of the grip
    return d
volume('Case',(-25,-54,-22),(25,122,46),.35,body,case)
volume('Tube',(-19,112,TZ-19),(19,348,TZ+19),.35,lambda X,Y,Z_:sub(ext(np.hypot(X,Z_-TZ)-15.5,Y-228,112,9),np.maximum(np.abs(Y-236)-52,np.maximum(np.abs(X)-5,TZ+14.9-Z_)),.5),black2:=moulded('M30 | Black tube','262624',.58,.8,.5,.7))
def collar(X,Y,Z_):r=np.hypot(X,Z_-TZ);a=np.arctan2(Z_-TZ,X);d=ext(r-20.5,Y-125,8.5,1.6);return sub(d,np.maximum(np.maximum(-(r-19.8),.2-.55*np.cos(a*22)),np.abs(Y-125)-6),.5)
volume('Collar',(-22,114,TZ-22),(22,136,TZ+22),.3,collar,rub)
volume('Nose cap',(-20,326,TZ-20),(20,350,TZ+20),.3,lambda X,Y,Z_:sub(ext(np.hypot(X,Z_-TZ)-18,Y-337,11,7),np.maximum(np.abs(Y-331)-.6,-(np.hypot(X,Z_-TZ)-17)),.4),rub)
group('02   /   Loop');Y0,Y1,HL,RC=152,318,88,26
pts=[]
for cy,cz,a0 in((Y1-RC,TZ+HL-RC,90),(Y1-RC,TZ-HL+RC,0),(Y0+RC,TZ-HL+RC,-90),(Y0+RC,TZ+HL-RC,-180)):
    for k in range(9):a=rad(a0-90*k/8);pts.append((0,cy+RC*cos(a),cz+RC*sin(a)))
tube('Loop',pts,4.6,black2,closed=True)
for y in(Y0,Y1):
    for s in(-1,1):volume('Loop socket',(-9,-10,-1),(9,10,26),.3,lambda X,Y,Z_:add(ext(rr(X,Y,7.6,8.6,3.5),Z_-5,5.5,1.2),ext(np.hypot(X,Y)-6.6,Z_-14,11,1.2),2),rub,(0,y,TZ+13.5) if s>0 else (0,y,TZ-13.5)).rotation_euler=(0 if s>0 else pi,0,0)
for s in(-1,1):box('Feed cover',(0,(Y0+Y1)/2,TZ+s*HL),(13,26,12),rub,2.5,Z,3)
group('03   /   Head')                                                                                 # screen, keys and knobs, tilted up towards the eye
def head():
    def f(X,Y,Z_):
        w=49-17*ss(-26,-50,Z_);d=ext(rr(X,Z_,w,47,9),Y-2,20,4);d=sub(d,ext(rr(X,Z_-.5,w-5,42.5,6),Y+18,1.2,.3),.8)
        d=add(d,ext(np.abs(rr(X,Z_-20,32.6,17.4,4))-1.5,Y+17.2,1.3,.5),.5);d=sub(d,ext(rr(X,Z_-20,30.6,15.4,2.4),Y+17.2,2,.3),.5)
        d=sub(d,ext(rr(X,Z_+6.6,32.5,6.4,3),Y+17.2,3,.8),1)
        return sub(d,np.maximum(np.abs(Y-3)-.45,-(rr(X,Z_,w,47,9)+1.3)),.5)
    volume('Head',(-51,-20,-49),(51,24,49),.38,f,case)
    def shade(X,Y,Z_):o=ext(rr(X,Z_-3,51.5,47.5,10.5),Y+12,11,1.6);return np.maximum(sub(o,ext(rr(X,Z_-3,46.5,42.8,7),Y+12,20,.5),.4),-12-Z_+8*ss(-8,-24,Y))
    volume('Screen shade',(-54,-26,-20),(54,2,53),.36,shade,rub)
    box('LCD window',(0,-15.7,20),(60.6,30.2,.6),win,.1,F,2.2);y=-16.04
    def sb(u,v,w,h):return box('Bar',((u+w/2-64)*PX,y,20+(30-v-h/2)*PX),(w*PX,h*PX,.02),seg,0,F)
    at=lambda u:(u-64)*PX
    if not BLANK:
        dots('121.500 MHz',at(4),y,20+22.5*PX,PX);dots('PEAK',at(124),y,20+22.5*PX,PX,'R');dots('612',at(4),y,20+5*PX,2.4*PX);dots('ATT 20',at(124),y,20+5*PX,PX,'R')
        for q in((4,41,120,1),(4,52,120,1),(4,42,1,10),(123,42,1,10)):sb(*q)
        for k in range(28):
            if k<16 or k==20:sb(7+k*4.1,44,3.1,6)
    for i,(t_,u) in enumerate((('PWR','ON/OFF'),('MHZ','121.5 / 243'),('LT','LAMP'))):key(20.8*(i-1),-14.3,-6.6,19,10.2,[(t_,0,1.6,3.5),(u,0,-2.5,2.2)])
    for x,t_,ms,on in((-19,'VOL',('0','1','2','3'),2),(19,'ATT DB',('0','20','40','60'),1)):
        z=-29
        def k_(X,Y,Z_):
            r=np.hypot(X,Y);a=np.arctan2(Y,X);d=ext(r-7.6,Z_-1.4,1.4,.6);g=6.3-.6*ss(3,10,Z_);d=add(d,ext(r-g,Z_-5.5,5.5,1),.6);return sub(d,np.maximum(np.maximum(-(r-g+.6),.2-.55*np.cos(a*12)),3.6-Z_),.4)
        o=volume('Knob',(-9,-9,-.5),(9,9,12),.18,k_,knobm,(x,-17,z));o.rotation_euler=rot(F);S_=(-75,-25,25,75);a=S_[on]
        q=box('Index',(x+4*sin(rad(a)),-28.05,z+4*cos(rad(a))),(1.2,3.6,.06),legend,0,F);q.rotation_euler=(rot(F).to_matrix()@Matrix.Rotation(rad(-a),3,'Z')).to_euler()
        for m_,a in zip(ms,S_):txt(m_,(x+12.3*sin(rad(a)),-16.84,z+11.3*cos(rad(a))),2.9,legend,F,'arialbd')
        txt(t_,(x,-16.84,z-10.6),2.6,legend,F,'ARIALN')
    txt('DF-2',(0,-16.84,-33),3.2,legend,F,'ariali',stretch=1.08)
moved(head,Matrix.Translation(tr(HC))@Matrix.Rotation(rad(TILT),4,'X'))
# ---------------------------------------------------------------- grip, trigger, battery
group('04   /   Grip')
def grip(X,Y,Z_):
    u,t_=rx(Y,Z_,-14,-14,-10);t_=-t_;fr=17+1.3*np.cos((t_-34)/19*2*np.pi)*ss(22,32,t_)*ss(100,92,t_);bk=17.5-2.5*np.sin(np.clip((t_-8)/60,0,1)*np.pi)+2*ss(84,104,t_)
    hx=14.6+1.2*np.sin(np.clip((t_-10)/90,0,1)*np.pi);d=ext(rr(X,u-(fr-bk)/2,hx,(fr+bk)/2,11),t_-52,56,3)
    a=(u+t_)/4.6;c=(u-t_)/4.6;g_=np.minimum(np.abs(a-np.round(a)),np.abs(c-np.round(c)))*4.6-.4
    d=sub(d,np.maximum(np.maximum(g_,rr(u+1,t_-56,10.5,33,4)),-(np.abs(X)-hx+.75)),.45);return sub(d,np.maximum(np.abs(t_-100)-.4,-(d+.8)),.4)
volume('Grip',(-18,-68,-128),(18,30,0),.32,grip,rub)
def guard(X,Y,Z_):o=rr(Y-29,Z_+24,31,20,11);return ext(np.maximum(np.abs(o+1.6)-1.9,Z_+6),X,6.5,1.2)
volume('Trigger guard',(-8,-6,-48),(8,64,-4),.28,guard,case)
def trig(X,Y,Z_):c=np.hypot(Y-31,Z_+20);return ext(np.maximum(np.abs(c-18)-2.6,np.maximum(Y-22,np.abs(Z_+20)-16)),X,4.2,1.4)
volume('Trigger',(-6,6,-40),(6,26,0),.22,trig,knobm)
def batt(X,Y,Z_):
    d=ext(rr(X,Y-86,18,27,6),Z_+24,16.5,3);d=sub(d,np.maximum(np.abs(Z_+14)-.45,-(rr(X,Y-86,18,27,6)+1.3)),.5)
    for k in range(5):d=sub(d,np.maximum(np.abs(Z_+34-k*3.6)-.6,np.maximum(np.abs(Y-86)-15,17.4-np.abs(X))),.5)
    return d
volume('Battery',(-20,56,-43),(20,116,-5),.32,batt,case)
box('Battery catch',(0,112.9,-20),(12,9,2.4),knobm,.7,B,2)
group('05   /   Lettering and hardware')
for s,r in((-1,L),(1,R)):
    x=s*21.9;box('Side label',(x+s*.2,62,18),(74,19,.3),plac:=moulded('M21 | Instruction plate','232421',.5,.3,.5,1),.1,r,1.4) if s<0 else None
    for y in(-38,112):
        for z in(4,32):
            if y<0:cyl('Case screw',(s*23.1,y,z),2.2,.8,screwm,.25,r,28);spin(box('Cross',(s*23.55,y,z),(2.3,.45,.05),gap,0,r),rng.uniform(0,90))
for t_,z,s_ in(('RECEIVER, DIRECTION FINDER  DF-2',23.4,3),('121.5 / 243 MHZ    6-28 VDC',17.8,2.5),('HOLD TRIGGER: NULL AT THE SOURCE',12.8,2.5)):txt(t_,(-22.35,96,z),s_,legend,L,'ARIALN','LEFT',1.05)
txt('TRE',(21.95,62,18),11,faint,R,'ariblk')
cyl('Phones',(23.2,8,18),5.6,2.6,plated,.4,R,32);cyl('Phones hole',(24.5,8,18),2.4,.1,gap,0,R,24);txt('PHONES',(23.1,8,9.5),2.4,legend,R,'ARIALN')
ring('Sling loop',(-25.5,-40,18),6,1.1,plated,(0,90,0),36)
box('Aiming line',(0,236,TZ+15.05),(1.4,98,.05),legend,0,Z)
T=HC[2]+47;HB=20;SEAM=0;BLADES=[];GRIP=[]
