"""Panel positions for gui/panelLayout.hpp, from the measures in prc163.py and the Plate camera in build.py: python layout.py <file>"""
import math,sys
PZ,SPAN,UP=147,158,95;t=math.atan2(UP,700);OFF,KZ,LZ=2.4,93.2,133.5
fx=lambda x:.5+x/SPAN;fy=lambda y,z:.5-(y*math.sin(t)+(z-PZ)*math.cos(t))/SPAN
def rect(x,y,z,w,h):return fx(x-w/2),fy(y,z+h/2),w/SPAN,h*math.cos(t)/SPAN
COL=[OFF-16.4,OFF-5.5,OFF+5.6,OFF+16.9];ROW=[KZ+13.6-k*9.05 for k in range(4)];YK=-25.6;R={}
for n,c,r in (('KEY1',0,0),('KEY2',1,0),('KEY3',2,0),('KEYCLEAR',3,0),('KEY4',0,1),('KEY5',1,1),('KEY6',2,1),('KEYENTER',3,1),('KEY7',0,2),('KEY8',1,2),('KEY9',2,2),('KEY0',0,3),('FOCUS1',1,3),('FOCUS2',2,3)):R[n]=rect(COL[c],YK,ROW[r],9.7,8.2)
m=(ROW[2]+ROW[3])/2;R['KEYNEXT']=rect(COL[3],YK,m+4.3,9.7,8.5);R['KEYPREVIOUS']=rect(COL[3],YK,m-4.3,9.7,8.5)
for n,s in (('KNOBVOLUME',-1),('KNOBPRESET',1)):R[n]=rect(s*27.2,-11.5,204.7,20,23)
def knob(s):                                                                     # the 256 of 1600 pixels knobs.py cuts out
    return (round(fx(s*27.2)*1600-128)/1600,round(fy(-11.5,204.7)*1600-128)/1600,.16,.16)
R['KNOBVOLUME_PICTURE']=knob(-1);R['KNOBPRESET_PICTURE']=knob(1)
L=rect(OFF,-24.28,LZ+1.3,54.4,31.2);f=lambda r:','.join(f'{v:.5f}' for v in r)
out=f'''// AN/PRC-163 panel: the rendered face (data\\\\panel_ca.paa) with the display and the clickable regions on top.
// Written by extras/models/prc163/layout.py from the measures of the 3D model. Rectangles are parts of the picture
// (left, top, width, height, 0 to 1). The picture is PANEL_SIZE screen heights high and square on every screen.
#define PANEL_SIZE 1.08
#define PANEL_TOP -0.5746
#define PANEL_X(value) QUOTE(0.5 + ((value) - 0.5) * PANEL_SIZE * 0.75 * safeZoneH)
#define PANEL_Y(value) QUOTE(0.5 + (PANEL_TOP + (value) * PANEL_SIZE) * safeZoneH)
#define PANEL_W(value) QUOTE((value) * PANEL_SIZE * 0.75 * safeZoneH)
#define PANEL_H(value) QUOTE((value) * PANEL_SIZE * safeZoneH)
#define PANEL_BOX(px,py,pw,ph) x = PANEL_X(px); y = PANEL_Y(py); w = PANEL_W(pw); h = PANEL_H(ph);

#define PANEL_FACE PANEL_BOX(0,0,1,1)
'''+''.join(f'#define PANEL_{n} PANEL_BOX({f(r)})\n' for n,r in R.items())+f'''
// The glass of the display, {232} by {133} pixels. render places everything on it in those pixels.
#define LCD_GLASS PANEL_BOX({f(L)})
// Font sizes: the cell of a small letter is 12 pixels high, that of a large one 18
#define LCD_SMALL PANEL_H({L[3]:.5f} * 12 / 133)
#define LCD_LARGE PANEL_H({L[3]:.5f} * 18 / 133)
'''
open(sys.argv[1],'w',newline='\r\n').write(out.replace('\\\\\\\\','\\\\').replace('\\\\','\\'));print(out)
