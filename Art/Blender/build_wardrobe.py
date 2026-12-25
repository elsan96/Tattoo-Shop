"""Modular people for the character creator: per gender 14 outfits (with the body that shows), 6 skins, 8 hairstyles (hairkit.py), 2 hats, 5 animations,
plus where tattoos (UV) and piercings (head space) go.   blender -b --python build_wardrobe.py -- F|M"""
import bpy,sys,os,json,math,shutil
from mathutils import Vector,Quaternion
from mathutils.bvhtree import BVHTree
bpy.ops.preferences.addon_enable(module='bl_ext.user_default.mpfb')
from bl_ext.user_default.mpfb.services.humanservice import HumanService as HS
from bl_ext.user_default.mpfb.services.targetservice import TargetService as TS
from bl_ext.user_default.mpfb.services.locationservice import LocationService as LS
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.abspath(os.path.join(HERE,'..','Export','Wardrobe')); D=LS.get_user_data()
G=sys.argv[sys.argv.index('--')+1]; F=G=='F'
OUTFITS={'F':[('female_casualsuit01','shoes04'),('toigo_basic_tucked_t-shirt','cortu_cargo_pants','shoes04'),('toigo_fisherman_sweater','toigo_wool_pants','shoes01'),('female_elegantsuit01','shoes02'),
    ('punkduck_v_neck_top','punkduck_female_tight_jeans','punkduck_tennis_shoes'),('punkduck_sleeveless_crop_top','elvs_disco_pants_skinny','shoes05'),('drednicolson_short-tail_camo_tee','cortu_jeans_shorts','shoes04'),('toigo_bodice-style_top','toigo_tiered_mini_skirt','scailman_gogo_platform_boots'),('toigo_basic_tucked_t-shirt','toigo_long_full_skirt','toigo_ankle_boots_female'),
    ('punkduck_off-shoulder_long-sleeve_top','elvs_jeans_bootcut','shoes06'),('ews_striped_shirt','punkduck_female_tight_jeans','dressupdoc_maryjane1'),('elvs_ladies_tank1','elvs_gored_elephant_pants','shoes03'),('elvs_hooded_sweat_jacket1','punkduck_female_tight_jeans','punkduck_comfortable_sneakers'),('punkduck_high_neck_crop_top','toigo_harem_pants','culturalibre_sneakers')],
         'M':[('male_casualsuit04','shoes04'),('elvs_crude_t-shirt_male','cortu_cargo_pants','shoes04'),('namuhekam_male_polo_shirt','toigo_wool_pants','shoes01'),('male_worksuit01','shoes04'),
    ('elvs_hooded_sweat_jacket1','punkduck_male_classic_jeans','shoes05'),('elvs_male_muscle_shirt1','elvs_male_trouser_with_chain','shoes03'),('elvs_male_shirt_untucked_bd1','punkduck_male_classic_jeans','shoes05'),('mindfront_knitted_sweater_01','mindfront_male_trousers_2','shoes01'),('elvs_male_shirt_tie_tucked1','elvs_male_trouser','mindfront_shoes_oxford_male'),
    ('toigo_male_suit_3','mindfront_shoes_oxford_male'),('elvs_male_tankshirt1','punkduck_male_classic_jeans','toigo_ankle_boots_male'),('mindfront_lusekofta','elvs_jeans_straight_leg','shoes06'),('male_casualsuit01','shoes04'),('male_casualsuit03','shoes05')]}[G]
HATS=['fedora01','fedora_cocked']; SKINS={'F':['young_caucasian_female','young_asian_female','young_african_female'],'M':['young_caucasian_male','young_asian_male','young_african_male']}[G]
TONES=[(0,(.50,.335,.255)),(1,(.43,.265,.175)),(1,(.32,.18,.108)),(2,(.215,.112,.064)),(2,(.125,.063,.038)),(2,(.062,.034,.024))]   # base texture and average colour (linear), fair to deep
man={'materials':{}}; copied={}
def human():
    m=TS.get_default_macro_info_dict(); m.update(gender=0. if F else 1.,age=.56,muscle=.55 if F else .63,weight=.47,height=.56,proportions=.72,cupsize=.45); m['race']={'asian':.33,'caucasian':.34,'african':.33}
    b=HS.create_human(macro_detail_dict=m); return b,HS.add_builtin_rig(b,'game_engine')
