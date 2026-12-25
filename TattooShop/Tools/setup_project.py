"""Turns the Blender exports into a playable Unreal project: imports, materials, both maps.
UnrealEditor-Cmd TattooShop.uproject -run=pythonscript -script=<this file>   (safe to run again)"""
import unreal as ue, json, os, math, glob, shutil
PRJ=ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()); ART=os.path.normpath(os.path.join(PRJ,'..','Art')); EX=os.path.join(ART,'Export')
WR=os.path.join(EX,'Wardrobe'); W='/Game/Wardrobe'
AT=ue.AssetToolsHelpers.get_asset_tools(); EL=ue.EditorAssetLibrary; ML=ue.MaterialEditingLibrary; FAIL=[]
CARS=json.load(open(os.path.join(EX,'Cars','cars.json')))
load=lambda p: ue.load_asset(p) if EL.does_asset_exist(p) else None

def task(src,dst,name,opt=None):
    t=ue.AssetImportTask(); t.filename=src; t.destination_path=dst; t.destination_name=name; t.automated=True; t.replace_existing=True; t.save=False
    if opt: t.options=opt
    return t
def fresh_enough(t):
    p=os.path.join(PRJ,'Content',(t.destination_path+'/'+t.destination_name).replace('/Game/','',1)+'.uasset'); return os.path.exists(p) and os.path.getmtime(p)>os.path.getmtime(t.filename)
def run(ts):
    todo=[t for t in ts if not fresh_enough(t)]; ue.log(f'SETUP importing {len(todo)} of {len(ts)}')
    if todo: AT.import_asset_tasks(todo)
    for t in ts:
        if not EL.does_asset_exist(f'{t.destination_path}/{t.destination_name}'): FAIL.append(t.filename)

# ---------------------------------------------------------------- textures
def textures():
    ts=[]
    for f in glob.glob(os.path.join(ART,'Textures','T_*.jpg'))+glob.glob(os.path.join(ART,'Textures','T_*.png')):
        if not f.endswith('NGL.jpg'): ts.append(task(f,'/Game/Textures',os.path.splitext(os.path.basename(f))[0]))
    for f in glob.glob(os.path.join(EX,'People','T_*')): ts.append(task(f,'/Game/Characters/Textures',os.path.splitext(os.path.basename(f))[0]))
    for f in glob.glob(os.path.join(WR,'T_*')): ts.append(task(f,W+'/Textures',os.path.splitext(os.path.basename(f))[0]))
    ts.append(task(os.path.join(ART,'Textures','HDRI_Street.hdr'),'/Game/Textures','HDRI_Street')); ts.append(task(os.path.join(ART,'Preview','menu.png'),'/Game/UI','T_Menu')); run(ts); tune(ts)
def tune(ts):
    for t in ts:
        a=load(f'{t.destination_path}/{t.destination_name}'); n=t.destination_name
        if not a or not isinstance(a,ue.Texture2D): continue
        if '/Characters/' in t.destination_path or '/Wardrobe/' in t.destination_path: a.set_editor_property('max_texture_size',2048)
        if n.endswith('_NDX') or n.endswith('_N'):
            a.set_editor_property('compression_settings',ue.TextureCompressionSettings.TC_NORMALMAP); a.set_editor_property('srgb',False)
            if n.endswith('_N'): a.set_editor_property('flip_green_channel',True)   # MakeHuman normals are OpenGL style
        elif n.endswith('_ARM'): a.set_editor_property('compression_settings',ue.TextureCompressionSettings.TC_MASKS); a.set_editor_property('srgb',False)
        elif n=='T_Menu': a.set_editor_property('compression_settings',ue.TextureCompressionSettings.TC_EDITOR_ICON); a.set_editor_property('lod_group',ue.TextureGroup.TEXTUREGROUP_UI)
        elif n=='T_Strands_D': a.set_editor_property('do_scale_mips_for_alpha_coverage',True); a.set_editor_property('alpha_coverage_thresholds',ue.Vector4(0,0,0,.4)); a.set_editor_property('address_y',ue.TextureAddress.TA_CLAMP)
        EL.save_loaded_asset(a,True)

# ---------------------------------------------------------------- materials
MP=ue.MaterialProperty
def new(cls,factory,path):
    if EL.does_asset_exist(path): EL.delete_asset(path)
    d,n=path.rsplit('/',1); return AT.create_asset(n,d,cls,factory)
