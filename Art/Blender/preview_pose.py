import sys,os,math; G=sys.argv[sys.argv.index('--')+1]; OUTP=sys.argv[sys.argv.index('--')+2]; HD=os.path.dirname(os.path.abspath(__file__))
src=open(os.path.join(HD,'build_wardrobe.py'),encoding='utf8').read(); exec(compile(src[:src.index('sk=[]\nfor i,s in enumerate(SKINS)')],__file__,'exec'))
sc=bpy.context.scene; b,rig=human(); d=os.path.join(D,'skins',SKINS[0]); put(b,material('skin',tex(d,images(d)[0],f'{G}_Skin0_D'),None,.46,False))
for n,c in ((('punkduck_v_neck_top','punkduck_female_tight_jeans','shoes04') if G=='F' else ('elvs_male_muscle_shirt1','punkduck_male_classic_jeans','shoes04'))[k:k+1][0:1]+(((.03,.03,.035,1),(.05,.09,.2,1),(.02,.02,.02,1))[k],) for k in range(3)):
    o=HS.add_mhclo_asset(mh('clothes',n)[1],b,asset_type='Clothes',subdiv_levels=0,material_type='MAKESKIN'); m=bpy.data.materials.new(n); m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=c; put(o,m)
src=open(os.path.join(HD,'build_people.py'),encoding='utf8').read(); a=src.index('for pb in rig.pose.bones: pb.rotation_mode'); e=src.index('def export('); exec(src[a:e],globals())
sc.render.engine='BLENDER_EEVEE'; sc.eevee.taa_render_samples=8; W,HH=300,440; sc.render.resolution_x=W; sc.render.resolution_y=HH; w=bpy.data.worlds.new('w'); sc.world=w; w.node_tree.nodes['Background'].inputs[0].default_value=(.5,.52,.55,1); l=bpy.data.lights.new('l','SUN'); l.energy=2; lo=bpy.data.objects.new('l',l); lo.rotation_euler=(.8,.3,.4); bpy.context.collection.objects.link(lo); cam=bpy.data.objects.new('c',bpy.data.cameras.new('c')); cam.data.type='ORTHO'; cam.data.ortho_scale=2.0; bpy.context.collection.objects.link(cam); sc.camera=cam
import numpy as np; P=[('Idle',.25),('Walk',0),('Walk',.25),('Walk',.75),('Sit',0),('Lie',0),('Work',0)]; sheet=np.ones((HH*2,W*len(P),4),np.float32)
for i,(n,p) in enumerate(P):
    clear(); AN[n][0](p); bpy.context.view_layer.update()
    for r,a in enumerate((25,90)):
        t=Vector((0,0,.92)); a=math.radians(a); cam.location=t+Vector((math.sin(a)*3,-math.cos(a)*3,.2)); cam.rotation_euler=(t-cam.location).to_track_quat('-Z','Y').to_euler(); sc.render.filepath=os.path.join(OUTP,f'_p{G}.png'); bpy.ops.render.render(write_still=True); I=bpy.data.images.load(sc.render.filepath); px=np.empty(W*HH*4,np.float32); I.pixels.foreach_get(px); bpy.data.images.remove(I); sheet[(1-r)*HH:(2-r)*HH,i*W:(i+1)*W]=px.reshape(HH,W,4)
i=bpy.data.images.new('s',W*len(P),HH*2); i.pixels.foreach_set(sheet.ravel()); i.filepath_raw=os.path.join(OUTP,f'pose_{G}.png'); i.file_format='PNG'; i.save(); print('OUT SHEET')
