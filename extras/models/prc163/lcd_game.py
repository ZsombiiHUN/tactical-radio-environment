"""Game files of the PRC-163 screen, from the letters and pages in lcd.py.
  python lcd_game.py <sys_fonts folder> <sys_prc163 folder> [terminus folder]
Fonts: TRE_LCD (6 x 12 pixel cells) and TRE_LCD_Large (9 x 18), one bitmap per size so a cell is always a whole number of
pixels wide. Letters that lcd.py does not draw (lower case, accents, Cyrillic) come from Terminus.
Pictures: the glass, the dot grid and the printed frames of the pages, drawn on the 232 x 133 pixel grid."""
import sys,struct,zlib,subprocess,tempfile
from pathlib import Path
import numpy as np
import lcd
HERE=Path(__file__).resolve().parent
def write_png(p,d):
    d=np.round(np.clip(d,0,1)*255).astype('u1');h,w,c=d.shape;k=lambda t,y:struct.pack('>I',len(y))+t+y+struct.pack('>I',zlib.crc32(t+y))
    p.write_bytes(b'\x89PNG\r\n\x1a\n'+k(b'IHDR',struct.pack('>IIBBBBB',w,h,8,{3:2,4:6}[c],0,0,0))+k(b'IDAT',zlib.compress(b''.join(b'\0'+x.tobytes() for x in d),6))+k(b'IEND',b''))
def read_png(p):
    d=p.read_bytes();w,h,bits,kind=struct.unpack('>IIBB',d[16:26]);assert bits==8 and kind==6;o=8;z=b''
    while o<len(d):
        n,=struct.unpack('>I',d[o:o+4])
        if d[o+4:o+8]==b'IDAT':z+=d[o+8:o+8+n]
        o+=12+n
    z=zlib.decompress(z);r=np.zeros((h,w*4),int);b=4
    for y in range(h):
        f=z[y*(w*4+1)];l=np.frombuffer(z[y*(w*4+1)+1:(y+1)*(w*4+1)],'u1').astype(int);up=r[y-1] if y else np.zeros(w*4,int)
        if f==0:r[y]=l
        elif f==2:r[y]=(l+up)&255
        else:
            for x in range(w*4):
                a=r[y,x-b] if x>=b else 0;c=up[x-b] if x>=b else 0;u=up[x]
                if f==1:q=a
                elif f==3:q=(a+u)//2
                else:
                    t=a+u-c;pa,pb,pc=abs(t-a),abs(t-u),abs(t-c);q=a if pa<=pb and pa<=pc else u if pb<=pc else c
                r[y,x]=(l[x]+q)&255
    return r.reshape(h,w,4)
def paa(d,out):
    with tempfile.TemporaryDirectory() as t:
        p=Path(t)/(out.stem+'.png');write_png(p,d);out.unlink(missing_ok=True);subprocess.run(['hemtt','utils','paa','convert',str(p),str(out)],check=True,stdout=subprocess.DEVNULL)
def read_font(folder,name):
    """Pages of an Arma font as {character: (bitmap, x, y)}, and the characters of each page."""
    d=(folder/(name+'.fxy')).read_bytes();o=8;pages=[];g={}
    while o<len(d):
        i,_,_,_,n=struct.unpack_from('<H4I',d,o);o+=18;im=read_png(folder/f'{name}-{i:02d}.png')[...,3];cs=[]
        for _ in range(n):
            c,x,y,w,h,xo,yo,_a=struct.unpack_from('<5H3i',d,o);o+=22;cs.append(c);g[c]=(im[y:y+h,x:x+w]>115,xo,yo) if w else (np.zeros((0,0),bool),0,0)
        pages.append(cs)
    return pages,g
def trim(g):
    g=np.asarray(g,bool)
    if not g.any():return g[:0,:0],0,0
    r,c=np.flatnonzero(g.any(1)),np.flatnonzero(g.any(0));return g[r[0]:r[-1]+1,c[0]:c[-1]+1],int(c[0]),int(r[0])
def cover(n,o,s):
    """How much of each output pixel the n source pixels from o on cover, at scale s."""
    a=int(np.floor(o*s));b=int(np.ceil((o+n)*s-1e-9));e=np.arange(a,b)[:,None];k=np.arange(o,o+n)[None]
    return np.clip(np.minimum(e+1,(k+1)*s)-np.maximum(e,k*s),0,1),a