class G:
    """Small wrapper for building material graphs."""
    def __init__(s,path,keep=False):   # keep: rebuild the graph inside the existing material, so everything made from it stays connected
        old=load(path) if keep else None; s.m=old or new(ue.Material,ue.MaterialFactoryNew(),path); s.y=0
        if old: ML.delete_all_material_expressions(old)
    def e(s,c,**k):
        x=ML.create_material_expression(s.m,getattr(ue,'MaterialExpression'+c),-900,s.y); s.y+=160
        for a,v in k.items(): x.set_editor_property(a,v)
        return x
    def link(s,a,out,b,inp):
        if not ML.connect_material_expressions(a,out,b,inp): raise RuntimeError(f'link {a.get_name()}.{out} -> {b.get_name()}.{inp}')
    def out(s,a,o,p):
        if not ML.connect_material_property(a,o,p): raise RuntimeError(f'output {p}')
    def op(s,c,a,ao,b,bo): x=s.e(c); s.link(a,ao,x,'A'); s.link(b,bo,x,'B'); return x
    def vec(s,n,v): return s.e('VectorParameter',parameter_name=n,default_value=ue.LinearColor(*v,1))
    def num(s,n,v): return s.e('ScalarParameter',parameter_name=n,default_value=v)
    def tex(s,n,t,st): return s.e('TextureSampleParameter2D',parameter_name=n,texture=t,sampler_type=st)
    def done(s,**k):
        for a,v in k.items(): s.m.set_editor_property(a,v)
        ML.recompile_material(s.m); return s.m
def hidden_master(): g=G('/Game/Materials/M_Hidden',True); g.out(g.e('Constant',r=0),'',MP.MP_OPACITY_MASK); return g.done(blend_mode=ue.BlendMode.BLEND_MASKED,opacity_mask_clip_value=.5)   # for parts nobody should see for a while
TATTOOS=9   # places on the body, as many as Look::TattooSpots
TATTOO_CODE="""float3 C[9]={C0,C1,C2,C3,C4,C5,C6,C7,C8}; float3 M[9]={M0,M1,M2,M3,M4,M5,M6,M7,M8}; float4 O=float4(0,0,0,0); int N=(int)(Grid.z+.5);
for(int i=0;i<N && i<9;i++){ float2 d=UV-C[i].xy; float2 p=float2(C[i].z*d.x+M[i].x*d.y, M[i].y*d.x+M[i].z*d.y);
 if(max(abs(p.x),abs(p.y))<1.09){ float2 g=float2(i%(int)(Grid.x+.5), i/(int)(Grid.x+.5)); float2 s=.5/1.1/Grid.xy;
  float2 gx=float2(C[i].z*GX.x+M[i].x*GX.y, M[i].y*GX.x+M[i].z*GX.y)*s, gy=float2(C[i].z*GY.x+M[i].x*GY.y, M[i].y*GY.x+M[i].z*GY.y)*s;
  float4 t=Tex.SampleGrad(TexSampler,(g+(p/1.1+1)*.5)/Grid.xy,gx,gy); O=lerp(O,float4(t.rgb,1),t.a); } }
return O;"""
def ins(n): i=ue.CustomInput(); i.set_editor_property('input_name',n); return i
def person_master(nm,masked,keep=False):
    ST=ue.MaterialSamplerType; T=lambda n:load('/Game/Textures/'+n); g=G('/Game/Materials/M_'+nm,keep); d=g.tex('D',load('/Game/Characters/Textures/T_Person0_Body_D'),ST.SAMPLERTYPE_COLOR); grey=g.e('Desaturation'); g.link(d,'RGB',grey,''); g.link(g.num('Unit',1),'',grey,'Fraction')
    rel=g.op('Divide',grey,'',g.num('AvgLum',1),''); t=g.op('Multiply',rel,'',g.vec('Tint',(1,1,1)),''); l=g.e('LinearInterpolate'); g.link(d,'RGB',l,'A'); g.link(t,'',l,'B'); g.link(g.num('UseTint',0),'',l,'Alpha')
    if not masked:   # tattoos: the game paints a square for each one and tells where on the skin it belongs
        uv=g.e('TextureCoordinate'); dx=g.e('DDX'); dy=g.e('DDY'); g.link(uv,'',dx,''); g.link(uv,'',dy,''); c=g.e('Custom',code=TATTOO_CODE,output_type=ue.CustomMaterialOutputType.CMOT_FLOAT4,description='Tattoos')
        src=[('Tex',g.e('TextureObjectParameter',parameter_name='Tattoo',texture=ue.load_asset('/Engine/EngineResources/Black'),sampler_type=ST.SAMPLERTYPE_COLOR)),('UV',uv),('GX',dx),('GY',dy),('Grid',g.vec('TatGrid',(1,1,0)))]+[(k+str(i),g.vec('Tat%s%d'%(k,i),(0,0,0))) for k in 'CM' for i in range(TATTOOS)]
        c.set_editor_property('inputs',[ins(n) for n,_ in src]); [g.link(x,'',c,n) for n,x in src]
        rgb=g.e('ComponentMask',r=True,g=True,b=True,a=False); g.link(c,'',rgb,''); al=g.e('ComponentMask',r=False,g=False,b=False,a=True); g.link(c,'',al,''); l2=g.e('LinearInterpolate'); g.link(l,'',l2,'A'); g.link(rgb,'',l2,'B'); g.link(al,'',l2,'Alpha'); l=l2
        sp=g.e('LinearInterpolate',const_a=.5,const_b=.12); g.link(al,'',sp,'Alpha'); g.out(sp,'',MP.MP_SPECULAR)   # ink sits in the skin and does not shine
    g.out(l,'',MP.MP_BASE_COLOR); g.out(g.num('Roughness',.6),'',MP.MP_ROUGHNESS); k=dict(used_with_skeletal_mesh=True)
    if masked: g.out(d,'A',MP.MP_OPACITY_MASK); k.update(blend_mode=ue.BlendMode.BLEND_MASKED,two_sided=True,opacity_mask_clip_value=.35)
    else:
        nn=g.tex('N',T('T_Leather_NDX'),ST.SAMPLERTYPE_NORMAL); fl=g.e('Constant3Vector',constant=ue.LinearColor(0,0,1,1)); q=g.e('LinearInterpolate'); g.link(fl,'',q,'A'); g.link(nn,'RGB',q,'B'); g.link(g.num('UseN',0),'',q,'Alpha'); g.out(q,'',MP.MP_NORMAL)
    return g.done(**k)
