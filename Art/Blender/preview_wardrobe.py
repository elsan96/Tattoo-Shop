"""Line-up of the creator outfits with hair, women then men, wearing the accessories."""
import bpy,os,json,sys,math
H=os.path.dirname(os.path.abspath(__file__)); bpy.ops.wm.read_factory_settings(use_empty=True); acc={}
with bpy.data.libraries.load(os.path.join(H,'TattooShop_Extras.blend')) as (a,b): b.objects=[n for n in a.objects if n.startswith('SM_A_')]
for o in b.objects: acc[o.name[5:]]=o
def wear(n,p,x,s=1,rz=0): o=bpy.data.objects.new('w'+n,acc[n].data); bpy.context.collection.objects.link(o); o.location=(p[0]+x,p[1],p[2]); o.scale=(s,)*3; o.rotation_euler[2]=rz
for gi,G in enumerate('FM'):
    with bpy.data.libraries.load(os.path.join(H,f'Person{gi}_wardrobe.blend')) as (a,b): b.objects=[n for n in a.objects if n.startswith('V')]
    P=json.load(open(os.path.join(H,'..','Export','Wardrobe',f'wardrobe_{G}.json')))['pierce']; x0=gi*4.2
    for o in b.objects: bpy.context.collection.objects.link(o); o.location.x+=x0
    wear('Glasses',P['eyes']['p'],x0); wear('Septum',P['septum']['p'],x0+1); wear('Choker',P['neckring']['p'],x0+2,P['neckring']['n'][0]/.057); wear('Ring',P['lip']['p'],x0+1); wear('Barbell',P['brow']['p'],x0+1)
bpy.context.view_layer.update(); sc=bpy.context.scene; sc.render.engine='CYCLES'; sc.cycles.samples=48; sc.cycles.use_denoising=True
pr=bpy.context.preferences.addons['cycles'].preferences; pr.compute_device_type='OPTIX'; pr.get_devices(); [setattr(d,'use',d.type!='CPU') for d in pr.devices]; sc.cycles.device='GPU'
w=bpy.data.worlds.new('w'); sc.world=w; w.node_tree.nodes['Background'].inputs[0].default_value=(.35,.36,.4,1); w.node_tree.nodes['Background'].inputs[1].default_value=.6
def cam(loc,rot,lens): c=bpy.data.cameras.new('c'); c.lens=lens; o=bpy.data.objects.new('c',c); bpy.context.collection.objects.link(o); o.location=loc; o.rotation_euler=[math.radians(r) for r in rot]; sc.camera=o
l=bpy.data.lights.new('k','AREA'); l.energy=420; l.size=3; lo=bpy.data.objects.new('k',l); bpy.context.collection.objects.link(lo); lo.location=(1,-4,3.2); lo.rotation_euler=(math.radians(60),0,math.radians(-12))
bpy.ops.mesh.primitive_plane_add(size=40,location=(3,0,0)); sc.render.resolution_x=1600; sc.render.resolution_y=560; O=os.path.join(H,'..','Preview')
cam((3.6,-9.5,1.0),(90,0,0),42); sc.render.filepath=os.path.join(O,'wardrobe.png'); bpy.ops.render.render(write_still=True)
sc.render.resolution_y=620; cam((.5,-2.6,1.52),(90,0,0),50); sc.render.filepath=os.path.join(O,'wardrobe_faces.png'); bpy.ops.render.render(write_still=True); print('PREVIEW OK')
