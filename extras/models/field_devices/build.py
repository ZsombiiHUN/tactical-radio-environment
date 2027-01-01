"""blender -b --factory-startup -P build.py -- rb2|df2|rj1 [draft] [save] [blank] Hero Close Back Plate Icon   (small previews only)"""
import sys,time
from pathlib import Path
H0=Path(__file__).resolve().parent;sys.path[:0]=[str(Path(__file__).resolve().parent),str(Path(__file__).resolve().parent.parent/'prc163')];t0=time.time()
args=sys.argv[sys.argv.index('--')+1:];NAME=next(a for a in args if a in('rb2','df2','rj1'));M=__import__(NAME)
from sculpt import *;globals().update({k:v for k,v in vars(M).items() if k[0]!='_'})
print('CHECK built',round(time.time()-t0,1),'s',sum(len(o.data.polygons) for o in S.objects if o.type=='MESH'),'faces')
S.render.engine='CYCLES';c=S.cycles;c.samples=14 if DRAFT else 28;c.use_denoising=True;c.max_bounces=6;c.sample_clamp_indirect=5;c.use_adaptive_sampling=True;c.adaptive_threshold=.03
S.view_settings.view_transform='AgX';S.view_settings.look='AgX - Medium High Contrast';group('90   /   Photograph')
S.world=b.data.worlds.new('Room');S.world.use_nodes=True;t=S.world.node_tree;e=t.nodes.new('ShaderNodeTexEnvironment');sky=root/'env'/'sky.hdr'                     # any outdoor HDR; a plain grey room without it
if sky.exists():e.image=b.data.images.load(str(sky))
else:e.image=b.data.images.new('Plain room',8,4,float_buffer=True);e.image.pixels[:]=[.55,.58,.62,1]*32
mp=t.nodes.new('ShaderNodeMapping');mp.inputs['Rotation'].default_value=(0,0,rad(65));tc=t.nodes.new('ShaderNodeTexCoord');bg=t.nodes['Background']
t.links.new(tc.outputs['Generated'],mp.inputs[0]);t.links.new(mp.outputs[0],e.inputs[0]);t.links.new(e.outputs[0],bg.inputs[0]);NIGHT='night' in sys.argv;DIM=.07 if NIGHT else 1;bg.inputs[1].default_value=.32*DIM
def light(p_,tg,e_,w_,h_):
    d=b.data.lights.new('Soft box','AREA');d.energy=e_*DIM;d.shape='RECTANGLE';d.size=w_;d.size_y=h_;o=obj('Soft box',d,p_);o.rotation_euler=(tr(tg)-o.location).to_track_quat('-Z','Y').to_euler();o.visible_camera=False
g=G('Bench','2E2D2B',.7);k=g.mix(g.map(g.noise(3,7),.3,.7),col('262523'),col('3A3835'));g.ln(k,g.p.inputs['Base Color'])
bench=mesh('Bench',[(-3000,-3000,-2),(3000,-3000,-2),(3000,3000,-2),(-3000,3000,-2)],[(0,1,2,3)],(0,0,0),g.m)
def camera(k,pt,tg,w,h,lens_=0,ortho=0,f=None,stop=14):
    d=b.data.cameras.new(k);d.clip_start=.01;d.clip_end=50;o=obj(k,d,pt);o.rotation_euler=(tr(tg)-o.location).to_track_quat('-Z','Y').to_euler();o['size']=(w,h)
    if ortho:d.type='ORTHO';d.ortho_scale=ortho*.001
    else:d.lens=lens_;d.dof.use_dof=True;d.dof.aperture_fstop=stop;d.dof.focus_distance=(tr(f)-o.location).length
    return o
A=dict(rb2=dict(h=250,c=105,P=(97,150,70)),df2=dict(h=560,c=0,P=None),rj1=dict(h=372,c=118,P=(121,150,95)))[NAME];PLATE=A['P'];m=A['c'];h=A['h']
cams={'Hero':camera('Hero',(330,-800,h/2+190),(4,0,h/2-2),640,1100,80 if h>300 else 100,0,(0,-24,m)),'Close':camera('Close',(70,-330,m+84),(2,-15,m+6),800,1000,62,0,(2,-20,m),16),
 'Back':camera('Back',(-420,760,h/2+180),(0,0,h/2),640,1100,80 if h>300 else 100,0,(0,20,m)),'Top':camera('Top',(-60,-250,m+200),(0,-4,m+50),900,700,80,0,(0,-8,m+56),16),
 'Icon':camera('Icon',(330,-900,h/2+170),(2,0,h/2-1),512,512,0,h*1.07)}
if NAME=='df2':                                                                                         # stands on the grip: from behind, from the side, from the front and by the operator
    bench.location.z=-.1215;cams={'Hero':camera('Hero',(-470,-560,330),(4,112,6),1100,850,78,0,(-20,-20,50),16),'Side':camera('Side',(-1000,138,70),(0,138,4),1300,760,72,0,(-20,100,10),18),
     'Front':camera('Front',(560,800,300),(0,128,6),1100,850,84,0,(20,170,20),16),'Eye':camera('Eye',(0,-430,210),(0,10,50),900,850,66,0,(0,-55,70),12),'Close':camera('Close',(-300,-250,150),(-8,8,44),1100,850,74,0,(-25,-10,40),16),'Icon':camera('Icon',(-900,-40,160),(0,125,-4),512,512,0,480)}
if NAME=='df2':                                                                                         # straight at the display
    at=lambda y:tuple(v*1000 for v in HCL@tr((PANEL[0],y,PANEL[1])));cams['Plate']=camera('Plate',at(-700),at(0),2048,2048,0,PANEL[2])
if PLATE:cams['Plate']=camera('Plate',(0,-700,PLATE[0]+PLATE[2]),(0,0,PLATE[0]),2048,2048,0,PLATE[1])
q=b.context.preferences.addons['cycles'].preferences;q.compute_device_type='HIP';q.get_devices()
for d in q.devices:d.use=d.type=='HIP'
if any(d.use for d in q.devices):S.cycles.device='GPU'
light((-520,-620,640),(0,0,m),14,.5,.7);light((560,-120,420),(0,0,m),4.5,.25,.9);light((180,620,520),(0,0,m),7,.4,.6)
if NAME=='df2':light((-700,500,520),(0,120,20),6,.3,.9);light((420,760,300),(0,150,20),4,.25,.6)
if 'save' in args:b.context.preferences.filepaths.save_version=0;b.ops.wm.save_as_mainfile(filepath=str(H0/''+NAME+'.blend'),compress=True,relative_remap=True)
for k in cams:
    if k not in args:continue
    f=k in('Plate','Icon');S.render.film_transparent=f;bench.hide_render=f;S.render.image_settings.color_mode='RGBA' if f else 'RGB';S.view_settings.exposure=.25 if k=='Icon' else -.3 if f else .3
    S.camera=cams[k];S.render.resolution_x,S.render.resolution_y=[int(v) for v in cams[k]['size']];S.render.resolution_percentage=100
    S.render.filepath=str(H0/'renders'/(('draft-' if DRAFT else '')+NAME+'_'+k+'.png'));b.ops.render.render(write_still=True);print('CHECK rendered',k,S.cycles.device,round(time.time()-t0,1),'s')