def mh(kind,name):
    d=os.path.join(D,kind,name); return d,os.path.join(d,[n for n in os.listdir(d) if n.endswith('.mhclo')][0])
def images(d):
    im=[n for n in sorted(os.listdir(d)) if n.lower().endswith(('.png','.jpg','.jpeg','.tif'))]; ns=[n for n in im if 'norm' in n.lower()]; bad=('norm','spec','ao.','_ao','bump','disp','rough','metal')
    ds=[n for n in im if 'diff' in n.lower()] or [n for n in im if not any(k in n.lower() for k in bad)]; return ds[0] if ds else None, (ns[0] if ns and 'objnorm' not in ns[0].lower() else None)
def tex(d,n,name):
    k=(d,n); special=name.endswith('Cloth0a_D') or n in('BootsAnkle.png','gogo_boots.png')
    if not special and k in copied: return copied[k]   # the same trousers in several outfits share one file
    t='T_'+name+os.path.splitext(n)[1].lower(); shutil.copy(os.path.join(d,n),os.path.join(OUT,t)); copied[k]=t
    if n in('BootsAnkle.png','gogo_boots.png'): regrade(os.path.join(OUT,t),os.path.join(OUT,t),(.022,.021,.023))   # black leather
    if name.endswith('Cloth0a_D'): band_shirt(os.path.join(OUT,t))
    return t
def regrade(src,dst,target):
    """Moves a texture to a given average colour without losing its detail."""
    import numpy as np; im=bpy.data.images.load(src); w,h=im.size; p=np.empty(w*h*4,np.float32); im.pixels.foreach_get(p); p=p.reshape(-1,4); c=p[:,:3]; L=np.where(c<=.04045,c/12.92,((c+.055)/1.055)**2.4); use=p[:,3]>.5; m=np.median(L[use][::17],0); L=L*(np.array(target)/np.maximum(m,1e-4)); L=np.clip(L,0,1); p[:,:3]=np.where(L<=.0031308,L*12.92,1.055*L**(1/2.4)-.055)
    im.pixels.foreach_set(p.ravel()); im.filepath_raw=dst; im.file_format='PNG'; im.save(); bpy.data.images.remove(im)
def band_shirt(path):
    """Turns the stock T-shirt half of the texture into a black band shirt with a skull print, instead of the MakeHuman logo."""
    import numpy as np; im=bpy.data.images.load(path); w,h=im.size; p=np.empty(w*h*4,dtype=np.float32); im.pixels.foreach_get(p); p=p.reshape(h,w,4)[::-1].copy()   # top row first
    Y,X=np.mgrid[0:h,0:w]; X=X/w; Y=Y/h; shirt=(Y<.44)|((X>.72)&(Y>.56)&(Y<.86)) if F else Y<.40
    r,g,bl=p[...,0],p[...,1],p[...,2]; orange=shirt&(r>bl+.15); cx,cy,R=(.791,.230,.078) if F else (.559,.165,.062); ins=(X-cx)**2+(Y-cy)**2<R*R
    base=.075+.5*np.clip(.3*r+.6*g+.1*bl-.33,-.05,.06); new=np.stack([base,base,base*1.08],-1); new[orange&~ins]=(.42,.04,.07); new[ins]=(.075,.075,.081); p[...,:3]=np.where(shirt[...,None],new,p[...,:3])
    ink=np.zeros((h,w),bool); S=json.load(open(os.path.join(HERE,'..','Export','designs.json')))['Skull']; k=R*1.05; T=.0024
    for st in S:
        pts=[(cx+y*k,cy+x*k) if F else (cx+x*k,cy-y*k) for x,y in st]   # the women's pattern lies on its side, collar to the right
        for (x0,y0),(x1,y1) in zip(pts,pts[1:]):
            n=max(1,int(math.hypot(x1-x0,y1-y0)/.0008))
            for i in range(n+1):
                x,y=x0+(x1-x0)*i/n,y0+(y1-y0)*i/n; q=int(T*w)+1; a,c=int(x*w),int(y*h); sl=(slice(c-q,c+q+1),slice(a-q,a+q+1)); ink[sl]|=(X[sl]-x)**2+(Y[sl]-y)**2<T*T
    p[ink,:3]=(.86,.84,.78); im.pixels.foreach_set(p[::-1].ravel()); im.save(); bpy.data.images.remove(im)
