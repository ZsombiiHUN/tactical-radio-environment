"""Game model of the RB-2, DF-2 or RJ-1 from the sculpted one: light mesh, one baked texture set, four detail levels, P3D.

  blender -b --factory-startup -P world.py -- rb2|df2|rj1 blank [size=1024] [mesh] [check]

Everything goes to work/<name>/. Nothing is written to the addon here. Bake, texture and P3D steps follow
extras/models/prc117f/build_world_model.py of TRE.
"""
import sys,time,struct,zlib,subprocess,math,bmesh
from pathlib import Path
sys.path[:0]=[str(Path(__file__).resolve().parent),str(Path(__file__).resolve().parent.parent/'prc163')];t0=time.time()
from sculpt import *
args=sys.argv[sys.argv.index('--')+1:];NAME=next(a for a in args if a in('rb2','df2','rj1'))
assert BLANK,'the game model needs an empty screen: pass blank'
SIZE=int(next((a[5:] for a in args if a.startswith('size=')),'1024'));M=__import__(NAME)
WORK=HERE/'work'/NAME;WORK.mkdir(parents=True,exist_ok=True)
GAME='z\\tre\\addons\\'+('sys_jamming\\data\\' if NAME=='rj1' else 'sys_beacon\\')+NAME;LIE={'rb2':.020,'df2':.019,'rj1':.023}[NAME];MASS={'rb2':.45,'df2':.95,'rj1':2.6}[NAME]
LODS=((1.,1.),(2.,.45),(3.,.2),(4.,.08))
source=[o for o in S.objects if o.type in('MESH','CURVE','FONT')]
say=lambda *a:print('CHECK',*a,f'{time.time()-t0:.0f} s',flush=True)
deps=b.context.evaluated_depsgraph_get
group('95   /   Game mesh')
# ---------------------------------------------------------------- light mesh
def take(o,tris):
    me=b.data.meshes.new_from_object(o.evaluated_get(deps()));me.transform(o.matrix_world);n=b.data.objects.new('low '+o.name,me);parts.C.objects.link(n)
    q=n.modifiers.new('Light','DECIMATE');q.ratio=min(1,tris/max(1,sum(len(p.vertices)-2 for p in me.polygons)));q.use_collapse_triangulate=True
    d=b.data.meshes.new_from_object(n.evaluated_get(deps()));n.modifiers.clear();n.data=d;low.append(n);return n
def raw(name,rings,caps=True):
    n=len(rings[0]);v=[p for r in rings for p in r];f=[(j*n+i,j*n+(i+1)%n,(j+1)*n+(i+1)%n,(j+1)*n+i) for j in range(len(rings)-1) for i in range(n)]
    if caps:f+=[tuple(range(n))[::-1],tuple(range((len(rings)-1)*n,len(rings)*n))]
    o=mesh(name,v,f,(0,0,0),case);low.append(o);return o
def lathe(name,x,y,prof,n=14):return raw('low '+name,[[(x+r*cos(2*pi*k/n),y+r*sin(2*pi*k/n),z) for k in range(n)] for r,z in prof])
low=[]
named=lambda s:[o for o in source if o.name.split('.')[0]==s]
take(named('Case')[0],6200 if NAME=='rj1' else 5200)
if NAME=='rj1':take(named('Battery')[0],1500)
for s,t in (('Rubber cap',420),('Knob',620),('Antenna',520),('Loop antenna',1500),('Lamp',150),('Side key',90),('Test button',160),
            ('Battery catch',160),('Mode switch',560),('Preset knob',420),('Remote socket',420),('Antenna sleeve',300),('Low band blade',420),('Mid band tube',200),('High band stub',420)):
    for o in named(s):take(o,t)
for o in named('Key'):                                                        # chamfered pads on the keypad floor
    c=o.location*1000;w,_,h=[d*1000 for d in o.dimensions];r=[]
    for z_,e in ((.2,0),(-1.7,0),(-2.3,.7)):r.append([(c.x+x,c.y+z_,c.z+y) for x,y in outline(w-2*e,h-2*e,2.1-e,2)])
    raw('low key',r)
