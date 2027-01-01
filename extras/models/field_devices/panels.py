"""Everything flat for the panels of the RB-2, DF-2 and RJ-1: panel pictures, icons, knob positions, glass of the DF-2, lamp glow, places to click.

  python panels.py <TRE folder>     after build.py (Plate, Icon) and knobs.py have rendered
"""
import sys,math,subprocess
from pathlib import Path
import numpy as np
HERE=Path(__file__).resolve().parent;sys.path[:0]=[str(Path(__file__).resolve().parent),str(Path(__file__).resolve().parent.parent/'prc163')]
import lcd
from lcd_game import write_png,resample
ADD=Path(sys.argv[1])/'addons';WORK=HERE/'work'/'panels';WORK.mkdir(parents=True,exist_ok=True)
BEA,JAM,GUI=ADD/'sys_beacon',ADD/'sys_jamming'/'data',ADD/'sys_gui'/'data'/'ui'
def paa(src,dst):
    dst.parent.mkdir(parents=True,exist_ok=True);dst.unlink(missing_ok=True);subprocess.run(['hemtt','utils','paa','convert',str(src),str(dst)],check=True,stdout=subprocess.DEVNULL)
def picture(d,dst):
    p=WORK/(dst.stem+'.png');write_png(p,d);paa(p,dst)
def shrink(src,dst,size):                                                                       # box filter with the alpha taken into account
    from PIL import Image
    a=np.asarray(Image.open(src).convert('RGBA')).astype(float)/255;k=a.shape[0]//size;a[...,:3]*=a[...,3:];a=a.reshape(size,k,size,k,4).mean((1,3));a[...,:3]/=np.maximum(a[...,3:],1e-4);picture(a,dst)
for n,D in (('rb2',BEA),('rj1',JAM)):
    if (HERE/'renders'/f'{n}_Plate.png').exists():paa(HERE/'renders'/f'{n}_Plate.png',D/f'{n}_ca.paa');shrink(HERE/'renders'/f'{n}_Icon.png',D/f'{n}_icon_ca.paa',256)
for p in sorted((HERE/'work'/'knobs').glob('*.png')):paa(p,(BEA/'data' if p.name.startswith('rb2') else JAM)/(p.stem+'_ca.paa'))
# glass of the DF-2: 128 x 60 pixels, green like the PRC-152
lcd.W,lcd.H=128,60
for light,tone,base in (('off',(.43,.475,.385),(.47,.50,.455)),('high',(.70,.77,.62),(.79,.83,.755))):
    g=lcd.glass(np.zeros((60,128)),light,8)*np.array(tone)/np.array(base);picture(np.clip(np.stack([resample(g[...,i],512,256) for i in range(3)],2),0,1),BEA/'data'/f'df2_glass_{"on" if light=="high" else "off"}_co.paa')
# lamps: white, the panel gives the colour. The lens fills half of the picture, the rest is glow on the case
y,x=(np.mgrid[0:128,0:128]-63.5)/32
for name,d in (('round',np.hypot(x,y)-1),('window',np.hypot(np.maximum(np.abs(x)-.72,0),np.maximum(np.abs(y)-.6,0))/.34-1)):
    inside=1/(1+np.exp(d*14));glow=.55*np.exp(-np.maximum(d,0)*2.2)*np.clip((2-np.maximum(np.abs(x),np.abs(y)))/.6,0,1);a=np.maximum(inside,glow);hot=np.clip(1-np.hypot(x,y)*.9,0,1)[...,None]
    picture(np.concatenate([np.clip(.82+.18*hot,0,1).repeat(3,2),a[...,None]],2),GUI/f'lamp_{name}_ca.paa')
# places on the square panel picture, left top width height
P=dict(rb2=(97,150,70),rj1=(121,150,95))
def box(n,x,y,z0,z1,w):
    c,s,up=P[n];t=math.atan2(up,700);f=lambda z:.5-(y*math.sin(t)+(z-c)*math.cos(t))/s;return .5+(x-w/2)/s,f(z1),w/s,f(z0)-f(z1)
def knob(n,x,y,z):return tuple(v/1600 for v in knob_px(n,x,y,z))
def knob_px(n,x,y,z):
    c,s,up=P[n];t=math.atan2(up,700);return round((.5+x/s)*1600-128),round((.5-(y*math.sin(t)+(z-c)*math.cos(t))/s)*1600-128),256,256
R=dict(rb2={'RB2_KNOB_PICTURE':knob('rb2',18,-5.5,158),'RB2_KNOB':box('rb2',18,-14,150,167,20),'RB2_TEST':box('rb2',0,-17,52,69,17),'RB2_LAMP':box('rb2',17.5,-17.2,138-6.2,138+6.2,20.4)},
 rj1={'RJ1_SWITCH_PICTURE':knob('rj1',-21.5,-9.5,181),'RJ1_PRESET_PICTURE':knob('rj1',0,-10.6,180),'RJ1_SWITCH':box('rj1',-21.5,-17,172,194,19),'RJ1_PRESET':box('rj1',0,-17,172,189,14),
  **{f'RJ1_{t}':box('rj1',-13.8+9.2*k,-24.9,159.6-2.6,159.6+2.6,5.2) for k,t in enumerate(('PWR','TX','BATT','FAULT'))}})
for n,f in (('rb2',BEA/'panelLayout.hpp'),('rj1',ADD/'sys_jamming'/'panelLayout.hpp')):
    f.write_text(f'// Written by extras/models/field_devices/panels.py from the measures of the 3D model.\n// Left, top, width, height on the square panel picture, 0 to 1\n'+''.join(f'#define {k} [{", ".join(f"{q:.5f}" for q in v)}]\n' for k,v in R[n].items()),newline='\n')
print('CHECK panels written',*(f'{k} {[round(q,3) for q in v]}' for r in R.values() for k,v in r.items()),sep='\n')
