import sys,os,math,random; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
G=sys.argv[sys.argv.index('--')+1]; names=sys.argv[sys.argv.index('--')+2].split(','); OUTP=sys.argv[sys.argv.index('--')+3]
src=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'build_wardrobe.py'),encoding='utf8').read(); exec(compile(src[:src.index('sk=[]\nfor i,s in enumerate(SKINS)')],__file__,'exec'))
import hairkit as H
b,rig=human(); d=os.path.join(D,'skins',SKINS[0]); put(b,material('skin',tex(d,images(d)[0],f'{G}_Skin0_D'),None,.46,False)); fc=face(b); fr=H.scalp_frame(b,fc[0]); print('EYE',fr['ez'],'TOP',fr['top'],'C',fr['c'])
ap=os.path.join(OUT,'T_Strands_D.png'); im=bpy.data.images.load(ap) if os.path.exists(ap) else H.strand_atlas(ap); mt=bpy.data.materials.new('hair'); nt=mt.node_tree; bs=nt.nodes['Principled BSDF']; n=nt.nodes.new('ShaderNodeTexImage'); n.image=im; mx=nt.nodes.new('ShaderNodeMix'); mx.data_type='RGBA'; mx.blend_type='MULTIPLY'; mx.inputs[0].default_value=1; mx.inputs[7].default_value=(.35,.17,.08,1); nt.links.new(n.outputs[0],mx.inputs[6]); nt.links.new(mx.outputs[2],bs.inputs['Base Color']); nt.links.new(n.outputs[1],bs.inputs['Alpha']); bs.inputs['Roughness'].default_value=.38
sc=bpy.context.scene; sc.render.engine='BLENDER_EEVEE'; sc.eevee.taa_render_samples=12; sc.render.resolution_x=sc.render.resolution_y=420; sc.render.film_transparent=False; w=bpy.data.worlds.new('w'); sc.world=w; w.node_tree.nodes['Background'].inputs[0].default_value=(.32,.33,.36,1)
for p,e in (((1.2,-1.6,2.6),60),((-1.8,-.6,2.0),25),((0,1.8,2.4),45)): l=bpy.data.lights.new('l','AREA'); l.energy=e; l.size=.8; o=bpy.data.objects.new('l',l); o.location=p; o.rotation_euler=(Vector((0,0,1.6))-Vector(p)).to_track_quat('-Z','Y').to_euler(); bpy.context.collection.objects.link(o)
cam=bpy.data.objects.new('c',bpy.data.cameras.new('c')); cam.data.lens=75; bpy.context.collection.objects.link(cam); sc.camera=cam
import numpy as np; names=H.ORDER[G][int(names[0][0]):int(names[0][1])] if names[0].isdigit() else names; sheet=np.zeros((420*len(names),420*3,4),np.float32)
ST=H.styles(b,fr,mt)
for r,nm in enumerate(names):
    if nm in ST: objs=ST[nm]()
    else:
        S=H.load_strands(nm,b); L=[H.resample(s,2)[1] for s in S]; print('STYLE',nm,len(S),'len',round(min(L),3),round(max(L),3),'root z',round(min(s[0][2] for s in S),3),round(max(s[0][2] for s in S),3)); random.Random(1).shuffle(S); S=S[:1400]; objs=[H.cards(nm,S,fr,mt,copies=max(1,int(900/len(S))))]
    print('TRIS',nm,sum(len(o.data.polygons)*2 for o in objs))
    for c,a in enumerate((25,90,180)):
        t=Vector((0,.0,fr['ez']-.03)); a=math.radians(a); cam.location=t+Vector((math.sin(a)*1.05,-math.cos(a)*1.05,.08)); cam.rotation_euler=(t-cam.location).to_track_quat('-Z','Y').to_euler(); sc.render.filepath=os.path.join(OUTP,'_t.png'); bpy.ops.render.render(write_still=True); i=bpy.data.images.load(sc.render.filepath); px=np.empty(420*420*4,np.float32); i.pixels.foreach_get(px); bpy.data.images.remove(i); y=420*(len(names)-1-r); sheet[y:y+420,c*420:(c+1)*420]=px.reshape(420,420,4)
    [bpy.data.objects.remove(o) for o in objs]
i=bpy.data.images.new('s',420*3,420*len(names)); i.pixels.foreach_set(sheet.ravel()); i.filepath_raw=os.path.join(OUTP,f'hair_{G}_{names[0]}.png'); i.file_format='PNG'; i.save(); print('SHEET')
