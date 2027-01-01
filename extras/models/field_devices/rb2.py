"""RB-2 rescue beacon, worked like the AN/URT-44: one mode knob (OFF, 2-BCN, 406, 3-BCN), one lamp that tells by its blinking what is sent, a TEST
button and the instructions on the case. No screen and no keys. Millimetres, base at z 0."""
from sculpt import *
T=150;SEAM=44;KZ=70;LZ=109
def hw(z):return 31-2.8*ss(96,86,z)+1.8*np.cos((z-70)/16*2*np.pi)*ss(50,56,z)*ss(93,86,z)+1.5*ss(54,47,z)-.5*ss(45,43,z)
def hf(z):return 17.5-1.3*ss(97,92,z)
HB=16.5
def body(X,Y,Z_):
    f=hf(Z_);c=(HB-f)/2;s2=rr(X,Y-c,hw(Z_),(HB+f)/2,7.6);d=ext(s2,Z_-T/2,T/2,3)
    d=sub(d,np.maximum(np.abs(Z_-SEAM)-.45,-(s2+1.5)),.5)
    d=sub(d,ext(rr(X,Z_-112.5,23.2,13.7,1.6),Y+17.5,.5,.2),.4);d=sub(d,ext(rr(X,Z_-84.5,22.2,10.2,1.6),Y+16.2+.35*ss(88,98,Z_),.5,.2),.4)   # seats of the plates
    d=add(d,ext(np.hypot(X,Z_-60.5)-9,Y+15.2,2.6,.7),1.2);d=sub(d,ext(np.hypot(X,Z_-60.5)-6.7,Y+18,3.6,.3),.6)         # collar around TEST
    d=sub(d,ext(rr(X-17.5,Z_-138,5.4,3.4,1.6),Y+17.5,1.1,.2),.5)                                          # lamp window
    d=sub(d,ext(rr(X,Z_-40.9,15,2.1,1),Y+16.2,2.4,.3),.6);d=add(d,ext(rr(X,Z_-39.9,8,2.1,1),Y+14.8,1.6,.5),.5)
    for s in (-1,1):d=add(d,ext(rr(X-s*21,Y+10.5,2.3,2.3,.9),Z_+.4,1.6,.6),.8)
    for k in range(4):d=sub(d,np.maximum(np.abs(Z_-10-k*5.6)-.75,np.maximum(np.abs(Y)-9,-(np.abs(X)-hw(Z_)+.7))),.5)
    return sub(d,ext(rr(Y,Z_-118,6,19,2),X-31,.7,.3),.5)
group('01   /   Case');volume('Case',(-34,-20,-3),(34,19,T+1),.27,body,case)