T=M.T;cx,cy,tx,ty=dict(rb2=(18,-5.5,-18.5,0),df2=(-22,-1,24,2),rj1=(0,0,-22,10))[NAME]
if NAME=='df2':lathe('connector',cx,cy,[(9.3,T-.5),(9.3,T+1.2),(8.3,T+1.6),(8.3,T+6.4)],18)
if NAME!='rj1':lathe('tnc',tx,ty,[(7.6,T-.5),(7.6,T+1.4),(6.5,T+1.6),(6.5,T+3),(4.9,T+3.2),(4.9,T+9)],14)
if NAME=='rb2':lathe('lamp seat',-1,0,[(6.2,T-.5),(6.2,T+1.4),(5.6,T+1.8)],14);lathe('knob seat',cx,cy,[(9.7,T-.5),(9.7,T+1.1)],16)
elif NAME=='df2':lathe('knob seat',1,-5,[(9.7,T-.5),(9.7,T+1.1)],16)
if NAME=='rj1':
    K_=M.DK;lathe('switch seat',-M.SX,M.SY,[(9.6,K_-.3),(9.6,K_+.9)],18);lathe('preset seat',0,M.PY,[(7,K_-.3),(7,K_+.9)],14);lathe('socket seat',M.SX,M.SY,[(9,K_-.3),(9,K_+1.2)],8)
    for x in M.AX:lathe('tnc',x,M.AY,[(7.4,K_-.3),(7.4,K_+1.4),(6.2,K_+1.6),(6.2,K_+3.4),(4.9,K_+3.6),(4.9,K_+9)],14)
for s in ('Belt clip foot','Belt clip','Clip root'):
    for o in named(s):
        v=[o.matrix_world@v.co*1000 for v in o.data.vertices];lo=[min(p[i] for p in v) for i in range(3)];hi=[max(p[i] for p in v) for i in range(3)]
        raw('low '+s,[[(lo[0],y,lo[2]),(hi[0],y,lo[2]),(hi[0],y,hi[2]),(lo[0],y,hi[2])] for y in (lo[1],hi[1])])
for s in ('Cap tether','Tether loop'):
    for o in named(s):
        d=o.data.copy();d.bevel_resolution=0;d.resolution_u=3;q=b.data.objects.new('low '+s,d);parts.C.objects.link(q);me=b.data.meshes.new_from_object(q.evaluated_get(deps()));b.data.objects.remove(q);n=b.data.objects.new('low '+s,me);parts.C.objects.link(n);low.append(n)
for o in low:
    o.modifiers.clear();o.data.materials.clear()
    for l in list(o.data.uv_layers):o.data.uv_layers.remove(l)
b.ops.object.select_all(action='DESELECT')
for o in low:o.select_set(True)
L1=low[0];b.context.view_layer.objects.active=L1;b.ops.object.join();L1.name='LOD 1'
q=bmesh.new();q.from_mesh(L1.data);bmesh.ops.transform(q,matrix=L1.matrix_world,verts=q.verts);L1.matrix_world=Matrix.Identity(4)
bmesh.ops.remove_doubles(q,verts=q.verts,dist=4e-6);bmesh.ops.triangulate(q,faces=q.faces,ngon_method='BEAUTY')
bmesh.ops.delete(q,geom=[f for f in q.faces if f.calc_area()<1e-11],context='FACES');bmesh.ops.delete(q,geom=[v for v in q.verts if not v.link_faces],context='VERTS')
bmesh.ops.recalc_face_normals(q,faces=q.faces);q.to_mesh(L1.data);q.free()
def flat(o):
    """Large flat faces keep flat shading, only the rounded edges turn. Otherwise the game shows light wedges."""
    o.data.set_sharp_from_angle(angle=rad(60));q=o.modifiers.new('Normals','WEIGHTED_NORMAL');q.keep_sharp=True;q.weight=100;q.mode='FACE_AREA'
    d=b.data.meshes.new_from_object(o.evaluated_get(deps()));o.modifiers.clear();o.data=d
