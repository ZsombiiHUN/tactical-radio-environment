"""DF-2 homing receiver: a handset in the PRC-152 style with a loop antenna. The loop lies in the fore-and-aft plane, so it receives best straight ahead."""
from sculpt import *
T=190;SEAM=65;KZ=96;LZ=137
def hw(z):return 36.2-3.1*ss(128,114,z)+1.95*np.cos((z-96)/16.5*2*np.pi)*ss(72,78,z)*ss(121,113,z)+1.6*ss(76,68,z)-.5*ss(66,64,z)
def hf(z):return 20.5-1.5*ss(125,119,z)
HB=19.5
def body(X,Y,Z_):
    f=hf(Z_);c=(HB-f)/2;d=ext(rr(X,Y-c,hw(Z_),(HB+f)/2,8.5),Z_-T/2,T/2,3.2)
    d=sub(d,np.maximum(np.abs(Z_-SEAM)-.45,-(rr(X,Y-c,hw(Z_),(HB+f)/2,8.5)+1.5)),.5)               # battery joint
    d=sub(d,np.maximum(np.abs(Z_-50)-.22,-(rr(X,Y-c,hw(Z_),(HB+f)/2,8.5)+.5)),.4)
    d=sub(d,ext(rr(X,Z_-LZ,28.6,13.6,3.2),Y+20.5,1.3,.3),.7)                                           # window
    d=sub(d,ext(rr(X,Z_-KZ,27.5,16.5,4.5),Y+19,2.9,1),1.3)                                            # keypad well
    for x,z in HOLES:d=sub(d,ext(rr(X-x,Z_-z,3.2,2.3,.9),Y+20.5,2.2,.2),.45)
    d=sub(d,ext(rr(X,Z_-62.2,19,2.1,1),Y+19,2.4,.3),.6);d=add(d,ext(rr(X,Z_-61.2,9,2.2,1),Y+17.6,1.6,.5),.5)  # battery catch
    for s in (-1,1):d=add(d,ext(rr(X-s*25,Y+13,2.6,2.6,1),Z_+.4,1.6,.6),.8)                             # feet
    d=sub(d,ext(rr(Y-1,Z_-154,7.6,21,2),X-36.2,1.1,.3),.6);d=sub(d,ext(rr(Y-1,Z_-156,5.4,15,4),X+36.2,1,.3),.6)
    for k in range(5):d=sub(d,np.maximum(np.abs(Z_-12-k*6)-.8,np.maximum(np.abs(Y)-11,-(np.abs(X)-hw(Z_)+.7))),.5)
    return d
# Speaker openings step down to the left, cloth behind them
HOLES=[(x,z) for z,xs in ((179.5,(3,11,19,27)),(171.5,(-5,3,11,19,27)),(163.5,(-13,-5,3,11,19))) for x in xs]
group('01   /   Case');volume('Case',(-39,-23,-3),(39,22,T+1),.3,body,case)
box('Speaker cloth',(7,-18.65,171.5),(50,24,.3),cloth,0,F,1)
box('Keypad floor',(0,-16.05,KZ),(53,31,.3),pit,0,F,4)
group('02   /   Window')
box('LCD window',(0,-19.5,LZ),(56.4,26.4,.6),win,.1,F,2.6);y=-19.84
if not BLANK:
    dots('243.000 MHz',-25.5,y,LZ+9,.42);dots('A0 P',25.5,y,LZ+9,.42,'R');dots('-74',-4,y,LZ+1.6,.95,'C');dots('dBm',8,y,LZ+.1,.42);dots('HDG 047',-25.5,y,LZ-10.3,.42);dots('VOL 1',25.5,y,LZ-10.3,.42,'R')
    for k in range(24):
        if k<15 or k==17:box('Bar',(-24.4+k*2.12,y,LZ-5.7),(1.6,2.7,.02),seg,0,F)
