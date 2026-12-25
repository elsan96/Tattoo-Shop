"""Six adult customers built with MPFB (MakeHuman for Blender, CC0 output), rigged to Unreal bone names, plus shared animations.
Run: BLENDER_USER_RESOURCES=<profile with MPFB> blender -b --python build_people.py -- <index>"""
import bpy,sys,os,json,math,shutil
from mathutils import Matrix,Vector,Quaternion
bpy.ops.preferences.addon_enable(module='bl_ext.user_default.mpfb')
from bl_ext.user_default.mpfb.services.humanservice import HumanService as HS
from bl_ext.user_default.mpfb.services.targetservice import TargetService as TS
from bl_ext.user_default.mpfb.services.locationservice import LocationService as LS
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.abspath(os.path.join(HERE,'..','Export','People')); D=LS.get_user_data()
I=int(sys.argv[sys.argv.index('--')+1])
# gender, age (0.5 = 25 years), muscle, weight, height, race, skin, hair, outfit, shoes, eyes, hair tint, cloth tint
P=[(1,.55,.62,.45,.60,'caucasian','young_caucasian_male','cortu_short_messy_hair','male_casualsuit04','toigo_ankle_boots_male','brown',None,(.17,.17,.20)),
   (0,.52,.50,.45,.50,'caucasian','young_caucasian_female','toigo_blunt_bob_with_bangs','female_casualsuit01','shoes04','green',(.75,.05,.30),(.16,.16,.19)),
   (1,.56,.70,.50,.62,'african','young_african_male','short04','male_casualsuit06','shoes01','brown',None,(.19,.035,.045)),
   (0,.64,.52,.52,.60,'asian','young_asian_female','ponytail01','female_casualsuit01','shoes04','brown',None,(.05,.22,.24)),
   (1,.68,.52,.62,.55,'caucasian','middleage_caucasian_male','short02','male_casualsuit02','shoes04','blue',None,(.15,.20,.15)),
   (0,.54,.55,.55,.55,'african','young_african_female','afro01','female_casualsuit01','shoes01','brown',None,(.26,.05,.32))][I]
g,age,mus,wt,ht,race,skin,hair,cloth,shoe,eye,htint,ctint=P
bpy.ops.wm.read_homefile(use_empty=True,use_factory_startup=False) if False else [bpy.data.objects.remove(o) for o in list(bpy.data.objects)]
m=TS.get_default_macro_info_dict(); m.update(gender=g,age=age,muscle=mus,weight=wt,height=ht,proportions=.65); m['race']={k:float(k==race) for k in('asian','caucasian','african')}
b=HS.create_human(macro_detail_dict=m); rig=HS.add_builtin_rig(b,'game_engine')
def f(*a): 
    d=os.path.join(D,*a); x=[n for n in os.listdir(d) if n.endswith('.mhclo')]; return os.path.join(d,x[0])
def add(kind,path): return HS.add_mhclo_asset(path,b,asset_type=kind,subdiv_levels=0,material_type='MAKESKIN')
parts={'Body':b,'Clothes':add('Clothes',f('clothes',cloth)),'Shoes':add('Clothes',f('clothes',shoe)),'Hair':add('Hair',f('hair',hair)),'Eyes':add('Eyes',f('eyes','high-poly')),'Brows':add('Eyebrows',f('eyebrows','eyebrow00%d'%(I+1))),'Lashes':add('Eyelashes',f('eyelashes','eyelashes01')),'Teeth':add('Teeth',f('teeth','teeth_base'))}
def tex(d,*key):
    for n in sorted(os.listdir(d)):
        l=n.lower()
        if l.endswith(('.png','.jpg','.jpeg','.tif')) and any(k in l for k in key) : return os.path.join(d,n)
def diffuse(d):
    t=tex(d,'diffuse','diff')
    if t: return t
    c=[n for n in sorted(os.listdir(d)) if n.lower().endswith(('.png','.jpg')) and not any(k in n.lower() for k in('norm','spec','ao','bump','disp'))]; return os.path.join(d,c[0]) if c else None