def weigh(o):
    """More texture for the lettered front and keys, less for the antenna and hidden ends."""
    q=bmesh.from_edit_mesh(o.data);u=q.loops.layers.uv.active;todo=dict.fromkeys(q.faces);n=0
    while todo:
        st=[todo.popitem()[0]];isl=[]
        while st:
            f=st.pop();isl.append(f)
            for l in f.loops:
                for m_ in l.edge.link_loops:
                    if m_.face in todo and (l[u].uv-m_.link_loop_next[u].uv).length<1e-6 and (l.link_loop_next[u].uv-m_[u].uv).length<1e-6:todo.pop(m_.face);st.append(m_.face)
        A=sum(f.calc_area() for f in isl);d=sum((f.normal*f.calc_area() for f in isl),V((0,0,0)))/max(A,1e-12);c=sum((f.calc_center_median()*f.calc_area() for f in isl),V((0,0,0)))/max(A,1e-12)
        k=1
        if d.y<-.8 and c.z<M.T*.001 and A>6e-5:k=1.8
        elif c.z>(M.T+22)*.001:k=.65
        elif abs(d.z)>.8 and c.z<.004:k=.5
        if k==1:continue
        n+=k>1;ls=[l for f in isl for l in f.loops];m_=sum((l[u].uv for l in ls),b.app.driver_namespace.get('z') or type(ls[0][u].uv)((0,0)))/len(ls)
        for l in ls:l[u].uv=m_+(l[u].uv-m_)*k
    bmesh.update_edit_mesh(o.data);say('lettered islands',n)
atlas=b.data.materials.new('atlas '+NAME);atlas.use_nodes=True;L1.data.materials.append(atlas)
for p in L1.data.polygons:p.use_smooth=True;p.material_index=0
b.ops.object.select_all(action='DESELECT');L1.select_set(True);b.context.view_layer.objects.active=L1
b.ops.object.mode_set(mode='EDIT');b.ops.mesh.select_all(action='SELECT');b.ops.uv.smart_project(angle_limit=rad(62),island_margin=.0025,area_weight=.2,correct_aspect=True,scale_to_bounds=False)
b.ops.uv.select_all(action='SELECT');b.ops.uv.average_islands_scale();weigh(L1);b.ops.uv.select_all(action='SELECT');b.ops.uv.pack_islands(rotate=True,margin=.0025,shape_method='CONCAVE');b.ops.object.mode_set(mode='OBJECT')
flat(L1)
uv=L1.data.uv_layers.active.data;au=at=0
for p in L1.data.polygons:
    a,c,d=[uv[i].uv for i in p.loop_indices];au+=abs((c-a).cross(d-a))/2;at+=p.area
say('light mesh',len(L1.data.polygons),'triangles, UV use',f'{au:.2f}','pixels per mm',f'{math.sqrt(au/at)*SIZE/1000:.1f}')
lods=[L1]
for k,(res,ratio) in enumerate(LODS[1:]):
    n=b.data.objects.new(f'LOD {res:g}',L1.data.copy());parts.C.objects.link(n);q=n.modifiers.new('Light','DECIMATE');q.ratio=ratio;q.use_collapse_triangulate=True
    d=b.data.meshes.new_from_object(n.evaluated_get(deps()));n.modifiers.clear();n.data=d;flat(n);lods.append(n);n.hide_render=True
say('detail levels',[len(o.data.polygons) for o in lods])
# ---------------------------------------------------------------- bake
def join_source():
    dg=deps();cp=[]
    for o in source:
        me=b.data.meshes.new_from_object(o.evaluated_get(dg),preserve_all_data_layers=True,depsgraph=dg);me.transform(o.matrix_world)
        if o.matrix_world.determinant()<0:me.flip_normals()
        n=b.data.objects.new('Source',me);parts.C.objects.link(n);cp.append(n);o.hide_render=True;o.hide_set(True)
    b.ops.object.select_all(action='DESELECT')
    for o in cp:o.select_set(True)
    b.context.view_layer.objects.active=cp[0];b.ops.object.join();return cp[0]
def emission(kind):
    undo=[]
    for m in b.data.materials:
        if m is atlas or not m.node_tree or 'Principled BSDF' not in m.node_tree.nodes:continue
        N,K=m.node_tree.nodes,m.node_tree.links;sh=N['Principled BSDF'];out=next(n for n in N if n.type=='OUTPUT_MATERIAL');old=out.inputs[0].links[0].from_socket
        li=N.new('ShaderNodeEmission');made=[li]
        def feed(s,t_):
            if s.links:K.new(s.links[0].from_socket,t_)
            else:t_.default_value=s.default_value
        if kind=='colour':
            feed(sh.inputs['Base Color'],li.inputs[0]);mx=old.node
            if mx.type=='MIX_SHADER':                                         # worn print: blend to the plastic below, a bake cannot look through
                bl=N.new('ShaderNodeMixRGB');made.append(bl);K.new(mx.inputs[0].links[0].from_socket,bl.inputs[0]);feed(sh.inputs['Base Color'],bl.inputs[1]);bl.inputs[2].default_value=col('3A3B31');K.new(bl.outputs[0],li.inputs[0])
        else:
            co=N.new('ShaderNodeCombineColor');made.append(co);feed(sh.inputs['Roughness'],co.inputs[0]);feed(sh.inputs['Metallic'],co.inputs[1]);K.new(co.outputs[0],li.inputs[0])
        K.new(li.outputs[0],out.inputs[0]);undo.append((m,old,out,made))
    def back():
        for m,old,out,made in undo:
            m.node_tree.links.new(old,out.inputs[0])
            for n in made:m.node_tree.nodes.remove(n)
    return back
