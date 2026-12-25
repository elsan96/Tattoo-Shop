import bpy,sys,math,os
from mathutils import Vector
HERE=os.path.dirname(os.path.abspath(__file__))
which,out=sys.argv[sys.argv.index('--')+1:][:2]
s=bpy.context.scene; s.render.engine='BLENDER_EEVEE'; s.render.resolution_x=1800; s.render.resolution_y=1000
s.world=bpy.data.worlds.new('w'); s.world.node_tree.nodes['Background'].inputs[0].default_value=(.35,.38,.45,1); s.world.node_tree.nodes['Background'].inputs[1].default_value=.7
obs=[o for o in s.objects if o.type=='MESH']
small=lambda o:o.location.y<-2
obs=[o for o in obs if which in('all','chars') or small(o)==(which=='small')]
for o in s.objects:
    if o.type=='MESH' and o not in obs: o.hide_render=True
P=[o.matrix_world@Vector(c) for o in obs for c in o.bound_box]
lo=Vector([min(p[i] for p in P) for i in range(3)]); hi=Vector([max(p[i] for p in P) for i in range(3)]); c=(lo+hi)/2; size=(hi-lo).length
bpy.ops.mesh.primitive_plane_add(size=size*6,location=(c.x,c.y,-.002)); pm=bpy.data.materials.new('floor'); pm.node_tree.nodes['Principled BSDF'].inputs[0].default_value=(.25,.25,.27,1); bpy.context.object.data.materials.append(pm)
l=bpy.data.lights.new('s','SUN'); l.energy=3.5; l.angle=.2; lo_=bpy.data.objects.new('s',l); lo_.rotation_euler=(.7,.25,.5); s.collection.objects.link(lo_)
cam=bpy.data.cameras.new('c'); cam.type='ORTHO'; co=bpy.data.objects.new('c',cam); s.collection.objects.link(co); s.camera=co
d=Vector((.15,-1,.72 if which!='chars' else .15)).normalized(); co.location=c+d*size*2; co.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); cam.clip_end=size*10
inv=co.rotation_euler.to_matrix().transposed(); q=[inv@(p-c) for p in P]
w=max(abs(p.x) for p in q)*2; h=max(abs(p.y) for p in q)*2; cam.ortho_scale=max(w,h*1.8)*1.05
s.view_settings.view_transform='AgX'; s.render.filepath=out; bpy.ops.render.render(write_still=True)
