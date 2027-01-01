"""Every knob position as a small picture over the panel: S=knobs.py bash run.sh rb2|df2|rj1 blank

blender -b --factory-startup -P build.py -- rb2|df2|rj1 [draft] [save] [blank] Hero Close Back Plate Icon   (small previews only)"""
import sys,time
from pathlib import Path
H0=Path(__file__).resolve().parent;sys.path[:0]=[str(Path(__file__).resolve().parent),str(Path(__file__).resolve().parent.parent/'prc163')];t0=time.time()
args=sys.argv[sys.argv.index('--')+1:];NAME=next(a for a in args if a in('rb2','df2','rj1'));M=__import__(NAME)
from sculpt import *;globals().update({k:v for k,v in vars(M).items() if k[0]!='_'})
print('CHECK built',round(time.time()-t0,1),'s',sum(len(o.data.polygons) for o in S.objects if o.type=='MESH'),'faces')
S.render.engine='CYCLES';c=S.cycles;c.samples=28;c.use_denoising=True;c.max_bounces=6;c.sample_clamp_indirect=5;c.use_adaptive_sampling=True;c.adaptive_threshold=.03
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
if NAME=='df2':at=lambda y:tuple(v*1000 for v in HCL@tr((PANEL[0],y,PANEL[1])));cams['Plate']=camera('Plate',at(-700),at(0),2048,2048,0,PANEL[2]);PLATE=(0,PANEL[2],0);S.render.film_transparent=True
elif PLATE:cams['Plate']=camera('Plate',(0,-700,PLATE[0]+PLATE[2]),(0,0,PLATE[0]),2048,2048,0,PLATE[1])
q=b.context.preferences.addons['cycles'].preferences;q.compute_device_type='HIP';q.get_devices()
for d in q.devices:d.use=d.type=='HIP'
if any(d.use for d in q.devices):S.cycles.device='GPU'
light((-520,-620,640),(0,0,m),14,.5,.7);light((560,-120,420),(0,0,m),4.5,.25,.9);light((180,620,520),(0,0,m),7,.4,.6)
if 'save' in args:b.context.preferences.filepaths.save_version=0;b.ops.wm.save_as_mainfile(filepath=str(H0/''+NAME+'.blend'),compress=True,relative_remap=True)
import json
R=1600;N=256;t=math.atan2(PLATE[2],700);OUT=H0/'work'/'knobs';OUT.mkdir(parents=True,exist_ok=True)   # a 256 pixel square of a 1600 pixel panel
S.render.film_transparent=True;bench.hide_render=True;S.render.image_settings.color_mode='RGBA';S.view_settings.exposure=-.3;S.camera=cams['Plate']
S.render.resolution_x=S.render.resolution_y=R;S.render.resolution_percentage=100;S.render.use_border=S.render.use_crop_to_border=True;S.render.use_persistent_data=True
KNOB_=dict(rb2={'mode':((*M.KNOB,T+8),[-a for a in M.STEPS])} if NAME=='rb2' else {},rj1={'switch':((-21.5,-9.5,M.T+9),[0,-62,-124]),'preset':((0,-10.6,M.T+8),[-k*40 for k in range(5)])} if NAME=='rj1' else {},
 df2={'volume':((DX,-15.4,D1),[a-STEPS[2] for a in STEPS]),'att':((DX,-15.4,D2),[a-STEPS[1] for a in STEPS])} if NAME=='df2' else {})[NAME]
for name,((kx,ky,kz),turn) in KNOB_.items():                                            # the mark of each position comes to the front
    fx=.5+(kx-PANEL[0])*HS/PLATE[1] if NAME=='df2' else .5+kx/PLATE[1];fy=.5-(kz-PANEL[1])*HS/PLATE[1] if NAME=='df2' else .5-(ky*math.sin(t)+(kz-PLATE[0])*math.cos(t))/PLATE[1];x0,y0=round(fx*R-N/2),round(fy*R-N/2)
    r=S.render;e_=.01;r.border_min_x=(x0+e_)/R;r.border_max_x=(x0+N+e_)/R;r.border_max_y=1-(y0-e_)/R;r.border_min_y=1-(y0+N-e_)/R   # Blender cuts off the fraction: a hair more keeps it on the pixel
    home={o:o.matrix_basis.copy() for o in KNOBS[name]};c=tr((kx,ky,0))
    for k,a in enumerate(turn):
        if any(v.startswith('only=') for v in args) and f'only={k}' not in args:continue
        if NAME=='df2':c=tr((kx,ky,kz));M=HCL@Matrix.Translation(c)@Matrix.Rotation(rad(a),4,'Y')@Matrix.Translation(-c)@HCL.inverted()   # clockwise for the operator
        else:M=Matrix.Translation(c)@Matrix.Rotation(rad(a),4,'Z')@Matrix.Translation(-c)
        for o,m0 in home.items():o.matrix_basis=M@m0
        r.filepath=str(OUT/f'{NAME}_{name}_{k}.png');b.ops.render.render(write_still=True)
    print('CHECK knob',NAME,name,'left, top, size',x0/R,y0/R,N/R,round(time.time()-t0,1),'s')