def tuck(inner,outer,r=.022):
    """Pulls the parts of a layer that sit just under or through the clothes back inside them."""
    ov=[outer.matrix_world@v.co for v in outer.data.vertices]; t=BVHTree.FromPolygons(ov,[tuple(p.vertices) for p in outer.data.polygons]); mw=inner.matrix_world; inv=mw.inverted(); N=[v.normal.copy() for v in inner.data.vertices]; k=0
    for v,n in zip(inner.data.vertices,N):
        c=mw@v.co; h=t.ray_cast(c-n*r,n,r+.038)
        if h[0] and h[3]-r-.006<0: v.co=inv@(c+n*(h[3]-r-.006)); k+=1
    return k
def trim(inner,outer):
    """Removes the waistband that a wide top hides, for trousers whose belt loops stick out through it."""
    import bmesh; hem=min((outer.matrix_world@v.co).z for v in outer.data.vertices if abs(v.co.x)<.10); mw=inner.matrix_world; bm=bmesh.new(); bm.from_mesh(inner.data); V=[v for v in bm.verts if (mw@v.co).z>hem+.065]; bmesh.ops.delete(bm,geom=V,context='VERTS'); bm.to_mesh(inner.data); bm.free(); return len(V)
def material(name,df,nm,rough,alpha):
    mt=bpy.data.materials.get(name)
    if mt: return mt
    mt=bpy.data.materials.new(name); nt=mt.node_tree; bs=nt.nodes['Principled BSDF']; bs.inputs['Roughness'].default_value=rough; e=dict(alpha=alpha,rough=rough)
    if df:
        e['D']=df; n=nt.nodes.new('ShaderNodeTexImage'); n.image=bpy.data.images.load(os.path.join(OUT,df),check_existing=True); nt.links.new(n.outputs[0],bs.inputs['Base Color'])
        if alpha: nt.links.new(n.outputs[1],bs.inputs['Alpha'])
        import numpy as np; px=np.empty(n.image.size[0]*n.image.size[1]*4,dtype=np.float32); n.image.pixels.foreach_get(px); p=px.reshape(-1,4)[::53]; p=p[p[:,3]>.5] if alpha else p; c=p[:,:3]; c=np.where(c<=.04045,c/12.92,((c+.055)/1.055)**2.4)
        e['lum']=round(max(.02,float((c@np.array([.2126,.7152,.0722])).mean())),4)
    if nm: e['N']=nm
    man['materials'][name]=e; return mt
def put(o,mt): o.data.materials.clear(); o.data.materials.append(mt); [setattr(p,'material_index',0) for p in o.data.polygons]
def bake(parts,rig):
    bn={x.name for x in rig.data.bones}
    for o in parts:
        bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
        if o.data.shape_keys: bpy.ops.object.shape_key_remove(all=True,apply_mix=True)
        for md in list(o.modifiers):
            if md.type!='ARMATURE': bpy.ops.object.modifier_apply(modifier=md.name)
        if not any(x.type=='ARMATURE' for x in o.modifiers): x=o.modifiers.new('Armature','ARMATURE'); x.object=rig
        if o.data.uv_layers: o.data.uv_layers[0].name='UVMap'
        for vg in list(o.vertex_groups):
            if vg.name not in bn: o.vertex_groups.remove(vg)
        [setattr(p,'use_smooth',True) for p in o.data.polygons]
