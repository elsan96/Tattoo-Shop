"""Assembles the shop from layout.json and renders it with Cycles: the look target for Unreal."""
import bpy,json,os,sys,math
from mathutils import Vector
HERE=os.path.dirname(os.path.abspath(__file__)); EX=os.path.join(HERE,'..','Export')
view,out,px,spp=sys.argv[sys.argv.index('--')+1:][:4]; px=int(px)
bpy.ops.wm.read_factory_settings(use_empty=True); s=bpy.context.scene
for f in ('TattooShop_Room.blend','TattooShop_Props.blend'):
    with bpy.data.libraries.load(os.path.join(HERE,f)) as (a,b): b.objects=[n for n in a.objects if n.startswith('SM_')]
src={o.name:o for o in bpy.data.objects}
def put(n,x,y,z=0,yaw=0,sc=1):
    o=src['SM_'+n].copy(); s.collection.objects.link(o); o.location=(x,y,z); o.rotation_euler=(0,0,math.radians(yaw)); o.scale=(sc,)*3; return o
def area(loc,size,e,col,rot=(0,0,0)):
    l=bpy.data.lights.new('a','AREA'); l.size=size; l.energy=e; l.color=col; o=bpy.data.objects.new('a',l); o.location=loc; o.rotation_euler=[math.radians(r) for r in rot]; s.collection.objects.link(o)
def spot(loc,tgt,e,col=(1,.8,.58)):
    l=bpy.data.lights.new('s','SPOT'); l.energy=e; l.color=col; l.spot_size=1.25; l.spot_blend=.7; l.shadow_soft_size=.05; o=bpy.data.objects.new('s',l); o.location=loc; o.rotation_euler=(Vector(tgt)-Vector(loc)).to_track_quat('-Z','Y').to_euler(); s.collection.objects.link(o)
closed=view in('main','front')
for e in json.load(open(os.path.join(EX,'layout.json'))):
    if e['tag'].startswith('wall_') and not closed: continue
    put(e['asset'],e['x'],e['y'],e['z'],e['yaw'])
    x,y,z=e['x'],e['y'],e['z']
    if e['asset']=='CeilingLamp': area((x,y,z-.84),.3,45,(1,.78,.55))
    if e['asset']=='TrackLight':
        for d in (-.7,0,.7): spot((x+d,y-.09,z-.26),(x+d*1.6,y-1.0 if y<1 else y+.2,.6),90)
# stock on shelves and in the case
P=[n[3:] for n in src if n.startswith('SM_P_')]; big=['P_BandTee','P_Beanie','P_CombatBoots','P_AntibacterialSoap','P_SecondSkin','P_Sunscreen','P_SalineSpray','P_StuddedBelt']
k=0
for sy in (.9,2.25):
    for lv in range(4):
        for c in range(4):
            n=big[(lv*2+c//2+(3 if sy>1 else 0))%len(big)]
            put(n,4.72,sy-.42+c*.28,.22+lv*.5,-90+(c*7%9-4)); k+=1
for i in range(9):
    n=['P_HoopRing','P_StudGem','P_Barbell','P_Septum','P_GaugePlug'][i%5]; put(n,4.62,-2.0+i*.125,.785,-90)
for i in range(4): put(['P_SpikedChoker','P_WalletChain','P_StuddedBelt','P_SpikedChoker'][i],4.6,-1.95+i*.3,.52,-90)
s.world=bpy.data.worlds.new('w'); nt=s.world.node_tree; t=nt.nodes.new('ShaderNodeTexEnvironment'); t.image=bpy.data.images.load(os.path.abspath(os.path.join(HERE,'..','Textures','HDRI_Street.hdr')))
nt.links.new(t.outputs[0],nt.nodes['Background'].inputs[0]); nt.nodes['Background'].inputs[1].default_value=.35
for x in (-6,6.5): area((x,-7.85,4.8),.4,260,(1,.72,.42))
area((0,-1.2,3.0),4,70,(1,.86,.7)); area((-2.5,6.4,3.1),1.5,60,(.95,.97,1)); area((2.5,6.4,3.1),1.5,60,(.9,.95,1))
V={'main':((4.3,-3.55,1.75),(-2.2,1.9,1.0),20),'back':((-4.5,3.2,1.8),(3.0,-1.6,.9),20),'front':((1.2,-10.2,1.7),(.2,-4,1.75),24),'piercing':((-.5,4.6,1.7),(-3.4,7.2,.8),20),'laser':((.4,4.6,1.7),(3.4,7.2,.9),20),'chair':((-1.0,.35,1.45),(-2.9,2.4,.75),30)}
p,t,l=V[view]; c=bpy.data.cameras.new('c'); c.lens=l; co=bpy.data.objects.new('c',c); co.location=p; co.rotation_euler=(Vector(t)-Vector(p)).to_track_quat('-Z','Y').to_euler(); s.collection.objects.link(co); s.camera=co
s.render.engine='CYCLES' if 'CYCLES' in [e.identifier for e in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items] or True else ''
pr=bpy.context.preferences.addons['cycles'].preferences
for dt in ('OPTIX','CUDA'):
    try: pr.compute_device_type=dt; pr.get_devices(); break
    except Exception as e: print(dt,e)
for d in pr.devices: d.use=d.type==pr.compute_device_type
s.cycles.device='GPU'; s.cycles.samples=int(spp); s.cycles.use_denoising=True
try: s.cycles.denoiser='OPTIX'
except Exception as e: print(e)
s.cycles.max_bounces=8; s.render.resolution_x=px; s.render.resolution_y=px*9//16; s.view_settings.view_transform='AgX'
try: s.view_settings.look='AgX - Medium High Contrast'
except Exception as e: print(e)
s.render.filepath=os.path.abspath(out); bpy.ops.render.render(write_still=True)