def bake(src):
    S.render.engine='CYCLES';c=S.cycles;c.use_denoising=False;c.use_auto_tile=False
    q=b.context.preferences.addons['cycles'].preferences;q.compute_device_type='HIP';q.get_devices()
    for d in q.devices:d.use=d.type=='HIP'
    if any(d.use for d in q.devices):c.device='GPU'
    b.ops.object.select_all(action='DESELECT');src.select_set(True);L1.select_set(True);b.context.view_layer.objects.active=L1;r={}
    for kind,smp in (('colour',16),('surface',16),('normal',12),('ao',48)):
        im=b.data.images.new(kind,SIZE,SIZE,float_buffer=True);im.colorspace_settings.name='Non-Color';N=atlas.node_tree.nodes;n=N.get('Bake') or N.new('ShaderNodeTexImage');n.name='Bake';n.image=im;N.active=n
        back=emission(kind) if kind in('colour','surface') else None;c.samples=smp
        b.ops.object.bake(type={'normal':'NORMAL','ao':'AO'}.get(kind,'EMIT'),use_selected_to_active=True,use_cage=False,cage_extrusion=.0012,max_ray_distance=.0045,margin=12,margin_type='EXTEND',use_clear=True,**({'normal_space':'TANGENT','normal_g':'POS_Y'} if kind=='normal' else {}))
        if back:back()
        px=np.empty(SIZE*SIZE*4,'f4');im.pixels.foreach_get(px);r[kind]=px.reshape(SIZE,SIZE,4)[::-1,:,:3].copy();b.data.images.remove(im);say('baked',kind,c.device)
    return r
def textures(r):
    colour=np.clip(r['colour'],0,1);rough,met=(np.clip(r['surface'][...,i:i+1],0,1) for i in (0,1));ao=np.clip(r['ao'][...,:1],0,1);n=r['normal']*2-1;n/=np.maximum(np.linalg.norm(n,axis=2,keepdims=True),1e-6);sm=1-rough
    base=colour*(1-.35*met)*(.72+.28*ao);srgb=np.where(base<=.0031308,base*12.92,1.055*np.maximum(base,1e-6)**(1/2.4)-.055)
    spec=np.clip((.10+.55*met*sm+.32*sm**2)*(.4+.6*ao),0,1);one=np.ones_like(ao);J=lambda *c:np.concatenate(c,2)
    return {'co':srgb,'nohq':n*.5+.5,'as':J(one,ao,one),'smdi':J(one,spec,np.clip(.12+.75*sm,0,1))}
def png(path,d):
    d=np.round(np.clip(d,0,1)*255).astype('u1');h,w,c=d.shape;k=lambda t,y:struct.pack('>I',len(y))+t+y+struct.pack('>I',zlib.crc32(t+y))
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+k(b'IHDR',struct.pack('>IIBBBBB',w,h,8,{3:2,4:6}[c],0,0,0))+k(b'IDAT',zlib.compress(b''.join(b'\0'+x.tobytes() for x in d),6))+k(b'IEND',b''))
def swizzle(d):
    at=d.index(b'GGATSFFO');off=struct.unpack_from('<16I',d,at+12);tag=b'GGATZIWS'+struct.pack('<I',4)+bytes((5,4,2,3))
    return d[:at]+tag+d[at:at+12]+struct.pack('<16I',*(o+len(tag) if o else 0 for o in off))+d[at+76:]