def export(name,objs,rig,anim=False):
    bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in objs]; rig.select_set(True); bpy.context.view_layer.objects.active=rig
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT,name+'.fbx'),use_selection=True,object_types={'ARMATURE'} if anim else {'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=anim,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_simplify_factor=0,mesh_smooth_type='FACE')
def wipe(): [bpy.data.objects.remove(o) for o in list(bpy.data.objects) if not o.name.startswith('KEEP')]

def landmarks(b,eyes,rig):
    """Runs on the bare, unmasked body."""
    dg=bpy.context.evaluated_depsgraph_get(); me=b.evaluated_get(dg).to_mesh(); me.calc_loop_triangles(); uv=me.uv_layers[0].data; V=[v.co.copy() for v in me.vertices]; T=[tuple(t.vertices) for t in me.loop_triangles]; L=[tuple(t.loops) for t in me.loop_triangles]; bvh=BVHTree.FromPolygons(V,T)
    def cast(o,d): h=bvh.ray_cast(Vector(o),Vector(d).normalized(),1.0); assert h[0],('no hit',o,d); return h
    def patch(o,d,up,half):   # affine map from the design square to UV, from the triangle that was hit
        p,n,i,_=cast(o,d); a,q,c=[V[k] for k in T[i]]; ua,uq,uc=[uv[k].uv.copy() for k in L[i]]; up=(Vector(up)-n*Vector(up).dot(n)).normalized(); side=up.cross(n).normalized()
        e1,e2=q-a,c-a
        def bary(v):   # solve v = s*e1 + t*e2 in the triangle plane
            d11,d12,d22=e1.dot(e1),e1.dot(e2),e2.dot(e2); x,y=v.dot(e1),v.dot(e2); det=d11*d22-d12*d12; return (x*d22-y*d12)/det,(y*d11-x*d12)/det
        s,t=bary(p-a); cen=ua+(uq-ua)*s+(uc-ua)*t
        def dv(v): s,t=bary(v); return (uq-ua)*s+(uc-ua)*t
        ax,ay=dv(side*half),dv(up*half); return dict(c=[cen.x,cen.y],x=[ax.x,ax.y],y=[ay.x,ay.y])
    B=rig.data.bones; out={}
    for s,k in(('l',1),('r',-1)):
        a,e=B['lowerarm_'+s].head_local,B['lowerarm_'+s].tail_local; m=a.lerp(e,.45); up=(a-e).normalized(); n=Vector((k*.9,.0,.55)); n=(n-up*n.dot(up)).normalized(); out['arm_'+s]=patch(m+n*.3,-n,up,.042)
        h=B['hand_'+s].head_local.lerp(B['middle_01_'+s].head_local,.55); up=(B['hand_'+s].head_local-B['middle_01_'+s].head_local).normalized(); n=Vector((k*.75,.15,.65)); n=(n-up*n.dot(up)).normalized(); out['hand_'+s]=patch(h+n*.2,-n,up,.024)
    nk=B['neck_01'].head_local.lerp(B['neck_01'].tail_local,.45); out['neck']=patch(nk+Vector((.3,-.10,0)),(-1,.33,0),(0,0,1),.026)
    ec=[eyes.matrix_world@v.co for v in eyes.data.vertices]; el=sum((p for p in ec if p.x>0),Vector())/max(1,sum(1 for p in ec if p.x>0))
    head=[v for v in V if abs(v.x)<.12 and el.z-.13<v.z<el.z+.2]; tip=min((v for v in head if abs(v.x)<.012 and el.z-.06<v.z<el.z-.01),key=lambda v:v.y)
    front=lambda x,z:cast((x,el.y-.3,z),(0,1,0))
    P={}
    def pin(n,h): P[n]=dict(p=list(h[0]),n=list(h[1]))
    pin('nose',cast((.2,tip.y+.016,tip.z-.004),(-1,0,0))); P['septum']=dict(p=[0,tip.y+.012,tip.z-.012],n=[0,-1,0]); pin('brow',front(el.x+.018,el.z+.017)); pin('lip',front(.013,tip.z-.041))
    for s,k in(('l',1),('r',-1)):
        ear=[v for v in head if v.x*k>.066 and el.z-.055<v.z<el.z+.03]; lobe=min(ear,key=lambda v:v.z); P['ear_'+s]=dict(p=list(lobe+Vector((0,0,.007))),n=[k,0,0])
    top=max(head,key=lambda v:v.z); ring=[v for v in V if el.z+.045<v.z<el.z+.06 and abs(v.x)<.12]
    P['crown']=dict(p=[0,(min(v.y for v in ring)+max(v.y for v in ring))/2,top.z],n=[max(v.x for v in ring),(max(v.y for v in ring)-min(v.y for v in ring))/2,el.z]); P['eyes']=dict(p=[0,min(p.y for p in ec),el.z],n=[el.x,0,0])
    cz=nk.z-(.023 if F else .036); ring=[v for v in V if abs(v.z-cz)<.005 and abs(v.x)<.075]; P['neckring']=dict(p=[0,(min(v.y for v in ring)+max(v.y for v in ring))/2,cz],n=[max(v.x for v in ring),0,0])
    return out,P

[bpy.data.objects.remove(o) for o in list(bpy.data.objects)]
def part(kind,sub,name,b,tag,rough,alpha,own=None):
    d,f=mh(sub,name); o=HS.add_mhclo_asset(f,b,asset_type=kind,subdiv_levels=0,material_type='MAKESKIN'); df,nm=images(own or d)
    put(o,material(f'M_{G}_{tag}',tex(own or d,df,f'{G}_{tag}_D') if df else None,tex(own or d,nm,f'{G}_{tag}_N') if nm else None,rough,alpha)); return o
def face(b):
    brow='eyebrow00%d'%(6 if F else 1); d=os.path.join(D,'eyes','materials'); ey=HS.add_mhclo_asset(mh('eyes','high-poly')[1],b,asset_type='Eyes',subdiv_levels=0,material_type='MAKESKIN'); put(ey,material(f'M_{G}_Eyes',tex(d,'brown_eye.png',f'{G}_Eyes_D'),None,.08,True))
    return [ey,part('Eyebrows','eyebrows',brow,b,'Brows',.7,True),part('Eyelashes','eyelashes','eyelashes01',b,'Lashes',.7,True),part('Teeth','teeth','teeth_base',b,'Teeth',.25,False)]
def hairs(b,eyes,rig):
    """Hair cards for this head, plus a trimmed version of each style for wearing under a hat."""
    sys.path.insert(0,HERE); import hairkit as H; import numpy as np
    H.strand_atlas(os.path.join(OUT,'T_Strands_D.png')); mt=material(f'M_{G}_Hair','T_Strands_D.png',None,.38,True); man['materials'][mt.name]['hair']=True
    if os.environ.get('SKIPHAIR'): return
    fr=H.scalp_frame(b,eyes); ST=H.styles(b,fr,mt); z0,z1=fr['ez']-.20,fr['ez']-.09
    for j,nm in enumerate(H.ORDER[G]):
        ob=ST[nm](); bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in ob]; bpy.context.view_layer.objects.active=ob[0]
        if len(ob)>1: bpy.ops.object.join()
        o=ob[0]; g1,g2=o.vertex_groups.new(name='head'),o.vertex_groups.new(name='spine_03')   # long hair rests on the shoulders and only partly follows the head
        for v in o.data.vertices:
            t=max(0,min(1,(v.co.z-z0)/(z1-z0))); t=t*t*(3-2*t)
            if t>0: g1.add([v.index],t,'REPLACE')
            if t<1: g2.add([v.index],1-t,'REPLACE')
        x=o.modifiers.new('Armature','ARMATURE'); x.object=rig; o.parent=rig
        for suf in('','h'):
            if suf:
                import bmesh; bm=bmesh.new(); bm.from_mesh(o.data); lim=fr['ez']+.062; bmesh.ops.delete(bm,geom=[f for f in bm.faces if max(v.co.z for v in f.verts)>lim],context='FACES'); bm.to_mesh(o.data); bm.free()
            o.name=o.data.name=f'SK_{G}_Hair{j}{suf}'; export(o.name,[o],rig); print('HAIR',o.name,'tris',len(o.data.polygons)*2)
        bpy.data.objects.remove(o)