def hair_master():
    ST=ue.MaterialSamplerType; g=G('/Game/Materials/M_Hair'); d=g.tex('D',load(W+'/Textures/T_Strands_D'),ST.SAMPLERTYPE_COLOR); rel=g.op('Divide',d,'R',g.num('AvgLum',.2),''); t=g.op('Multiply',rel,'',g.vec('Tint',(.05,.022,.01)),''); g.num('UseTint',1)
    g.out(t,'',MP.MP_BASE_COLOR); g.out(g.num('Roughness',.42),'',MP.MP_ROUGHNESS); g.out(g.num('Specular',.35),'',MP.MP_SPECULAR); g.out(g.num('Scatter',.55),'',MP.MP_METALLIC); g.out(g.e('Constant3Vector',constant=ue.LinearColor(0,1,0,1)),'',MP.MP_NORMAL)   # strands run along V
    dt=g.e('MaterialFunctionCall'); dt.set_editor_property('material_function',ue.load_asset('/Engine/Functions/Engine_MaterialFunctions02/Utility/DitherTemporalAA')); g.link(d,'A',dt,'Alpha Threshold'); g.out(dt,'Result',MP.MP_OPACITY_MASK)
    return g.done(shading_model=ue.MaterialShadingModel.MSM_HAIR,blend_mode=ue.BlendMode.BLEND_MASKED,two_sided=True,opacity_mask_clip_value=.4,used_with_skeletal_mesh=True)
def masters():
    ST=ue.MaterialSamplerType; T=lambda n:load('/Game/Textures/'+n); out={}
    g=G('/Game/Materials/M_Surface'); uv=g.e('TextureCoordinate'); sc=g.num('Tiling',1); m=g.op('Multiply',uv,'',sc,'')
    d=g.tex('D',T('T_Leather_D'),ST.SAMPLERTYPE_COLOR); n=g.tex('N',T('T_Leather_NDX'),ST.SAMPLERTYPE_NORMAL); a=g.tex('ARM',T('T_Leather_ARM'),ST.SAMPLERTYPE_MASKS)
    for t in (d,n,a): g.link(m,'',t,'UVs')
    grey=g.e('Desaturation'); g.link(d,'RGB',grey,''); one=g.num('Unit',1); g.link(one,'',grey,'Fraction')
    rel=g.op('Divide',grey,'',g.num('AvgLum',.1),''); tint=g.op('Multiply',rel,'',g.vec('Tint',(1,1,1)),'')
    l=g.e('LinearInterpolate'); g.link(tint,'',l,'A'); g.link(d,'RGB',l,'B'); g.link(g.num('Photo',0),'',l,'Alpha')
    g.out(l,'',MP.MP_BASE_COLOR); g.out(n,'RGB',MP.MP_NORMAL); g.out(g.op('Multiply',a,'G',g.num('RoughMul',1),''),'',MP.MP_ROUGHNESS); g.out(a,'R',MP.MP_AMBIENT_OCCLUSION); out['Surface']=g.done()
    g=G('/Game/Materials/M_Simple'); c=g.vec('Color',(1,1,1)); g.out(c,'',MP.MP_BASE_COLOR); g.out(g.num('Metallic',0),'',MP.MP_METALLIC); g.out(g.num('Roughness',.5),'',MP.MP_ROUGHNESS)
    g.out(g.op('Multiply',c,'',g.num('Glow',0),''),'',MP.MP_EMISSIVE_COLOR); out['Simple']=g.done(used_with_instanced_static_meshes=True)
    g=G('/Game/Materials/M_Glass'); g.out(g.vec('Color',(.8,.95,1)),'',MP.MP_BASE_COLOR); g.out(g.num('Opacity',.06),'',MP.MP_OPACITY); g.out(g.num('Roughness',.03),'',MP.MP_ROUGHNESS); g.out(g.num('Specular',.6),'',MP.MP_SPECULAR)
    out['Glass']=g.done(blend_mode=ue.BlendMode.BLEND_TRANSLUCENT,translucency_lighting_mode=ue.TranslucencyLightingMode.TLM_SURFACE,two_sided=True)
    out['Person']=person_master('Person',False); out['PersonAlpha']=person_master('PersonAlpha',True)
    hidden_master(); out['Hair']=hair_master()
    g=G('/Game/Materials/M_Sky'); cube=load('/Game/Textures/HDRI_Street')
    if cube:
        s=g.e('TextureSampleParameterCube',parameter_name='Sky',texture=cube,sampler_type=ST.SAMPLERTYPE_LINEAR_COLOR); v=g.e('CameraVectorWS'); neg=g.op('Multiply',v,'',g.e('Constant',r=-1),''); g.link(neg,'',s,'UVs'); g.out(g.op('Multiply',s,'RGB',g.num('Bright',.5),''),'',MP.MP_EMISSIVE_COLOR)
    out['Sky']=g.done(shading_model=ue.MaterialShadingModel.MSM_UNLIT,two_sided=True); return out