def save_textures(r):
    for kind,d in textures(r).items():
        p=WORK/f'{NAME}_{kind}.png';png(p,d);src=p
        if kind=='nohq':
            src=WORK/f'{NAME}_swizzled.png';x,y,z=(d[...,i:i+1] for i in range(3));png(src,np.concatenate((np.zeros_like(x),y,z,1-x),2))
        a=WORK/f'{NAME}_{kind}.paa';a.unlink(missing_ok=True);subprocess.run(['hemtt','utils','paa','convert',src,a],check=True,stdout=subprocess.DEVNULL)
        if kind=='nohq':a.write_bytes(swizzle(a.read_bytes()))
# ---------------------------------------------------------------- P3D. Arma: y up, the front of the handset faces +z, so a dropped one lies screen up.
# The origin is at the base, so a placed one stands on the ground, and LIE behind the middle: the game draws the origin of
# a dropped item 43 mm above the ground, and that puts its back on the ground
class Lod:
    def __init__(s,res):s.res=res;s.points,s.normals,s.faces,s.sharp,s.groups,s.mass=[],[],[],[],{},0
    @staticmethod
    def place(c):return (-c[0],c[2],-c[1]-LIE)
    def write(s,o):
        put=lambda f,*v:o.extend(struct.pack('<'+f,*v));put('4s6I',b'P3DM',28,256,len(s.points),len(s.normals),len(s.faces),0)
        for p in s.points:put('3fI',*p,0)
        for n in s.normals:put('3f',*n)
        for cs,t_,m in s.faces:
            put('I',len(cs))
            for c in cs:put('2I2f',*c)
            o.extend(bytes(16*(4-len(cs))));put('I',0);o.extend(t_.encode()+b'\0'+m.encode()+b'\0')
        o.extend(b'TAGG')
        def tag(n,y):o.extend(b'\1'+n.encode()+b'\0');put('I',len(y));o.extend(y)
        if s.sharp:tag('#SharpEdges#',b''.join(struct.pack('<2I',*e) for e in s.sharp))
        for n,ch in s.groups.items():tag(n,bytes(int(i in ch) for i in range(len(s.points)))+bytes(int(all(c[0] in ch for c in f[0])) for f in s.faces))
        if s.mass:tag('#Mass#',struct.pack(f'<{len(s.points)}f',*[s.mass/len(s.points)]*len(s.points)))
        tag('#EndOfFile#',b'');put('f',s.res)
def visual(o,res,tex=True):
    l=Lod(res);me=o.data;l.points=[l.place(v.co) for v in me.vertices];seen={};u=me.uv_layers.active.data if tex else None
    for p in me.polygons:
        cs=[]
        for li in p.loop_indices:
            n=me.corner_normals[li].vector;k=(round(n.x,5),round(-n.z,5),round(n.y,5));i=seen.setdefault(k,len(seen));a,c=u[li].uv if tex else (0,0);cs.append((me.loops[li].vertex_index,i,a,1-c))
        l.faces.append((cs,GAME+'_co.paa' if tex else '',GAME+'.rvmat' if tex else ''))
    l.normals=list(seen);sh=me.attributes.get('sharp_edge');l.sharp=[tuple(e.vertices) for e,x in zip(me.edges,sh.data) if x.value] if sh else [];return l