sk=[]
for i,(q,c) in enumerate(TONES): d=os.path.join(D,'skins',SKINS[q]); df,_=images(d); sk.append(f'T_{G}_Skin{i}_D.png'); regrade(os.path.join(d,df),os.path.join(OUT,sk[-1]),c)
x=0
for i,names in enumerate(OUTFITS):
    wipe(); b,rig=human(); put(b,material(f'M_{G}_Skin',sk[0],None,.46,False)); fc=face(b)
    if i==0: man['tattoo'],man['pierce']=landmarks(b,fc[0],rig); man['hip']=rig.data.bones['pelvis'].head_local.z
    cl=[part('Clothes','clothes',n,b,(f'Shoes{i}' if k==len(names)-1 else f'Cloth{i}'+'ab'[k]),.42 if k==len(names)-1 else .82,False) for k,n in enumerate(names)]
    if i==0:   # jeans share the shirt's texture but get their own slot, so only the shirt is recoloured
        c=cl[0].data; c.materials.append(material(f'M_{G}_Cloth0b',man['materials'][f'M_{G}_Cloth0a']['D'],man['materials'][f'M_{G}_Cloth0a'].get('N'),.85,False)); u=c.uv_layers[0].data
        for p in c.polygons:
            x=sum(u[l].uv.x for l in p.loop_indices)/p.loop_total; y=1-sum(u[l].uv.y for l in p.loop_indices)/p.loop_total; p.material_index=0 if y<(.43 if F else .40) or (F and x>.72 and .56<y<.87) else 1
        extra=[(f'SK_{G}_Hat{j}',part('Clothes','clothes',h,b,f'Hat{j}',.75,False)) for j,h in enumerate(HATS)]
        bake([o for _,o in extra],rig)
        for n,o in extra: o.name=n; export(n,[o],rig)
        hairs(b,fc[0],rig)
    if names[0].startswith('male_casual') and i:   # shirt and trousers come as one piece: only the shirt takes the chosen colour
        import bmesh; o=cl[0]; o.data.materials.append(material(f'M_{G}_Cloth{i}b',man['materials'][f'M_{G}_Cloth{i}a']['D'],man['materials'][f'M_{G}_Cloth{i}a'].get('N'),.85,False)); bm=bmesh.new(); bm.from_mesh(o.data); seen=set()
        for f0 in bm.faces:
            if f0 in seen: continue
            st=[f0]; isl=[]; seen.add(f0)
            while st:
                f=st.pop(); isl.append(f)
                for e in f.edges:
                    for g in e.link_faces:
                        if g not in seen: seen.add(g); st.append(g)
            z=[v.co.z for f in isl for v in f.verts]; lower=min(z)<man['hip']-.25 or max(z)<man['hip']+.09
            for f in isl: f.material_index=1 if lower else 0
        bm.to_mesh(o.data); bm.free(); print('SPLIT',i,sum(p.material_index for p in o.data.polygons),len(o.data.polygons))
    allp=[b]+fc+cl; bake(allp,rig); print('TUCK',[tuck(cl[1],cl[0])] if len(cl)>2 else '','socks',tuck(cl[-1],cl[-2],.03) if names[-1] in('shoes01','shoes04','shoes05') else 0,'cut',trim(cl[1],cl[0]) if F and i==9 else 0,[tuck(b,c) for c in cl]); bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in allp]; bpy.context.view_layer.objects.active=b; bpy.ops.object.join(); b.name=b.data.name=f'SK_{G}_Outfit{i}'
    export(b.name,[b],rig); print('OUTFIT',G,i,'tris',sum(len(p.vertices)-2 for p in b.data.polygons),'unweighted',sum(1 for v in b.data.vertices if not v.groups),'h',round(b.dimensions.z,2))
    if i==0:
        src=open(os.path.join(HERE,'build_people.py'),encoding='utf8').read(); a=src.index('for pb in rig.pose.bones: pb.rotation_mode'); e=src.index('def export('); exec(src[a:e],globals())
        for n,(fn,Ln) in AN.items():
            rig.animation_data_clear(); clear(); sc=bpy.context.scene; sc.frame_start=0; sc.frame_end=Ln
            for fr in range(0,Ln+1,2):
                clear(); fn(fr/Ln); [pb.keyframe_insert('rotation_quaternion',frame=fr) for pb in rig.pose.bones]; rig.pose.bones['pelvis'].keyframe_insert('location',frame=fr)
            export(f'A_{G}_{n}',[],rig,True)
        rig.animation_data_clear(); clear()
    # kept copy for the preview, wearing the i-th hair style
    e=bpy.data.objects.new(f'KEEP{G}{i}',b.data.copy()); bpy.context.collection.objects.link(e); e.location.x=i*1.0
wipe(); json.dump(man,open(os.path.join(OUT,f'wardrobe_{G}.json'),'w'),indent=1)
for o in bpy.data.objects: o.name=o.name.replace('KEEP','V')
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE,f'Person{0 if F else 1}_wardrobe.blend')); print('DONE',G,json.dumps(man['pierce'])[:900],json.dumps(man['tattoo'])[:500])