src={'Body':os.path.join(D,'skins',skin),'Clothes':os.path.join(D,'clothes',cloth),'Shoes':os.path.join(D,'clothes',shoe),'Hair':os.path.join(D,'hair',hair),'Brows':os.path.join(D,'eyebrows','eyebrow00%d'%(I+1)),'Lashes':os.path.join(D,'eyelashes','eyelashes01'),'Teeth':os.path.join(D,'teeth','teeth_base')}
man={}
for k,o in parts.items():
    if k=='Eyes': df=os.path.join(D,'eyes','materials',eye+'_eye.png'); nm=None
    else: df=diffuse(src[k]); nm=tex(src[k],'normal','norm') if k!='Hair' else None
    name=f'M_Person{I}_{k}'; mt=bpy.data.materials.new(name); nt=mt.node_tree; bs=nt.nodes['Principled BSDF']
    bs.inputs['Roughness'].default_value={'Body':.48,'Eyes':.08,'Hair':.55,'Teeth':.25,'Shoes':.42}.get(k,.8)
    alpha=k in('Hair','Brows','Lashes'); e={'alpha':alpha,'rough':bs.inputs['Roughness'].default_value,'tint':htint if k in('Hair',) else ctint if k=='Clothes' else None,'kind':k}
    if df:
        t=f'T_Person{I}_{k}_D'+os.path.splitext(df)[1]; shutil.copy(df,os.path.join(OUT,t)); e['D']=t
        n=nt.nodes.new('ShaderNodeTexImage'); n.image=bpy.data.images.load(os.path.join(OUT,t)); src_c=n.outputs[0]
        if e['tint']:
            bw=nt.nodes.new('ShaderNodeRGBToBW'); nt.links.new(src_c,bw.inputs[0]); mx=nt.nodes.new('ShaderNodeVectorMath'); mx.operation='SCALE'; mx.inputs[0].default_value=[c*2.6 for c in e['tint']]; nt.links.new(bw.outputs[0],mx.inputs['Scale']); src_c=mx.outputs[0]
        nt.links.new(src_c,bs.inputs['Base Color'])
        if alpha: nt.links.new(n.outputs[1],bs.inputs['Alpha'])
    if nm:
        t=f'T_Person{I}_{k}_N'+os.path.splitext(nm)[1]; shutil.copy(nm,os.path.join(OUT,t)); e['N']=t
        n=nt.nodes.new('ShaderNodeTexImage'); n.image=bpy.data.images.load(os.path.join(OUT,t)); n.image.colorspace_settings.name='Non-Color'; q=nt.nodes.new('ShaderNodeNormalMap'); nt.links.new(n.outputs[0],q.inputs['Color']); nt.links.new(q.outputs[0],bs.inputs['Normal'])
    if k=='Body': bs.inputs['Subsurface Weight'].default_value=.12; bs.inputs['Subsurface Radius'].default_value=(.02,.008,.004)
    o.data.materials.clear(); o.data.materials.append(mt); [setattr(p,'material_index',0) for p in o.data.polygons]; man[name]=e
# bake shape keys and masks (helpers and skin hidden under clothes), keep the armature, then join
for o in parts.values():
    bpy.context.view_layer.objects.active=o; bpy.ops.object.select_all(action='DESELECT'); o.select_set(True)
    if o.data.shape_keys: bpy.ops.object.shape_key_remove(all=True,apply_mix=True)
    for md in list(o.modifiers):
        if md.type!='ARMATURE':
            try: bpy.ops.object.modifier_apply(modifier=md.name)
            except RuntimeError as ex: print('MOD',o.name,md.name,ex); o.modifiers.remove(md)
    if not any(x.type=='ARMATURE' for x in o.modifiers): x=o.modifiers.new('Armature','ARMATURE'); x.object=rig
    if o.data.uv_layers: o.data.uv_layers[0].name='UVMap'
    for v in o.data.uv_layers[1:]: pass
bn={x.name for x in rig.data.bones}
for o in parts.values():
    for vg in list(o.vertex_groups):
        if vg.name not in bn: o.vertex_groups.remove(vg)
bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in parts.values()]; bpy.context.view_layer.objects.active=b; bpy.ops.object.join()
b.name=f'SK_Person{I}'; b.data.name=b.name; [setattr(p,'use_smooth',True) for p in b.data.polygons]; rig.name='Armature'
bad=sum(1 for v in b.data.vertices if not v.groups); print('PERSON',I,'tris',sum(len(p.vertices)-2 for p in b.data.polygons),'unweighted',bad,'height',round(b.dimensions.z,2))

# ---------------------------------------------------------------- animations: rotate bones about character-space axes
for pb in rig.pose.bones: pb.rotation_mode='QUATERNION'
def rot(name,x=0,y=0,z=0):
    pb=rig.pose.bones[name]; R=pb.bone.matrix_local.to_3x3().to_quaternion(); q=Quaternion((0,0,1),math.radians(z))@Quaternion((0,1,0),math.radians(y))@Quaternion((1,0,0),math.radians(x)); pb.rotation_quaternion=R.inverted()@q@R
def shift(x,y,z): pb=rig.pose.bones['pelvis']; pb.location=pb.bone.matrix_local.to_3x3().inverted()@Vector((x,y,z))
hip=rig.data.bones['pelvis'].head_local.z
def turned(name):   # how far a bone is turned from its rest pose, in body space
    q=Quaternion(); c=[]; b=rig.data.bones[name] if name else None
    while b: c.append(b); b=b.parent
    for b in reversed(c): R=b.matrix_local.to_quaternion(); q=q@R@rig.pose.bones[b.name].rotation_quaternion@R.inverted()
    return q
def aim(name,d,twist=0):   # points a bone in a direction of the body's space; set its parents first
    pb=rig.pose.bones[name]; b=pb.bone; R=b.matrix_local.to_quaternion(); r=(b.tail_local-b.head_local).normalized(); d=(turned(b.parent.name).inverted()@Vector(d)).normalized(); pb.rotation_quaternion=R.inverted()@Quaternion(d,math.radians(twist))@r.rotation_difference(d)@R
def arm(s,up,low,hand=None,frame=None):   # directions for the left arm; the right one is mirrored
    k=1 if s=='_l' else -1; q=turned(frame) if frame else Quaternion()
    for n,d in (('upperarm',up),('lowerarm',low),('hand',hand or low)): aim(n+s,q@Vector((d[0]*k,d[1],d[2])))
    hd=(q@Vector(((hand or low)[0]*k,)+tuple((hand or low)[1:]))).normalized()
    for f,w in (('index',.62),('middle',.6),('ring',.68),('pinky',.72),('thumb',.35)):   # relaxed fingers, not spread
        b=rig.data.bones.get(f+'_01'+s)
        if b: aim(b.name,(turned(b.parent.name)@(b.tail_local-b.head_local).normalized()).lerp(hd,w))
def hang(s,sw=0,bend=9):   # straight down beside the body; sw is the swing to the front in degrees
    a=math.radians(sw); e=math.radians(sw+bend); arm(s,(.17,-math.sin(a)+.02,-math.cos(a)),(.035,-math.sin(e),-math.cos(e)),(-.03,-math.sin(e+.06),-math.cos(e+.06)))
S=lambda p:math.sin(2*math.pi*p)
def idle(p): shift(0,0,-.004+.003*S(p)); rot('spine_02',x=1.2*S(p)); rot('head',x=-1*S(p),z=5*S(p*1)); [rot('thigh'+a,y=5*k) for a,k in(('_l',1),('_r',-1))]; [hang(a,1.2*S(p),8) for a in('_l','_r')]
def walk(p):
    shift(0,0,-.018+.016*math.cos(4*math.pi*p)); rot('pelvis',z=5*S(p)); rot('spine_03',z=-9*S(p),x=3)
    for s,k in(('_l',0),('_r',.5)):
        q=p+k; rot('thigh'+s,x=-(4+24*S(q)),y=6 if s=='_l' else -6); rot('calf'+s,x=8+42*max(0,S(q+.17-.42))**1.2 if S(q+.17-.42)>0 else 8); rot('foot'+s,x=-6+12*S(q-.2))
    hang('_l',-19*S(p)+3,13-7*S(p)); hang('_r',19*S(p)+3,13+7*S(p))