blk_=moulded('M15 | Black plastic','1F1F20',.66,.6,.6,.9);foil=moulded('M20 | Foil label','2B2B29',.5,.3,.6,1);lens=mat('M21 | Strobe window','55564D',.22)
group('02   /   Lamp and TEST')
box('Lamp window',(17.5,-16.75,138),(10.2,6.2,1),mat('M16 | Lamp window','1B1E1A',.14),.25,F,1.4);frame('Lamp rim',(17.5,-17.2,138),10.4,6.4,1.5,.5,.3,blk_,F,0)
volume('Test button',(-7,-5,-7),(7,2,7),.16,lambda X,Y,Z_:sub(ext(np.hypot(X,Z_)-6.1,Y,2.4,.8),np.maximum(np.hypot(X,Z_)-4.6,Y+1.9),.5),rub,(0,-14.9,60.5));txt('TEST',(0,-16.86,60.5),2.9,legend,F,'arialbd')
group('03   /   Plates')
box('Mode plate',(0,-17.05,112.5),(45,26,.2),foil,0,F,1.2);box('Lamp plate',(0,-15.9,84.5),(43,19,.2),foil,0,F,1.2)
def row(y,z,a,c,s_=2.6,x=-20,x2=-7.5):txt(a,(x,y,z),s_,legend,F,'arialbd','LEFT');txt(c,(x2,y,z),s_,legend,F,'ARIALN','LEFT',1.06)
for z,a,c in ((121.3,'MODE','SENDS'),(115.9,'2-BCN','121.5 AND 243 MHZ'),(110.9,'406','SATELLITE ONLY'),(105.9,'3-BCN','121.5, 243 AND 406')):row(-17.17,z,a,c)
box('Plate line',(0,-17.16,118.7),(41,.25,.02),legend,0,F)
for z,a,c in ((90.2,'1 GREEN','121.5 / 243 ON'),(84.9,'4 GREEN','406 WITH POSITION'),(79.6,'4 RED','406, NO SKY VIEW')):row(-16.02,z,a,c,2.55,-19.2,-4.4)
txt('TRE',(-26.5,-17.56,141),5.4,faint,F,'ariblk','LEFT');txt('BEACON',(-26.5,-17.56,134),3.3,faint,F,'arialbd','LEFT',1.05);txt('RB-2  121.5/243/406',(0,-16.26,48.7),2.3,legend,F,'ariali',stretch=1.1)
group('04   /   Top')
tnc(-18.5,0,T);whip(-18.5,0,T+6,92,7.2,3.8,1.2)
cyl('Lamp seat',(-1,0,T+.8),6.2,2,case,.5,Z,56);volume('Lamp',(-5.5,-5.5,-.5),(5.5,5.5,6.5),.18,lambda X,Y,Z_:ext(np.hypot(X,Y)-4.9,Z_-2.6,3,2.4),lens,(-1,0,T+1.6))
KNOB=(18,-5.5);_n=set(S.objects);knob(*KNOB,T,(),0,9,15.5);KR=9.05
knobink=mat('M22 | Knob print','B9B9AE',.6)                                      # not worn: a 3 must not read as a 1
def around(t_,a,s_=2.45):
    q0=[.62 if c in '1-' else .5 if c==' ' else 1 for c in t_];w=sum(q0);p_=0
    for c,k in zip(t_,q0):
        q=rad(a)+(p_+k/2-w/2)*s_*.64/KR;p_+=k;txt(c,(KNOB[0]+KR*sin(q),KNOB[1]-KR*cos(q),T+4.1),s_,knobink,(90,0,math.degrees(q)),'arialbd')
STEPS=(0,62,124,186)
for t_,a in zip(('OFF','2-BCN','406','3-BCN'),STEPS):around(t_,a)
KNOBS={'mode':set(S.objects)-_n}
solid('Knob index',(KNOB[0],-17.56,T-4.4),[(-1.2,-1.1),(1.2,-1.1),(0,1.1)],.03,legend,0,F)
group('05   /   Sides and back')
box('Side label',(30.45,0,118),(10.6,36,.14),moulded('M20 | Foil label','2B2B29',.5,.3,.6,1),0,R,.8)
def lab():
    for t,yy,s in (('BEACON SET, RADIO   RB-2',2.6,2.5),('121.5 / 243.0 MHZ   500 MW',-.4,2),('SER NO.  00417',-3.2,2)):txt(t,(-16.6,yy,0),s,legend,Z,'ARIALN','LEFT',1.05)
moved(lab,Matrix.Translation(tr((30.55,0,118)))@rot(R).to_matrix().to_4x4()@Matrix.Rotation(pi/2,4,'Z'))
box('Belt clip foot',(0,17.6,137),(20,14,2.6),rub,.6,B,2);box('Belt clip',(0,21,112),(16,58,1.5),knobm,.5,B,3);box('Clip root',(0,19.6,138.5),(16,6,4),knobm,.5,B,1)
for x in (-5,5):cyl('Clip screw',(x,21.9,137),1.8,.7,screwm,.25,B,28)
for i,t in enumerate(('1  HOLD ANTENNA UPRIGHT','2  HOLD KNOB, TURN TO MODE','3  CHECK LAMP BLINKS')):txt(t,(-20.5,-16.27,29-i*5.2),2.7,legend,F,'ARIALN','LEFT',1.05)