group('03   /   Keys');KY=-16.2
for i,(t,u) in enumerate((('PWR','ON/OFF'),('MHZ','121/243'),('VOL','MUTE'),('ATT','0-20-40'),('PEAK','HOLD'),('LT','LAMP'))):
    key(17.4*(i%3-1),KY,KZ+6.9-13.8*(i//3),15.2,10.4,[(t,0,1.75,3.7),(u,0,-2.4,2.3)])
for x,z in ((-14,16.3),(14,16.3),(-14,-16.3),(14,-16.3)):cyl('Well tab',(x,-16.9,KZ+z),1.3,1.2,pit,.3,F,24)
txt('TRE',(-31,-20.56,181),6.4,faint,F,'ariblk','LEFT');cyl('Status rim',(-29.6,-20.5,155.5),1.9,.5,rub,.15,F,28);cyl('Status lamp',(-29.6,-20.7,155.5),1.25,.5,mat('M22 | Status lens, unlit','2A2E26',.2),.2,F,24)
txt('HOMING',(30.5,-20.56,155.5),3.9,faint,F,'arialbd','RIGHT',1.05);txt('DF-2  VHF/UHF',(0,-19.06,74.6),3,legend,F,'ariali',stretch=1.1)
group('04   /   Top')
tab=capped(-22,-1,T);knob(1,-5,T,(('OFF',0),('1',38),('2',66),('3',94)),-14);tnc(24,2,T)
cordrun('Cap tether',[tab,(tab[0]-3,-2,T+15),(tab[0]-5.5,-3,T+9),(tab[0]-4,-2,T+2),(tab[0]-2.5,0,T-6),(tab[0]-2,3,T-10)],.95)
cordrun('Tether loop',[(tab[0],-3.4,T+13),(tab[0]-1.5,0,T+15.3),(tab[0],3.4,T+13),(tab[0]+1,2,T+10),(tab[0],-3.4,T+13)],.95)
group('05   /   Loop antenna')
AZ=T+6;RL=45
def loop(X,Y,Z_):
    c=36+RL;q=np.hypot(Y,Z_-c)-RL;d=rr(q,X,3,4.1,2);R_=np.hypot(X,Y)
    neck=ext(R_-(7.3-2.4*ss(12,34,Z_)),Z_-19,19,1.6);d=add(d,neck,5)
    d=add(d,ext(rr(Y,Z_-36.5,13,5.5,3),X,5.2,1.6),3);d=add(d,ext(rr(Y,Z_-(c+RL),10,4.6,3),X,5,1.5),3)   # tuning box, feed gap cover
    a=np.arctan2(Y,X);return sub(d,np.maximum(np.maximum(-(R_-6.8),.1-.5*np.cos(a*14)),np.abs(Z_-6.5)-4.6),.5)
volume('Loop antenna',(-9,-RL-6,-.5),(9,RL+6,36+2*RL+8),.3,loop,rub,(24,2,AZ))
moved(lambda:(txt('FWD',(-3.2,0,0),3.4,legend,Z,'ARIALN'),solid('Arrow',(5.3,0,0),[(0,2),(0,.6),(-3.5,.6),(-3.5,-.6),(0,-.6),(0,-2),(3.4,0)],.02,legend)),Matrix.Translation(tr((29.25,2,AZ+36.5)))@rot(R).to_matrix().to_4x4())
group('06   /   Sides and back')
side_plate(35.4,1,154,1)
for z,h,t in ((162,9,'+'),(150,9,'-')):
    volume('Side key',(-1.4,-5,-h/2-.5),(2.4,5,h/2+.5),.16,lambda X,Y,Z_:ext(rr(Y,Z_,4.2,h/2,2.4),X,1.9,.8),rub,(-36.1,1,z));txt(t,(-38.05,1,z),5,legend,L,'arialbd')
box('Back label',(0,19.55,96),(46,30,.14),moulded('M20 | Foil label','2B2B29',.5,.3,.6,1),0,B,1)
for t,z,s,al,x in (('RECEIVER, DIRECTION FINDER   DF-2',129,2.7,'LEFT',21),('FREQ  121.5 / 243.0 MHZ  AM',124,2.2,'LEFT',21),('POWER  7.2 VDC',120,2.2,'LEFT',21),('SER NO.  00263',116,2.2,'LEFT',21),('TRE',109,3,'RIGHT',-21)):txt(t,(x,19.64,z-24),s,legend,B,'ARIALN',al,1.05)
box('Belt clip foot',(0,20.6,176),(22,15,2.6),rub,.6,B,2);box('Belt clip',(0,24,148),(18,66,1.5),knobm,.5,B,3);box('Clip root',(0,22.6,177.5),(18,7,4),knobm,.5,B,1)
for x in (-6,6):cyl('Clip screw',(x,24.9,176),1.9,.7,screwm,.25,B,28)
