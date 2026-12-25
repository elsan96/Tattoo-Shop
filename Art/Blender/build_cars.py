"""Real cars for the street, from openly licensed models (see CREDITS.txt): straightened, thinned out, scaled to real length, one mesh each.
blender -b --factory-startup --python build_cars.py [-- preview.png]"""
import bpy,sys,os,json,math,numpy as np; from mathutils import Vector,Matrix
HERE=os.path.dirname(os.path.abspath(__file__)); SRC=os.path.join(HERE,'..','Assets','Cars'); EX=os.path.abspath(os.path.join(HERE,'..','Export')); OUT=os.path.join(EX,'Cars'); os.makedirs(OUT,exist_ok=True)
#      file, real length, turn so the nose looks to -Y, triangles, paint material, paint colour (linear), parts to leave out
CARS={'CarG500':('g500.glb',4.82,-90,95000,None,None,()),'Car300SL':('sl300.glb',4.52,0,90000,'main_color',(.40,.42,.44),()),'CarE30':('e30.glb',4.35,0,110000,'BMW_E30_M3_PAINT',None,('Logo_Plane',)),
      'CarE36':('e36.glb',4.43,0,110000,'CarPaint',(.015,.06,.20),('Scene',)),'Car911Turbo':('p911.glb',4.54,-90,190000,'body_main',(.80,.44,.015),('invisible_all','reisin')),'Car911':('carrera/scene.gltf',4.49,0,130000,'paint',(.10,.004,.008),('Plane_0','coat')),'CarBeetle':('beetle.glb',4.08,0,30000,None,None,())}
ONLY=os.environ.get('ONLY'); JF=os.path.join(OUT,'cars.json'); keep=[]
J={k:v for k,v in json.load(open(JF)).items() if k.rsplit('_',1)[0]!=ONLY} if ONLY else {}
if ONLY: CARS={ONLY:CARS[ONLY]}
def image(sock):
    seen=[]; st=[l.from_node for l in sock.links]
    while st:
        n=st.pop(0)
        if n.type=='TEX_IMAGE' and n.image: return n.image
        if n in seen: continue
        seen.append(n); st+=[l.from_node for i in n.inputs for l in i.links]
def save(im,name):
    p=os.path.join(OUT,name+'.png')
    if max(im.size)>1024: k=1024/max(im.size); im.scale(max(1,int(im.size[0]*k)),max(1,int(im.size[1]*k)))
    im.filepath_raw=p; im.file_format='PNG'; im.save(); return name
