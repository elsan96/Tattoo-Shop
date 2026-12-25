"""One line-up render of every finished person."""
import bpy,glob,os,runpy,sys
H=os.path.dirname(os.path.abspath(__file__)); bpy.ops.wm.read_factory_settings(use_empty=True); x=0
for f in sorted(glob.glob(os.path.join(H,'Person?_preview.blend'))):
    with bpy.data.libraries.load(f) as (a,b): b.objects=[n for n in a.objects if n.startswith('V')]
    for o in b.objects: bpy.context.collection.objects.link(o); o.location.x=x; x+=1.0
bpy.context.view_layer.update(); runpy.run_path(os.path.join(H,'preview.py'))
