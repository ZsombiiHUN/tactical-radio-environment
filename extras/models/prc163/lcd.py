"""PRC-163 screen as the real one draws it: one 232 x 133 pixel picture per page, every letter on the pixel grid.
python lcd.py  -> screens/<page>.png (one pixel each), screens/<page>_glass_<off|low|high>.png (glass look)"""
import numpy as np,struct,zlib
from pathlib import Path
W,H=232,133;OUT=Path(__file__).resolve().parent/'screens';OUT.mkdir(exist_ok=True)
S4=dict(A='699F999',B='E99E99E',C='6988896',D='E99999E',E='F88E88F',F='F88E888',G='698B996',H='999F999',I='7222227',J='1111196',K='99ACA99',L='888888F',O='6999996',P='E99E888',Q='69999A5',R='E99EA99',S='6986196',T='E444444',U='9999996',V='9999966',X='9996999',Y='9996622',Z='F11248F')
S4.update({'0':'6999996','1':'2622227','2':'691248F','3':'E11611E','4':'AAAF222','5':'F88E11E','6':'688E996','7':'F112244','8':'6996996','9':'6997116','-':'000F000',':':'0440440','.':'0000044','/':'1122448','+':'004E400','>':'8421248','?':'6911202','_':'000000F','=':'00F0F00','(':'2444442',')':'4222224',' ':'0000000'})
S5={'X':(27,27,14,14,14,27,27),'V':(27,27,27,27,14,14,4),'m':(0,0,26,31,21,21,21),'M':(27,31,31,21,17,17,17),'N':(25,29,29,31,23,23,19),'W':(17,17,17,21,31,31,27),'Y':(27,27,14,6,6,6,6),'4':(6,14,22,22,31,6,6),'+':(0,4,4,31,4,4,0)}
SMALL={c:[[((int(r,16)<<1|int(r,16))>>(4-k))&1 for k in range(5)] for r in v] for c,v in S4.items()};SMALL.update({c:[[r>>(4-k)&1 for k in range(5)] for r in v] for c,v in S5.items()})
OO='1050 6169 5a1a 0901 '
L7={'O':OO,'0':OO+'5218','1':'1230 303a 1a5a','2':'0102 1050 6164 640a 0a6a','3':'0101 1050 6164 2555 6669 5a1a 0909','4':'505a 5007 0767','5':'6000 0004 0454 6569 5a1a 0909','6':'5010 0109 1a5a 6966 5515','7':'0060 612a','8':'1050 6164 6669 5a1a 0906 0401 1555','9':'1555 0401 1050 6169 5a1a',
'A':'0a03 0330 3063 636a 0666','B':'000a 0050 6164 0555 6669 5a0a','C':'6161 5010 0109 1a5a 6969','D':'000a 0040 4062 6268 684a 4a0a','E':'000a 0060 0a6a 0545','F':'000a 0060 0545','G':'6161 5010 0109 1a5a 6966 6636','H':'000a 606a 0565','I':'303a 1050 1a5a','J':'6069 5a1a 0908','K':'000a 6005 056a','L':'000a 0a6a','M':'000a 606a 0135 3561','N':'000a 606a 0268','P':'000a 0050 6164 5505','Q':OO+'476a','R':'000a 0050 6164 5505 356a','S':'6161 5010 0104 1555 6669 5a1a 0909','T':'0060 303a','U':'0009 1a5a 6960','V':'0006 063a 3a66 6660','W':'000a 606a 0935 3569','X':'006a 600a','Y':'0034 6034 343a','Z':'0060 600a 0a6a','-':'1555','_':'0a6a','.':'393a 494a',':':'3333 3737','>':'1155 5519','+':'3238 0565','/':'600a',' ':''}
def big(c):
    g=np.zeros((11,7),bool)
    for s in L7[c].split():
        a,b,c_,d=(int(x,16) for x in s);n=max(abs(c_-a),abs(d-b),1)
        for i in range(n+1):g[round(b+(d-b)*i/n),round(a+(c_-a)*i/n)]=1
    return g