def inst(path,parent,nums={},vecs={},texs={}):
    i=new(ue.MaterialInstanceConstant,ue.MaterialInstanceConstantFactoryNew(),path); ML.set_material_instance_parent(i,parent)
    for k,v in nums.items(): ML.set_material_instance_scalar_parameter_value(i,k,v)
    for k,v in vecs.items(): ML.set_material_instance_vector_parameter_value(i,k,ue.LinearColor(*v,1))
    for k,v in texs.items():
        if v: ML.set_material_instance_texture_parameter_value(i,k,v)
    ML.update_material_instance(i); return i
def materials():
    M=masters(); R={}
    for n,p in json.load(open(os.path.join(EX,'palette.json'))).items():
        path='/Game/Materials/MI_'+n
        if 'tex' in p:
            st,sc,photo,rm,lum=p['tex']; t=lambda s:load(f'/Game/Textures/T_{st}_{s}'); R[n]=inst(path,M['Surface'],dict(Tiling=sc,Photo=photo,RoughMul=rm,AvgLum=lum),dict(Tint=p['color']),dict(D=t('D'),N=t('NDX'),ARM=t('ARM')))
        elif n=='Glass': R[n]=inst(path,M['Glass'])
        else: R[n]=inst(path,M['Simple'],dict(Metallic=p['metal'],Roughness=p['rough'],Glow=p['glow']),dict(Color=p['color']))
    T=lambda n:load('/Game/Textures/T_'+n); pl=dict(N=T('Plaster_NDX'),ARM=T('Plaster_ARM')); fl=dict(N=T('Floor_NDX'),ARM=T('Floor_ARM')); tz=dict(N=T('Terrazzo_NDX'),ARM=T('Terrazzo_ARM'))   # the decor page
    for n in ('Skulls','Roses','Stripes','Mandala'): inst('/Game/Materials/MI_Paper'+n,M['Surface'],dict(Tiling=.8,Photo=1),{},dict(D=T(f'Paper{n}_D'),**pl))
    for n in ('Checker','Moroccan'): inst('/Game/Materials/MI_Tile'+n,M['Surface'],dict(Tiling=.5,Photo=1,RoughMul=.7),{},dict(D=T(f'Tile{n}_D'),**tz))
    inst('/Game/Materials/MI_FloorOak',M['Surface'],dict(Tiling=.55,RoughMul=1,AvgLum=.1856),dict(Tint=(.42,.26,.13)),dict(D=T('Floor_D'),**fl)); inst('/Game/Materials/MI_FloorGrey',M['Surface'],dict(Tiling=.55,RoughMul=1,AvgLum=.1856),dict(Tint=(.13,.13,.135)),dict(D=T('Floor_D'),**fl))
    for n,c in (('White',(.55,.53,.49)),('Wine',(.17,.018,.035)),('Violet',(.085,.04,.16)),('Sand',(.36,.23,.12))): inst('/Game/Materials/MI_Wall'+n,M['Surface'],dict(Tiling=.4,AvgLum=.3751),dict(Tint=c),dict(D=T('Plaster_D'),**pl))
    for f in glob.glob(os.path.join(EX,'People','person*.json')):
        for n,e in json.load(open(f)).items():
            t=lambda k:load('/Game/Characters/Textures/'+os.path.splitext(e[k])[0]) if k in e else None
            nums=dict(Roughness=e['rough'],UseTint=1 if e['tint'] else 0); 
            if not e['alpha']: nums['UseN']=1 if 'N' in e else 0
            R[n[2:]]=inst('/Game/Materials/MI_'+n[2:],M['PersonAlpha' if e['alpha'] else 'Person'],nums,dict(Tint=[c*2.6 for c in e['tint']]) if e['tint'] else {},dict(D=t('D'),**({} if e['alpha'] or 'N' not in e else {'N':t('N')})))
    wardrobe_materials(M,R); car_materials(R); return R