def build_font(out,name,drawn,base,cell,line,top,shift,widen):
    """top: row of the capitals, shift: where Terminus goes in the cell, widen: give Terminus the same double strokes."""
    pages,g=base;G={}
    for c,(m,x,y) in g.items():
        if m.size and widen:m=np.pad(m,((0,0),(0,1)))|np.pad(m,((0,0),(1,0)))
        G[c]=(m,x+shift[0],y+shift[1])
    for ch,m in drawn.items():m,x,y=trim(m);G[ord(ch)]=(m,x,y+top)
    for H in SIZES[name]:
        s=H/line;d=bytearray(b'BIFo'+struct.pack('<2H',0x102,0))
        for i,cs in enumerate(pages,1):
            r={}
            for c in cs:
                m,x,y=G[c]
                if m.size:A,ay=cover(m.shape[0],y,s);B,ax=cover(m.shape[1],x,s);r[c]=(A@m@B.T,ax,ay)
            W=64
            while 1:                                                          # rows of glyphs, two empty pixels around each
                px,py,rh,pos=2,2,0,{}
                for c in sorted(r,key=lambda c:-r[c][0].shape[0]):
                    h,w=r[c][0].shape
                    if px+w+2>W:px,py,rh=2,py+rh+2,0
                    pos[c]=(px,py);px+=w+2;rh=max(rh,h)
                T=32
                while T<py+rh+2:T*=2
                if T<=W:break
                W*=2
            im=np.ones((T,W,4));im[...,3]=0;d+=struct.pack('<H4I',i,H,round(H*(top+(7 if line==12 else 11))/line),0,len(cs))
            for c in cs:
                if c in r:a,ax,ay=r[c];x,y=pos[c];h,w=a.shape;im[y:y+h,x:x+w,3]=a;d+=struct.pack('<5H3i',c,x,y,w,h,ax,ay,H//2)
                else:d+=struct.pack('<5H3i',c,2,2,0,0,-10,-10,H//2)
            paa(im,out/f'{name}{H}-{i:02d}.paa')
        (out/f'{name}{H}.fxy').write_bytes(d)
SIZES={'TRE_LCD':range(12,45,2),'TRE_LCDL':[*range(18,41,2),*range(44,65,4)]}
def frames():
    """What never changes on a page: lines, tabs and stripes. Live text goes on top."""
    r={}
    for f in (0,1):s=lcd.Page();s.frame('',f,pt=('  ','  '));s.box(44,34,32,9);s.box(177,48,44,11);s.soft('','','');r[f'lcd_home{f+1}']=s.p
    s=lcd.Page();s.frame('',tabs=0);s.fill(6,16,220,11);s.soft('','','');r['lcd_page']=s.p
    return r
def resample(p,w,h):
    a,_=cover(p.shape[0],0,h/p.shape[0]);b,_=cover(p.shape[1],0,w/p.shape[1]);return np.clip(a[:h]@p@b[:w].T,0,1)
def main():
    fonts,radio=Path(sys.argv[1])/'TRE_LCD',Path(sys.argv[2])/'data';ter=Path(sys.argv[3]) if len(sys.argv)>3 else HERE/'src_font'
    build_font(fonts,'TRE_LCD',lcd.SMALL,read_font(ter,'TRE_LCD9'),6,12,3,(0,0),False)
    build_font(fonts,'TRE_LCDL',lcd.LARGE,read_font(ter,'TRE_LCDT12'),9,18,3,(0,1),True)
    for n,p in frames().items():
        m=resample(p.astype(float),1024,512);d=np.ones((512,1024,4));d[...,3]=m;paa(d,radio/f'{n}_ca.paa')
    up=lambda k:np.ones((512,1024,4))
    g=lcd.glass(np.zeros((lcd.H,lcd.W)),'high',8);a=np.stack([resample(g[...,i],512,256) for i in range(3)],2)/1.0
    a=a/a.max()*.86;paa(np.concatenate((a,np.ones((256,512,1))),2),radio/'lcd_ca.paa')
    q=8;c=np.zeros((q,q));c[-1]=1;c[:,-1]=1;m=np.tile(c,(lcd.H,lcd.W));m=resample(m,2048,1024);d=np.zeros((1024,2048,4));d[...,:3]=np.array((.66,.69,.63));d[...,3]=m*.30;paa(d,radio/'lcd_grid_ca.paa')
    for k in ('tx','rx'):
        s=lcd.Page();s.arrows(0,0,k);d=np.ones((64,64,4));d[...,3]=np.kron(s.p[:9,:9],np.ones((8,8)))[:64,:64] if 0 else resample(s.p[:9,:9].astype(float),64,64);paa(d,radio/f'dir_{k}_ca.paa')
if __name__=='__main__':main()