THIN={c:[[(int(r,16)>>(3-k))&1 for k in range(4)] for r in v] for c,v in S4.items()}            # single strokes, for the word in the open tab
THIN['V']=[[r>>(4-k)&1 for k in range(5)] for r in (17,17,17,17,10,10,4)]
bold=lambda g:np.pad(g,((0,0),(0,1)))|np.pad(g,((0,0),(1,0)))
LARGE={c:bold(big(c)) for c in L7}
class Page:
    def __init__(s):s.p=np.zeros((H,W),bool)
    def width(s,t,large=0):return len(t)*(9 if large else 6)-(2 if large else 1)
    def text(s,t,x,y,al='L',large=0,inv=0,thin=0):
        w=s.width(t,large);x-={'L':0,'C':w//2,'R':w}[al];h=11 if large else 7
        if inv:s.p[y-1:y+h+1,x-2:x+w+2]=1
        for c in t:
            g=np.array((LARGE if large else THIN if thin else SMALL)[c],bool);a=s.p[y:y+h,x:x+g.shape[1]];a[:]=a&~g if inv else a|g;x+=9 if large else 6
    def fill(s,x,y,w,h,v=1):s.p[y:y+h,x:x+w]=v
    def box(s,x,y,w,h):s.fill(x,y,w,1);s.fill(x,y+h-1,w,1);s.fill(x,y,1,h);s.fill(x+w-1,y,1,h)
    def tab(s,x,w,label,right,on):
        y,h=15,15
        s.fill(x+3,y,w-6,1)
        for k in range(3):s.p[y+2-k+0,x+k]=1;s.p[y+k,x+w-3+k]=1
        s.fill(x,y+2,1,h-2);s.fill(x+w-1,y+2,1,h-2)
        if not on:
            for j in range(y+1,y+h):
                for i in range(x+1,x+w-1):
                    if (i+j)%5==0 and i-x+j-y>2 and x+w-1-i+j-y>2:s.p[j,i]=1
            s.fill(x,y+h-1,w,1)
            s.fill(x+4,y+4,s.width(label)+4,9,0)
            if right:s.fill(x+w-6-s.width(right)-2,y+4,s.width(right)+4,9,0)
        s.text(label,x+6,y+5,inv=on,thin=on)
        if right:s.text(right,x+w-6,y+5,'R')
    def frame(s,clock='14:33:06',focus=0,tabs=1,pt=('PT','PT')):
        s.text('XB:OFF',6,4);s.text(clock,116,4,'C');s.fill(199,3,26,9);s.fill(225,5,2,5)
        s.fill(5,30,1,66);s.fill(226,30,1,66);s.fill(5,96,222,1)
        if tabs:
            s.fill(5,29,222,1);T=((5,84),(90,84),(175,38))
            for i,(x,w) in enumerate(T):
                if i==focus:s.fill(x+1,29,w-2,1,0)
                s.tab(x,w,('VULOS','VULOS','MM')[i],(pt[0],pt[1],'')[i],i==focus)
        else:s.fill(5,15,222,1);s.fill(5,15,1,16);s.fill(226,15,1,16)
    def soft(s,l,r,msg,msg2=''):
        for x,t in ((7,l),(184,r)):s.box(x,105,41,15);s.fill(x,105,2,15);s.text(t,x+21,109,'C')
        s.fill(54,96,1,31);s.fill(177,96,1,31);s.fill(54,127,124,1);s.text(msg,116,102 if msg2 else 108,'C')
        if msg2:s.text(msg2,116,114,'C')
    def arrows(s,x,y,kind):
        for k in range(4):s.fill(x+3-k,y+k,1+2*k,1) if kind!='rx' else s.fill(x+k,y+5+k,7-2*k,1)
        s.fill(x+2,y+4,3,5) if kind!='rx' else s.fill(x+2,y,3,5)
def home(focus=0,ear='B',vol=.5,ch='01-FMLOSVOC01',vals=('LOS','VOC','FM','---','--'),sig=0,kind=None,msg='FP',pt=('PT','PT'),clock='14:33:06',tone='TON -----'):
    s=Page();s.frame(clock,focus,pt=pt);s.text(ear+' VOL',10,35);s.box(44,34,32,9);s.fill(45,35,round(30*vol),7);s.text('VULOS '+tone,82,35)
    s.text(ch,10,48,large=1);s.box(177,48,44,11)
    if kind:s.arrows(166,49,kind);s.fill(179,50,round(40*sig),7)
    for c,v,l in zip((30,74,118,163,205),vals,('TYPE','TRF','MOD','CHAN','KEY')):s.text(v,c,65,'C',1);s.text(l,c,82,'C')
    s.soft('M1','M2',msg);return s
def listing(title,items,cur,first,total,note):
    s=Page();s.frame(tabs=0);s.fill(6,16,220,11);s.text(title,10,18,inv=1);s.text(f'{cur+1}/{total}',222,18,'R',inv=1)
    for i,(a,v) in enumerate(items):
        y=31+i*13;on=first+i==cur
        if on:s.fill(8,y-2,209,11)
        for t,x,al in ((a,12,'L'),(v,213,'R')):
            if t:s.text(t,x,y,al,inv=on)
    s.fill(221,29,1,64);h=max(8,64*5//total);s.fill(220,29+(64-h)*first//max(1,total-5),3,h);s.soft('BACK','SELECT',note);return s
def edit():
    s=Page();s.frame(tabs=0);s.fill(6,16,220,11);s.text('PGM 01  RX FREQ',10,18,inv=1)
    s.text('NOW',12,35);s.text('30.00000 MHZ',52,35);s.text('NEW',12,54);s.text('46.5',52,51,large=1);s.fill(88,62,8,2);s.text('MHZ',170,54)
    s.text('+ FOR POINT   CLR TO ERASE',116,80,'C');s.soft('BACK','SAVE','M1','30-88 118-174');return s
PAGES={'home':home(),'rx':home(1,'R',.75,'07-PLT NET',sig=.72,kind='rx',vals=('LOS','VOC','FM','---','04'),pt=('PT','CT'),msg='PRE 7',tone='SQL -----'),
 'options':listing('OPTIONS',(('AUDIO','BOTH'),('TX POWER','5 W'),('DISPLAY','HIGH'),('LOCK KEYPAD',''),('BAND LIMITS','OFF')),1,0,6,'M1'),'edit':edit()}
def png(p,d):
    d=np.round(np.clip(d,0,1)*255).astype('u1');h,w,c=d.shape;k=lambda t,y:struct.pack('>I',len(y))+t+y+struct.pack('>I',zlib.crc32(t+y));p.write_bytes(b'\x89PNG\r\n\x1a\n'+k(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+k(b'IDAT',zlib.compress(b''.join(b'\0'+x.tobytes() for x in d),6))+k(b'IEND',b''))
def glass(p,light,Q=8):
    """Dark dots just above a grey reflector: thin gaps between them and a soft short shadow below."""
    ink=np.kron(p,np.ones((Q,Q)));g=np.ones(Q);g[-1]=.45;g=np.outer(g,g);ink=ink*np.tile(g,(H,W))
    sh=sum(np.roll(ink,(3+i,2+j),(0,1)) for i in range(-1,2) for j in range(-1,2))/9
    y,x=np.mgrid[0:H*Q,0:W*Q];u=x/(W*Q)*2-1;v=y/(H*Q)*2-1
    back=1-.10*u**2-.10*v**2+.05*v;r=np.random.default_rng(163);back=back*(1+.012*r.standard_normal((H,W)).repeat(Q,0).repeat(Q,1))
    c,lv={'off':((.47,.50,.455),1),'low':((.60,.64,.575),1),'high':((.79,.83,.755),1)}[light]
    b=back[...,None]*np.array(c)*lv;cell=1-.05*(1-np.tile(np.where(g<1,0,1),(H,W)));b=b*cell[...,None]
    b=b*(1-.16*sh[...,None]);k=np.array((.105,.115,.12));return b*(1-.88*ink[...,None])+k*.88*ink[...,None]
if __name__=='__main__':
    for n,s in PAGES.items():
        png(OUT/f'{n}.png',np.repeat((~s.p)[...,None],3,2).astype(float))
        for l in (('off','low','high') if n=='home' else ('high',)):png(OUT/f'{n}_glass_{l}.png',glass(s.p,l))
    print('pages',list(PAGES))