def shadow():
    global low;low=[];R_=[]
    for z in (1,M.SEAM,*(() if NAME=='rj1' else (M.KZ-12,M.KZ+14)),M.LZ,M.T-1):
        w=float(M.hw(np.float64(z)))-1;f=float(M.hf(np.float64(z)))-1;R_.append([(x,y+(M.HB-1-f)/2,z) for x,y in outline(2*w,f+M.HB-1,6,1)])
    raw('s',R_)
    if NAME!='rj1':lathe('s',cx,cy,[(7.8,T-3),(7.8,T+16)],8)
    ang=lambda a,r:(tx,ty+r*cos(a),T+42+M.RL+r*sin(a))
    if NAME=='rb2':lathe('s',tx,ty,[(6,T-3),(6,T+28),(3,T+50),(3,T+96)],6)
    elif NAME=='df2':
        lathe('s',1,-5,[(7.5,T-3),(5.8,T+14)],8);lathe('s',tx,ty,[(5.5,T-3),(4,T+41)],6);n=14;v=[];f=[]
        for i in range(n):
            a=2*pi*i/n
            for dx,r in ((-3,M.RL-2),(3,M.RL-2),(3,M.RL+2),(-3,M.RL+2)):x,y,z=ang(a,r);v.append((x+dx,y,z))
            for j in range(4):f.append((i*4+j,i*4+(j+1)%4,((i+1)%n)*4+(j+1)%4,((i+1)%n)*4+j))
        low.append(mesh('s',v,f,(0,0,0),case))
    if NAME=='rj1':
        lathe('s',-M.SX,M.SY,[(8,T-4),(7,T+19)],8);lathe('s',0,M.PY,[(6,T-4),(5,T+14)],8);lathe('s',M.SX,M.SY,[(6.5,T-4),(6.5,T+13)],8)
        for x,r_,h_ in zip(M.AX,(3.4,6,7.6),(168,90,54)):lathe('s',x,M.AY,[(6.5,T-4),(6.5,T+32),(r_,T+36),(r_,T+h_)],6)
    b.ops.object.select_all(action='DESELECT')
    for o in low:o.modifiers.clear();o.select_set(True)
    o=low[0];b.context.view_layer.objects.active=o;b.ops.object.join();q=bmesh.new();q.from_mesh(o.data);bmesh.ops.triangulate(q,faces=q.faces);bmesh.ops.recalc_face_normals(q,faces=q.faces);q.to_mesh(o.data);q.free();o.data.set_sharp_from_angle(angle=0);o.hide_render=True
    l=visual(o,1e4,False);n={}
    for f in l.faces:
        i=[c[0] for c in f[0]]
        for e in zip(i,i[1:]+i[:1]):n[e]=n.get(e,0)+1
    assert all(k==1 and n.get((d,a))==1 for (a,d),k in n.items()),'shadow volume is not closed';return l
def geometry():
    l=Lod(1e13);w=float(M.hw(np.float64(M.LZ)));B_=[((-w,-M.hf(np.float64(M.LZ)),0),(w,M.HB,T))]
    if NAME=='rj1':B_+=[((-30,M.SY-8,T),(30,M.AY+8,T+44)),((M.AX[0]-5,M.AY-5,T+44),(M.AX[0]+5,M.AY+5,T+168)),((M.AX[1]-7,M.AY-7,T+44),(M.AX[2]+8,M.AY+8,T+88))]
    else:B_.append(((tx-6,ty-6,T),(tx+6,ty+6,T+98)) if NAME=='rb2' else ((tx-5,ty-M.RL-5,T+8),(tx+5,ty+M.RL+5,T+46+2*M.RL)))
    l.normals=[(1,0,0),(-1,0,0),(0,0,1),(0,0,-1),(0,-1,0),(0,1,0)]
    for i,bx in enumerate(B_):
        f0=len(l.points)
        for z in (0,1):
            for x,y in ((0,0),(1,0),(1,1),(0,1)):l.points.append(Lod.place([float(bx[p][a])*.001 for a,p in enumerate((x,y,z))]))
        # outward counter-clockwise here, the axis swap mirrors them; normals point inwards
        for ids,n in (((3,2,1,0),5),((4,5,6,7),4),((0,1,5,4),3),((2,3,7,6),2),((1,2,6,5),0),((3,0,4,7),1)):l.faces.append(([(f0+j,n,0.,0.) for j in ids],'',''))
        l.groups[f'Component{i+1:02d}']=set(range(f0,f0+8))
    l.mass=MASS;return l
def contact():
    """Corners of the base."""
    l=Lod(2e15);w=float(M.hw(np.float64(M.LZ)));f=float(M.hf(np.float64(M.LZ)));l.points=[l.place((x*.001,y*.001,z*.001)) for x in(-w,w) for y in(-f,M.HB) for z in(0,)];l.groups['landcontact']=set(range(4));return l
out=[visual(o,r) for o,(r,_) in zip(lods,LODS)]+[shadow(),geometry(),contact()];d=bytearray(struct.pack('<4s2I',b'MLOD',257,len(out)))
for l in out:l.write(d)
(WORK/f'{NAME}.p3d').write_bytes(d);rv=(HERE/'template.rvmat').read_text();(WORK/f'{NAME}.rvmat').write_text(rv.replace('@NAME@',GAME),newline='\n');say('p3d',len(d)//1024,'KB')
if 'mesh' not in args:save_textures(bake(join_source()));say('textures')
b.context.preferences.filepaths.save_version=0
for o in list(S.objects):
    if o not in lods:b.data.objects.remove(o,do_unlink=True)
b.ops.outliner.orphans_purge(do_recursive=True);b.ops.wm.save_as_mainfile(filepath=str(WORK/f'{NAME}_game.blend'),compress=True);say('done')
