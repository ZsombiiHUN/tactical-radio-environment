"""Small preview of the baked DF-2 as the game gets it: S=check.py bash run.sh df2   -> work/df2/check.png"""
import bpy as b,sys,math
from pathlib import Path
from mathutils import Vector as V
n='df2';H=Path(__file__).resolve().parent;W=H/'work'/n
b.ops.wm.open_mainfile(filepath=str(W/f'{n}_game.blend'));S=b.context.scene
L={o.name:o for o in S.objects if o.name.startswith('LOD')};m=b.data.materials.new('game');m.use_nodes=True;t=m.node_tree;p=t.nodes['Principled BSDF']
def img(k,d):
    q=t.nodes.new('ShaderNodeTexImage');q.image=b.data.images.load(str(W/f'{n}_{k}.png'));q.image.colorspace_settings.name='Non-Color' if d else 'sRGB';return q.outputs[0]
t.links.new(img('co',0),p.inputs['Base Color']);nm=t.nodes.new('ShaderNodeNormalMap');t.links.new(img('nohq',1),nm.inputs['Color']);t.links.new(nm.outputs[0],p.inputs['Normal'])
sp=t.nodes.new('ShaderNodeSeparateColor');t.links.new(img('smdi',1),sp.inputs[0]);iv=t.nodes.new('ShaderNodeMath');iv.operation='SUBTRACT';iv.inputs[0].default_value=1;t.links.new(sp.outputs[2],iv.inputs[1]);t.links.new(iv.outputs[0],p.inputs['Roughness']);t.links.new(sp.outputs[1],p.inputs['Specular IOR Level'])
for o in L.values():o.hide_render=True
for k,a,x,z in (('LOD 1',-30,0,0),('LOD 1',150,.42,0),('LOD 1 folded',0,.86,.17),('LOD 1 folded',160,.86,-.02),('LOD 2',-30,1.3,.17),('LOD 3',-30,1.3,-.02),('LOD 4 folded',-30,.86,-.2),('LOD 4',-30,1.3,-.23)):
    c=b.data.objects.new('copy',L[k].data.copy());S.collection.objects.link(c);c.location=(x,0,z);c.rotation_euler=(0,0,math.radians(a));c.data.materials.clear();c.data.materials.append(m)
    if x==1.3:c.scale=(.62,)*3
S.render.engine='CYCLES';S.cycles.samples=24;S.cycles.use_denoising=True;q=b.context.preferences.addons['cycles'].preferences;q.compute_device_type='HIP';q.get_devices();S.cycles.device='GPU'
S.world=b.data.worlds.new('w');S.world.use_nodes=True;g=S.world.node_tree.nodes['Background'];g.inputs[0].default_value=(.45,.48,.52,1);g.inputs[1].default_value=.55
for e,r in ((3.2,(50,0,-35)),(1.2,(60,0,70)),(1.5,(55,0,170))):
    l=b.data.lights.new('s','SUN');l.energy=e;l.angle=.2;o=b.data.objects.new('s',l);S.collection.objects.link(o);o.rotation_euler=[math.radians(x) for x in r]
d=b.data.cameras.new('c');d.type='ORTHO';d.ortho_scale=1.75;o=b.data.objects.new('c',d);S.collection.objects.link(o);tg=V((.66,0,0));o.location=tg+V((0,-2,.45));o.rotation_euler=(tg-o.location).to_track_quat('-Z','Y').to_euler();S.camera=o
S.render.resolution_x=1900;S.render.resolution_y=720;S.render.filepath=str(W/'check.png');b.ops.render.render(write_still=True);print('CHECK preview')
