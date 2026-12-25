import bpy,os,math
H=os.path.dirname(bpy.data.filepath); sc=bpy.context.scene; sc.render.engine='CYCLES'; sc.cycles.samples=40; sc.cycles.use_denoising=True
p=bpy.context.preferences.addons['cycles'].preferences; p.compute_device_type='OPTIX'; p.get_devices(); [setattr(d,'use',d.type!='CPU') for d in p.devices]; sc.cycles.device='GPU'
w=bpy.data.worlds.new('w'); sc.world=w; nt=w.node_tree; e=nt.nodes.new('ShaderNodeTexEnvironment'); e.image=bpy.data.images.load(os.path.join(H,'..','Textures','HDRI_Street.hdr')); nt.links.new(e.outputs[0],nt.nodes['Background'].inputs[0]); nt.nodes['Background'].inputs[1].default_value=1.0
l=bpy.data.lights.new('s','SUN'); l.energy=2; l.angle=.05; o=bpy.data.objects.new('s',l); bpy.context.collection.objects.link(o); o.rotation_euler=(math.radians(50),0,math.radians(35))
sc.render.resolution_x=1200; sc.render.resolution_y=600; sc.view_settings.exposure=.3
for n,loc,rot,lens in(('city_top',(0,-105,75),(48,0,0),32),('city_street',(-3,-5.2,1.7),(88,0,165),22),('city_ink',(-17.5,-9,1.7),(90,0,172),26)):
    c=bpy.data.cameras.new(n); c.lens=lens; c.clip_end=600; o=bpy.data.objects.new(n,c); bpy.context.collection.objects.link(o); o.location=loc; o.rotation_euler=[math.radians(a) for a in rot]; sc.camera=o; sc.render.filepath=os.path.join(H,'..','Preview',n+'.png'); bpy.ops.render.render(write_still=True)
print('PREVIEW OK')