def car_materials(R):
    ST=ue.MaterialSamplerType; C='/Game/Cars'; J=json.load(open(os.path.join(EX,'Cars','cars.json'))); ts=[task(f,C+'/Textures',os.path.splitext(os.path.basename(f))[0]) for f in glob.glob(os.path.join(EX,'Cars','T_*.png'))]; new_t=[t for t in ts if not fresh_enough(t)]; run(ts); tune(new_t)
    first=lambda e:load(next(f"{C}/Textures/{x[e]}" for x in J.values() if e in x)); M={}
    for kind in ('solid','cut','glass'):
        g=G('/Game/Cars/M_Car'+kind.title()); c=g.vec('Color',(1,1,1)); rough=g.num('Roughness',.5); metal=g.num('Metallic',0)
        d=g.tex('D',first('D'),ST.SAMPLERTYPE_COLOR); mix=g.e('LinearInterpolate'); g.link(g.num('Unit',1),'',mix,'A'); g.link(d,'RGB',mix,'B'); g.link(g.num('UseD',0),'',mix,'Alpha'); c=g.op('Multiply',c,'',mix,'')
        if kind!='glass':
            mr=g.tex('MR',first('MR'),ST.SAMPLERTYPE_MASKS); use=g.num('UseMR',0)
            for i,ch in ((0,'G'),(1,'B')):
                x=g.e('LinearInterpolate'); g.link(g.num(f'One{ch}',1),'',x,'A'); g.link(mr,ch,x,'B'); g.link(use,'',x,'Alpha'); y=g.op('Multiply',x,'',(rough,metal)[i],'')
                if i: metal=y
                else: rough=y
            n=g.tex('N',first('N'),ST.SAMPLERTYPE_NORMAL); fl=g.e('Constant3Vector',constant=ue.LinearColor(0,0,1,1)); q=g.e('LinearInterpolate'); g.link(fl,'',q,'A'); g.link(n,'RGB',q,'B'); g.link(g.num('UseN',0),'',q,'Alpha'); g.out(q,'',MP.MP_NORMAL)
            g.out(g.vec('Glow',(0,0,0)),'',MP.MP_EMISSIVE_COLOR)
        g.out(c,'',MP.MP_BASE_COLOR); g.out(rough,'',MP.MP_ROUGHNESS); g.out(metal,'',MP.MP_METALLIC)
        if kind=='solid': g.out(g.num('Coat',0),'',MP.MP_CUSTOM_DATA0); g.out(g.num('CoatRough',.04),'',MP.MP_CUSTOM_DATA1); M[kind]=g.done(shading_model=ue.MaterialShadingModel.MSM_CLEAR_COAT)
        elif kind=='cut': g.out(d,'A',MP.MP_OPACITY_MASK); M[kind]=g.done(blend_mode=ue.BlendMode.BLEND_MASKED)
        else: g.out(g.num('Opacity',.5),'',MP.MP_OPACITY); g.out(g.num('Specular',.8),'',MP.MP_SPECULAR); M[kind]=g.done(blend_mode=ue.BlendMode.BLEND_TRANSLUCENT,translucency_lighting_mode=ue.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    for n,e in J.items():
        tx={k:load(f"{C}/Textures/{e[k]}") for k in ('D','MR','N') if k in e}; nums=dict(Roughness=e['rough'],Metallic=e['metal']); vec=dict(Color=e['color'])
        if e['kind']=='glass': tx={k:v for k,v in tx.items() if k=='D'}; nums.update(Opacity=e['alpha'],Metallic=0,UseD=len(tx))
        else: nums.update({'Use'+k:1 for k in tx}); vec['Glow']=e['glow']; nums.update(Coat=e['coat']) if e['kind']=='solid' else None
        R[n]=inst('/Game/Cars/MI_'+n,M[e['kind']],nums,vec,tx)
def wardrobe_materials(M,R):
    for g in 'FM':
        for n,e in json.load(open(os.path.join(WR,f'wardrobe_{g}.json')))['materials'].items():
            t=lambda k:load(W+'/Textures/'+os.path.splitext(e[k])[0]) if k in e else None
            nums=dict(Roughness=e['rough'],AvgLum=e.get('lum',.2)); tx=dict(D=t('D'))
            if not e['alpha']: nums['UseN']=1 if 'N' in e else 0; tx.update({'N':t('N')} if 'N' in e else {})
            R[n[2:]]=inst('/Game/Materials/MI_'+n[2:],M['Hair' if e.get('hair') else 'PersonAlpha' if e['alpha'] else 'Person'],nums,{},tx)

# ---------------------------------------------------------------- meshes
def fbx(skel=None,kind='static'):
    o=ue.FbxImportUI(); o.import_materials=False; o.import_textures=False; o.automated_import_should_detect_type=False
    o.import_mesh=kind!='anim'; o.import_as_skeletal=kind!='static'; o.import_animations=kind=='anim'; o.create_physics_asset=False
    o.mesh_type_to_import={'static':ue.FBXImportType.FBXIT_STATIC_MESH,'skel':ue.FBXImportType.FBXIT_SKELETAL_MESH,'anim':ue.FBXImportType.FBXIT_ANIMATION}[kind]
    if kind=='static': o.static_mesh_import_data.combine_meshes=True; o.static_mesh_import_data.auto_generate_collision=False; o.static_mesh_import_data.generate_lightmap_u_vs=False
    if skel: o.skeleton=skel
    return o
def slot(name,R):
    n=str(name); n=n[2:] if n.startswith('M_') else n; return R.get(n) or R.get(n.split('.')[0])
def meshes(R):
    fs=glob.glob(os.path.join(EX,'SM_*.fbx')); run([task(f,'/Game/Meshes',os.path.basename(f)[:-4],fbx()) for f in fs])
    for f in fs:
        a=load('/Game/Meshes/'+os.path.basename(f)[:-4])
        if not a: continue
        for i,s in enumerate(a.static_materials):
            m=slot(s.material_slot_name,R) or slot(s.imported_material_slot_name,R)
            if m: a.set_material(i,m)
            else: FAIL.append(f'{a.get_name()} slot {s.material_slot_name}')
        a.get_editor_property('body_setup').set_editor_property('collision_trace_flag',ue.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    for f in fs:   # far-away cars get by with far fewer triangles
        n=os.path.basename(f)[:-4]; a=load('/Game/Meshes/'+n) if n.startswith('SM_Car') and os.path.exists(os.path.join(EX,'Cars','cars.json')) and any(k.rsplit('_',1)[0]==n[3:] for k in CARS) else None
        if a: o=ue.EditorScriptingMeshReductionOptions(); o.auto_compute_lod_screen_size=False; o.reduction_settings=[ue.EditorScriptingMeshReductionSettings(1,1),ue.EditorScriptingMeshReductionSettings(.35,.35),ue.EditorScriptingMeshReductionSettings(.08,.12)]; ue.EditorStaticMeshLibrary.set_lods(a,o)
    P=lambda n:os.path.join(EX,'People',n+'.fbx'); C='/Game/Characters'
    run([task(P('SK_Person0'),C,'SK_Person0',fbx(kind='skel'))]); sk=load(C+'/SK_Person0').skeleton
    run([task(P(f'SK_Person{i}'),C,f'SK_Person{i}',fbx(sk,'skel')) for i in range(1,6)])
    run([task(P('A_'+n),C,'A_'+n,fbx(sk,'anim')) for n in ('Idle','Walk','Sit','Lie','Work')])
    for g in 'FM':
        w=lambda n:os.path.join(WR,n+'.fbx'); first=f'SK_{g}_Outfit0'; run([task(w(first),W,first,fbx(kind='skel'))]); sg=load(f'{W}/{first}').skeleton
        rest=[f'SK_{g}_Outfit{i}' for i in range(1,14)]+[f'SK_{g}_Hair{i}{h}' for i in range(8) for h in ('','h')]+[f'SK_{g}_Hat{i}' for i in range(2)]
        run([task(w(n),W,n,fbx(sg,'skel')) for n in rest]); run([task(w(f'A_{g}_{n}'),W,f'A_{g}_{n}',fbx(sg,'anim')) for n in ('Idle','Walk','Sit','Lie','Work')])
    for path in [f'{C}/SK_Person{i}' for i in range(6)]+[f'{W}/SK_{g}_{k}{i}' for g in 'FM' for k,c in (('Outfit',14),('Hair',8),('Hat',2)) for i in range(c)]+[f'{W}/SK_{g}_Hair{i}h' for g in 'FM' for i in range(8)]:
        a=load(path)
        if not a: continue
        ms=a.materials
        for i in range(len(ms)):   # an entry read from the array is a copy: it has to be written back
            s=ms[i]; m=slot(s.material_slot_name,R)
            if m: s.material_interface=m; ms[i]=s
            else: FAIL.append(f'{a.get_name()} slot {s.material_slot_name}')
        a.set_editor_property('materials',ms)

# ---------------------------------------------------------------- maps
pos=lambda x,y,z=0: ue.Vector(x*100,-y*100,z*100)
def levels():
    LE=ue.get_editor_subsystem(ue.LevelEditorSubsystem); AS=ue.get_editor_subsystem(ue.EditorActorSubsystem); US=ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
    def fresh(p):
        if EL.does_asset_exist(p): EL.delete_asset(p)
        LE.new_level(p)
    def mode(c): US.get_editor_world().get_world_settings().set_editor_property('default_game_mode',c)
    fresh('/Game/Maps/L_Menu'); mode(ue.load_class(None,'/Script/TattooShop.MenuGameMode')); LE.save_current_level()
    fresh('/Game/Maps/L_Shop'); mode(ue.load_class(None,'/Script/TattooShop.ShopGameMode'))
    Prop,Stat,Disp=[ue.load_class(None,'/Script/TattooShop.'+c) for c in ('ShopProp','Station','StockDisplay')]; unit=0
    def light(cls,p,lm,col,rot=(0,0,0),**k):
        a=AS.spawn_actor_from_class(cls,p,ue.Rotator(rot[2],rot[0],rot[1])); c=a.get_component_by_class(ue.LightComponent); c.set_mobility(ue.ComponentMobility.MOVABLE)
        if isinstance(c,ue.LocalLightComponent): c.set_editor_property('intensity_units',ue.LightUnits.LUMENS)
        c.set_intensity(lm); c.set_light_color(ue.LinearColor(*col,1)); [c.set_editor_property(x,v) for x,v in k.items()]; return a
    warm=(1,.76,.52)
    def still(m,p,r=ue.Rotator()): a=AS.spawn_actor_from_class(ue.StaticMeshActor,p,r); a.static_mesh_component.set_static_mesh(m); return a
    for e in [x for x in json.load(open(os.path.join(EX,'layout.json'))) if x['asset']!='Street']+json.load(open(os.path.join(EX,'layout_city.json'))):
        n,t=e['asset'],e['tag']; p=pos(e['x'],e['y'],e['z']); r=ue.Rotator(0,0,-e['yaw']); m=load('/Game/Meshes/SM_'+n)
        if not m: FAIL.append('layout '+n); continue
        if t: a=AS.spawn_actor_from_class(Prop,p,r); a.set_editor_property('shop_tag',t); a.get_component_by_class(ue.StaticMeshComponent).set_static_mesh(m)
        else: a=still(m,p,r)
        a.set_actor_label(n+('_'+t if t else '')); a.set_editor_property('tags',['D_'+n])
        if n.startswith('Sup'):   # suppliers face the shop: their inside runs away from the road
            for d in (2.2,5.2): light(ue.PointLight,pos(e['x'],e['y']-d,2.9),1300,(1,.9,.78),attenuation_radius=750,source_radius=25,cast_shadows=False)
        if n=='CeilingLamp': lamp=light(ue.PointLight,pos(e['x'],e['y'],e['z']-.86),1500,warm,attenuation_radius=700,source_radius=7,soft_source_radius=10); lamp.set_editor_property('tags',['D_Lamp'])
        if n=='TrackLight':
            for i,d in enumerate((-.7,0,.7)): light(ue.SpotLight,pos(e['x']+d,e['y']-.09,e['z']-.27),850,warm,(-58,90 if e['y']<1 else -90,0),outer_cone_angle=40,inner_cone_angle=18,attenuation_radius=700,cast_shadows=i==1)
        if n=='NeonTattoo': own=light(ue.RectLight,p+ue.Vector(12,0,0),700,(1,.12,.42),(0,0,0),source_width=150,source_height=45,attenuation_radius=500,cast_shadows=False)
        if n=='FloorLamp': own=light(ue.PointLight,p+ue.Vector(0,12,174),800,(1,.88,.72),attenuation_radius=350,source_radius=15,cast_shadows=False)
        if n in ('NeonTattoo','FloorLamp') and t: k=ue.AttachmentRule.KEEP_WORLD; own.attach_to_actor(a,'',k,k,k,False)   # hidden together until bought
        if n=='ReceptionDesk': light(ue.RectLight,p+ue.Vector(0,42,95),250,(1,.08,.4),(-40,90,0),source_width=170,source_height=4,attenuation_radius=260,cast_shadows=False)
        if n=='StreetLamp': own=light(ue.SpotLight,pos(e['x'],e['y']-1.15*(-1 if e['yaw']==180 else 1),4.85),9000,(1,.68,.38),(-90,0,0),outer_cone_angle=68,attenuation_radius=1400,cast_shadows=abs(e['x'])<8); own.set_editor_property('tags',['D_Street'])
        if n in ('Shelf','DisplayCase'): d=AS.spawn_actor_from_class(Disp,p,r); d.set_editor_property('unit',2 if n=='DisplayCase' else unit); unit+=n=='Shelf'
        kind={'tattoo1':1,'tattoo2':1,'piercing':2,'laser':3}.get(t)
        if kind and n in ('TattooChair','PiercingBed'): s=AS.spawn_actor_from_class(Stat,p,ue.Rotator()); s.set_editor_property('kind',kind); s.set_editor_property('shop_tag','' if t=='tattoo1' else t)
    for x in (-2.5,2.5): light(ue.RectLight,pos(x,6,3.2),2600,(.93,.97,1),(-90,0,0),source_width=160,source_height=60,attenuation_radius=700)
    light(ue.RectLight,pos(0,-1.2,3.05),1400,(1,.87,.72),(-90,0,0),source_width=400,source_height=300,attenuation_radius=900,cast_shadows=False)
    cube=load('/Game/Textures/HDRI_Street'); s=AS.spawn_actor_from_class(ue.SkyLight,ue.Vector(0,0,800)); c=s.light_component; c.set_mobility(ue.ComponentMobility.MOVABLE); c.set_editor_property('source_type',ue.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP); c.set_editor_property('cubemap',cube); c.set_intensity(.6)
    dome=still(ue.load_asset('/Engine/BasicShapes/Sphere'),ue.Vector(0,0,0)); dome.static_mesh_component.set_mobility(ue.ComponentMobility.MOVABLE); dome.set_actor_scale3d(ue.Vector(400,400,400)); k=dome.static_mesh_component; k.set_material(0,load('/Game/Materials/M_Sky')); k.set_editor_property('use_default_collision',False); k.set_collision_profile_name('NoCollision'); dome.set_actor_enable_collision(False); dome.set_editor_property('tags',['D_Sky']); k.set_editor_property('cast_shadow',False)
    pp=AS.spawn_actor_from_class(ue.PostProcessVolume,ue.Vector()); pp.set_editor_property('unbound',True); st=pp.get_editor_property('settings')
    for a,v in dict(auto_exposure_method=ue.AutoExposureMethod.AEM_HISTOGRAM,auto_exposure_min_brightness=.8,auto_exposure_max_brightness=6,auto_exposure_bias=-.3,bloom_intensity=.55,vignette_intensity=.32,film_grain_intensity=.05,ambient_occlusion_intensity=.5,lumen_scene_lighting_quality=1.5,lumen_final_gather_quality=1.5,lumen_reflection_quality=1.5).items():
        try: st.set_editor_property('override_'+a,True); st.set_editor_property(a,v)
        except Exception as x: FAIL.append(f'postprocess {a}: {x}')
    pp.set_editor_property('settings',st)
    ps=AS.spawn_actor_from_class(ue.PlayerStart,pos(0,.5,1)); LE.save_current_level()

def music():
    ts=[task(f,'/Game/Music',os.path.basename(f)[:-4]) for f in sorted(glob.glob(os.path.join(EX,'Music','S_*.wav')))]; names={t.destination_name for t in ts}
    for p in EL.list_assets('/Game/Music') if EL.does_directory_exist('/Game/Music') else []:
        if p.rsplit('/',1)[1].split('.')[0] not in names: EL.delete_asset(p.split('.')[0])
    run(ts)
    for t in ts: a=load('/Game/Music/'+t.destination_name); a.set_editor_property('virtualization_mode',ue.VirtualizationMode.PLAY_WHEN_SILENT); a.set_editor_property('looping',False)
if os.environ.get('SETUP_SKIN'):   # only the skin material, in place
    m=person_master('Person',False,True); EL.save_loaded_asset(m,False); EL.save_loaded_asset(hidden_master(),False); ue.log('SETUP skin done'); raise SystemExit(0)
music()
for g in 'FM': shutil.copy(os.path.join(WR,f'wardrobe_{g}.json'),os.path.join(PRJ,'Content','Data'))
if os.environ.get('SETUP_QUICK'):   # keep the finished materials, import only what is new, rebuild the maps
    pics=[('menu.png','T_Menu'),('menu_en.png','T_MenuEn')]; run([task(os.path.join(ART,'Preview',f),'/Game/UI',n) for f,n in pics if os.path.exists(os.path.join(ART,'Preview',f))])
    for f,n in pics:
        tm=load('/Game/UI/'+n)
        if tm: tm.set_editor_property('compression_settings',ue.TextureCompressionSettings.TC_EDITOR_ICON); tm.set_editor_property('lod_group',ue.TextureGroup.TEXTUREGROUP_UI)
    R={p.rsplit('MI_',1)[1]:ue.load_asset(p.split('.')[0]) for p in EL.list_assets('/Game/Materials') if '/MI_' in p}
    ts=[task(f,W+'/Textures',os.path.splitext(os.path.basename(f))[0]) for f in glob.glob(os.path.join(WR,'T_*'))]; new_t=[t for t in ts if not fresh_enough(t)]; run(ts); tune(new_t)
    wardrobe_materials(dict(Person=load('/Game/Materials/M_Person'),PersonAlpha=load('/Game/Materials/M_PersonAlpha'),Hair=hair_master()),R); car_materials(R)
else: textures(); R=materials()
if os.path.exists(os.path.join(PRJ,'Tools','setup_result.txt')): os.remove(os.path.join(PRJ,'Tools','setup_result.txt'))
meshes(R); EL.save_directory('/Game',only_if_is_dirty=False,recursive=True); levels()
open(os.path.join(PRJ,'Tools','setup_result.txt'),'w',encoding='utf8').write('SETUP FINISHED, problems: %d\n'%len(FAIL)+'\n'.join(map(str,FAIL)))