for car,(f,L,turn,tris,paint,col,drop) in CARS.items():
    before=set(bpy.data.objects); bpy.ops.import_scene.gltf(filepath=os.path.join(SRC,f)); bpy.context.view_layer.update(); new=[o for o in bpy.data.objects if o not in before]; ob=[o for o in new if o.type=='MESH']
    ob=[o for o in ob if o.name not in drop and not any(m and m.name.split('.')[0] in drop for m in o.data.materials)]
    W=[(o.name,o.data,o.matrix_world.copy()) for o in ob]   # taken at once: some files carry an animation that opens the doors
    if car=='Car911Turbo':   # its right door stands open: use a mirrored copy of the closed one
        flip=Matrix.Scale(-1,4,(0,1,0))   # the car stands in the middle of its file
        side=lambda w:'door_1' in w[0] or 'Ext_2' in w[0]; W=[w for w in W if 'door_2' not in w[0] and 'Ext_3' not in w[0]]; W+=[(k,d,flip@m) for k,d,m in W if side((k,))]
    n=sum(len(p.vertices)-2 for _,d,_ in W for p in d.polygons); parts=[]
    for _,d,mw in W:
        me=d.copy(); me.transform(mw); 
        if mw.determinant()<0: me.flip_normals()
        q=bpy.data.objects.new('q',me); bpy.context.collection.objects.link(q); parts.append(q); t=sum(len(p.vertices)-2 for p in me.polygons)
        if n>tris and t>400 and not(car=='Car911Turbo' and any(m and m.name.startswith('body_main') for m in me.materials)): d=q.modifiers.new('d','DECIMATE'); d.ratio=max(.08,tris/n); bpy.ops.object.select_all(action='DESELECT'); q.select_set(True); bpy.context.view_layer.objects.active=q; bpy.ops.object.modifier_apply(modifier='d'); bpy.ops.mesh.customdata_custom_splitnormals_clear(); me.shade_smooth(); me.set_sharp_from_angle(angle=.6)
        while len(me.uv_layers)>1: me.uv_layers.remove(me.uv_layers[-1])
        if me.uv_layers: me.uv_layers[0].name='UVMap'
    # materials: one entry per look, shared by all parts that look the same
    done={}; tn={}
    for q in parts:
        for i,m in enumerate(q.data.materials):
            if m is None: continue
            if m.name not in done:
                b=next((x for x in m.node_tree.nodes if x.type=='BSDF_PRINCIPLED'),None); e=dict(color=[.5]*3,metal=0,rough=.5,alpha=1,glow=[0,0,0],kind='solid',coat=0)
                if b:
                    I=b.inputs; di=image(I['Base Color']); mi=image(I['Roughness']); ni=image(I['Normal']); a=I['Alpha'].default_value; tr=I['Transmission Weight'].default_value
                    e.update(color=[1,1,1] if di else [round(x,3) for x in I['Base Color'].default_value[:3]],metal=1 if mi else round(I['Metallic'].default_value,2),rough=1 if mi else round(max(.04,I['Roughness'].default_value),2)); g=I['Emission Strength'].default_value
                    if g>0 and not I['Emission Color'].is_linked and max(I['Emission Color'].default_value[:3])>0 and I['Emission Color'].default_value[0]!=I['Emission Color'].default_value[2]: e['glow']=[round(x*min(g,2),2) for x in I['Emission Color'].default_value[:3]]
                    for k,im in (('D',di),('MR',mi),('N',ni)):
                        if im: tn.setdefault(im.name,None); tn[im.name]=tn[im.name] or save(im,f'T_{car}_{len(tn)}{"_N" if k=="N" else "_ARM" if k=="MR" else "_D"}'); e[k]=tn[im.name]
                    if m.surface_render_method=='BLENDED':
                        if a<.97 or tr>.3: e['kind']='glass'; e['alpha']=round(max(.12,min(.92,a if a<.97 else .7 if I['Alpha'].is_linked and di else .25)),2); None if I['Alpha'].is_linked else e.pop('D',None)
                        elif I['Alpha'].is_linked and di: e['kind']='cut'
                    if m.name.split('.')[0]==paint: e.update(coat=1,rough=.32,metal=.55 if col else .1); e.update(color=list(col)) if col else None
                k=json.dumps(e,sort_keys=True); hit=next((x for x,v in J.items() if x.startswith(car+'_') and json.dumps(v,sort_keys=True)==k),None)
                if not hit: hit=f'{car}_{len([x for x in J if x.startswith(car+"_")])}'; J[hit]=e
                y=bpy.data.materials.get('M_'+hit)
                if not y:   # preview version
                    y=bpy.data.materials.new('M_'+hit); p=y.node_tree.nodes['Principled BSDF'].inputs; p['Base Color'].default_value=(*e['color'],1); p['Metallic'].default_value=e['metal'] if 'MR' not in e else 0; p['Roughness'].default_value=e['rough'] if 'MR' not in e else .4; p['Alpha'].default_value=e['alpha']; p['Coat Weight'].default_value=e['coat']
                    if 'D' in e: t=y.node_tree.nodes.new('ShaderNodeTexImage'); t.image=bpy.data.images.load(os.path.join(OUT,e['D']+'.png'),check_existing=True); y.node_tree.links.new(t.outputs[0],p['Base Color'])
                done[m.name]=y
            q.data.materials[i]=done[m.name]
    bpy.ops.object.select_all(action='DESELECT'); [q.select_set(True) for q in parts]; bpy.context.view_layer.objects.active=parts[0]; bpy.ops.object.join(); o=bpy.context.view_layer.objects.active
    o.data.transform(Matrix.Rotation(math.radians(turn),4,'Z')); P=np.empty(len(o.data.vertices)*3,np.float32); o.data.vertices.foreach_get('co',P); P=P.reshape(-1,3); lo,hi=P.min(0),P.max(0); s=L/(hi[1]-lo[1]); o.data.transform(Matrix.Scale(s,4)@Matrix.Translation((-(lo[0]+hi[0])/2,-(lo[1]+hi[1])/2,-lo[2])))
    o.name=o.data.name='SM_'+car; bpy.ops.object.material_slot_remove_unused()
    bpy.ops.export_scene.fbx(filepath=os.path.join(EX,o.name+'.fbx'),use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',bake_anim=False)
    print('CAR',car,'tris',n,'->',sum(len(p.vertices)-2 for p in o.data.polygons),'materials',len(o.data.materials),'size',[round(float(x*s),2) for x in hi-lo]); keep.append(o)
    [bpy.data.objects.remove(x) for x in list(bpy.data.objects) if x not in keep]
json.dump(J,open(os.path.join(OUT,'cars.json'),'w'),indent=1)
if '--' in sys.argv:
    out=sys.argv[sys.argv.index('--')+1]; sc=bpy.context.scene
    for i,o in enumerate(keep): o.location=((i%4)*3.6,(i//4)*6,0); o.rotation_euler.z=math.radians(-35)
    sc.render.engine='BLENDER_EEVEE'; sc.render.resolution_x=1800; sc.render.resolution_y=1000; w=bpy.data.worlds.new('w'); sc.world=w; w.node_tree.nodes['Background'].inputs[0].default_value=(.45,.5,.6,1); l=bpy.data.lights.new('l','SUN'); l.energy=3; q=bpy.data.objects.new('l',l); q.rotation_euler=(.7,.3,.4); sc.collection.objects.link(q)
    cam=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera=cam; cam.location=(5.4,-17,9) if not ONLY else (0,-9,3.5); t=Vector((5.4,2.6,.4)) if not ONLY else Vector((0,0,.5)); cam.rotation_euler=(t-cam.location).to_track_quat('-Z','Y').to_euler(); cam.data.lens=40; sc.render.filepath=out; bpy.ops.render.render(write_still=True)