def sit(p):
    shift(0,.02,.50-hip); rot('pelvis',x=-8); rot('spine_02',x=6+1*S(p)); rot('head',x=2,z=9*S(p))
    for s,k in(('_l',1),('_r',-1)): rot('thigh'+s,x=-80,z=-5*k); rot('calf'+s,x=84); rot('foot'+s,x=0)
    [arm(a,(.24,-.38,-1),(-.10,-1,-.30),(-.12,-1,-.22)) for a in('_l','_r')]
def lie(p):
    shift(0,.13,.70-hip); rot('pelvis',x=-36); rot('spine_02',x=1.5*S(p)); rot('head',x=14,z=4*S(p))
    for s,k in(('_l',1),('_r',-1)): rot('thigh'+s,x=-39,z=-6*k); rot('calf'+s,x=8); rot('foot'+s,x=12)
    [arm(a,(.24,.0,-1),(.06,-.12,-1),None,'spine_03') for a in('_l','_r')]
def work(p):
    shift(0,0,-.03); rot('pelvis',x=10); rot('spine_01',x=9); rot('spine_03',x=9); rot('neck_01',x=10); rot('head',x=9+1*S(p))
    for s in('_l','_r'): rot('thigh'+s,x=-20,y=4 if s=='_l' else -4); rot('calf'+s,x=14); rot('foot'+s,x=-4)
    rot('upperarm_l',x=-30,y=30); rot('lowerarm_l',x=-14,z=-44); rot('upperarm_r',x=-32+2*S(p*2),y=-30); rot('lowerarm_r',x=-18+3*S(p*3),z=44)
AN={'Idle':(idle,90),'Walk':(walk,32),'Sit':(sit,100),'Lie':(lie,90),'Work':(work,60)}
def clear():
    for pb in rig.pose.bones: pb.rotation_quaternion=(1,0,0,0); pb.location=(0,0,0)
bpy.context.scene.render.fps=30
def export(name,anim): bpy.ops.export_scene.fbx(filepath=os.path.join(OUT,name+'.fbx'),use_selection=True,object_types={'ARMATURE'} if anim else {'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=anim,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_simplify_factor=0,mesh_smooth_type='FACE',use_armature_deform_only=False)
clear(); bpy.ops.object.select_all(action='DESELECT'); b.select_set(True); rig.select_set(True); bpy.context.view_layer.objects.active=rig; export(f'SK_Person{I}',False)
json.dump(man,open(os.path.join(OUT,f'person{I}.json'),'w'),indent=1)
if I==0:
    for n,(fn,L) in AN.items():
        rig.animation_data_clear(); clear(); sc=bpy.context.scene; sc.frame_start=0; sc.frame_end=L
        for fr in range(0,L+1,2):
            clear(); fn(fr/L)
            for pb in rig.pose.bones: pb.keyframe_insert('rotation_quaternion',frame=fr)
            rig.pose.bones['pelvis'].keyframe_insert('location',frame=fr)
        bpy.ops.object.select_all(action='DESELECT'); rig.select_set(True); export('A_'+n,True)
    rig.animation_data_clear()
# preview: poses side by side
dg=bpy.context.evaluated_depsgraph_get(); i=0; poses=list(AN.items()) if I==0 else [('Idle',AN['Idle'])]
for n,(fn,L) in poses:
    clear(); fn(.25); bpy.context.view_layer.update(); dg.update(); e=bpy.data.objects.new(f'V{I}_{n}',bpy.data.meshes.new_from_object(b.evaluated_get(dg))); bpy.context.collection.objects.link(e); e.location.x=i*1.3; i+=1
clear(); bpy.data.objects.remove(b); bpy.data.objects.remove(rig); bpy.ops.file.make_paths_absolute() if False else None
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE,f'Person{I}_preview.blend')); print('DONE',I)
