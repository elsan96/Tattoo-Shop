"""Small modelling kit shared by every asset script. Units: metres, Z up, front faces -Y, origin on the floor."""
import bpy, bmesh, math
from mathutils import Vector, Matrix, Euler

# name: (rgb linear, metallic, roughness, emission strength, alpha)
PALETTE = {
 'Black':((.012,.012,.015),0,.55,0,1), 'Leather':((.02,.018,.02),0,.38,0,1), 'RedLeather':((.30,.012,.02),0,.36,0,1),
 'Charcoal':((.045,.047,.055),0,.6,0,1), 'White':((.78,.78,.76),0,.45,0,1), 'Cream':((.62,.52,.38),0,.7,0,1),
 'Chrome':((.72,.73,.75),1,.16,0,1), 'Steel':((.38,.39,.41),1,.36,0,1), 'Gold':((.85,.55,.17),1,.22,0,1),
 'Wood':((.20,.080,.030),0,.55,0,1), 'DarkWood':((.065,.028,.014),0,.5,0,1), 'Red':((.55,.02,.025),0,.45,0,1),
 'Teal':((.01,.24,.25),0,.45,0,1), 'Purple':((.16,.03,.36),0,.45,0,1), 'Green':((.05,.22,.045),0,.7,0,1),
 'Yellow':((.8,.45,.03),0,.45,0,1), 'Pink':((.75,.08,.28),0,.45,0,1), 'Blue':((.03,.12,.5),0,.45,0,1),
 'Cardboard':((.40,.23,.10),0,.85,0,1), 'Paper':((.76,.68,.52),0,.85,0,1), 'Terracotta':((.42,.12,.05),0,.8,0,1),
 'Glass':((.75,.88,.92),0,.05,0,.18), 'Mirror':((.9,.9,.92),1,.02,0,1),
 'NeonPink':((1,.05,.35),0,.4,9,1), 'NeonBlue':((.05,.55,1),0,.4,9,1), 'LightWarm':((1,.82,.58),0,.4,7,1),
 'Screen':((.06,.45,.62),0,.3,1.8,1), 'LedGreen':((.1,1,.25),0,.4,5,1),
 'Skin':((.62,.33,.21),0,.55,0,1), 'Hair':((.035,.018,.012),0,.6,0,1), 'Shirt':((.10,.10,.12),0,.8,0,1),
 'Pants':((.035,.05,.10),0,.8,0,1), 'Shoes':((.02,.02,.02),0,.5,0,1), 'Eye':((.01,.01,.01),0,.15,0,1), 'Ink':((.02,.02,.03),0,.6,0,1),
}
# palette name: (texture set, tiles per metre, keep the photo colour?, roughness multiplier)
TEX = {'Leather':('Leather',2.2,0,1),'RedLeather':('Leather',2.2,0,.9),'Wood':('Walnut',.9,0,1),'DarkWood':('DarkWalnut',.9,0,1),
 'Shirt':('Jersey',4,0,1),'Pants':('Denim',3,0,1),'Floor':('Floor',.55,0,.95),'Brick':('Brick',.45,1,1),'Plaster':('Plaster',.4,0,1),
 'Concrete':('Concrete',.35,1,1),'Asphalt':('Asphalt',.35,1,1),'Pavement':('Pavement',.45,1,1),'Terrazzo':('Terrazzo',.6,1,.7)}
PALETTE.update({'Floor':((.16,.075,.035),0,.4,0,1),'Brick':((.4,.2,.13),0,.8,0,1),'Plaster':((.035,.05,.052),0,.8,0,1),'Concrete':((.4,.4,.4),0,.8,0,1),
 'Asphalt':((.05,.05,.05),0,.9,0,1),'Pavement':((.3,.3,.3),0,.9,0,1),'Terrazzo':((.6,.6,.6),0,.4,0,1)})
TEXDIR=__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)),'..','Textures')
def _textured(m,name):
    import os
    st,scale,photo,rm=TEX[name]; nt=m.node_tree; N=nt.nodes; L=nt.links; b=N['Principled BSDF']
    def img(suf,col):
        p=os.path.abspath(os.path.join(TEXDIR,f'T_{st}_{suf}.jpg')); n=N.new('ShaderNodeTexImage'); n.image=bpy.data.images.load(p,check_existing=True)
        n.image.colorspace_settings.name='sRGB' if col else 'Non-Color'; L.new(mp.outputs[0],n.inputs[0]); return n
    uv=N.new('ShaderNodeUVMap'); uv.uv_map='UVMap'; mp=N.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value=(scale,)*3; L.new(uv.outputs[0],mp.inputs[0])
    d=img('D',1); a=img('ARM',0); n=img('NGL',0); col=d.outputs[0]
    if not photo:   # recolour: keep only the texture's light/dark detail
        bw=N.new('ShaderNodeRGBToBW'); L.new(col,bw.inputs[0]); r=N.new('ShaderNodeMapRange'); L.new(bw.outputs[0],r.inputs[0])
        px=d.image; r.inputs['From Min'].default_value=0; r.inputs['From Max'].default_value=max(.02,avg_lum(px)); r.inputs['To Max'].default_value=1; r.clamp=False
        mx=N.new('ShaderNodeVectorMath'); mx.operation='SCALE'; mx.inputs[0].default_value=PALETTE[name][0]; L.new(r.outputs[0],mx.inputs['Scale']); col=mx.outputs[0]
    L.new(col,b.inputs['Base Color'])
    sp=N.new('ShaderNodeSeparateColor'); L.new(a.outputs[0],sp.inputs[0]); ml=N.new('ShaderNodeMath'); ml.operation='MULTIPLY'; ml.inputs[1].default_value=rm; L.new(sp.outputs[1],ml.inputs[0]); L.new(ml.outputs[0],b.inputs['Roughness'])
    nm=N.new('ShaderNodeNormalMap'); L.new(n.outputs[0],nm.inputs['Color']); L.new(nm.outputs[0],b.inputs['Normal'])
_lum={}
def avg_lum(im):
    if im.name not in _lum:
        import numpy as np
        px=np.empty(im.size[0]*im.size[1]*4,dtype=np.float32); im.pixels.foreach_get(px); c=px.reshape(-1,4)[::97,:3]
        c=np.where(c<=.04045,c/12.92,((c+.055)/1.055)**2.4); _lum[im.name]=float((c@np.array([.2126,.7152,.0722])).mean())
    return _lum[im.name]

def mat(name):
    m = bpy.data.materials.get('M_'+name)
    if m: return m
    c,me,ro,em,al = PALETTE[name]
    m = bpy.data.materials.new('M_'+name)
    b = m.node_tree.nodes['Principled BSDF'].inputs
    b['Base Color'].default_value=(*c,1); b['Metallic'].default_value=me; b['Roughness'].default_value=ro
    b['Alpha'].default_value=al
    if em: b['Emission Color'].default_value=(*c,1); b['Emission Strength'].default_value=em
    m.diffuse_color=(*c,al)
    if al<1:
        m.surface_render_method='BLENDED'
        if name=='Glass': b['Alpha'].default_value=1; b['Transmission Weight'].default_value=1; b['Roughness'].default_value=0; b['Thin Wall'].default_value=1
    if name in TEX: _textured(m,name)
    return m

def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)

class Asset:
    """Collects primitives, then joins them into one mesh with one slot per material."""
    def __init__(s,name): s.name=name; s.parts=[]
    def _add(s,bm,m,loc,rot,smooth,bevel,seg):
        me=bpy.data.meshes.new('p'); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); bm.to_mesh(me); bm.free()
        o=bpy.data.objects.new('p',me); bpy.context.collection.objects.link(o)
        me.materials.append(mat(m))
        if bevel:
            b=o.modifiers.new('b','BEVEL'); b.width=bevel; b.segments=seg; b.limit_method='ANGLE'; b.angle_limit=math.radians(35); b.harden_normals=False
        for p in me.polygons: p.use_smooth=smooth
        o.location=loc; o.rotation_euler=[math.radians(a) for a in rot]
        s.parts.append(o); return o
    def box(s,size,loc,m,rot=(0,0,0),bevel=.008,seg=2,taper=1.0):
        bm=bmesh.new(); bmesh.ops.create_cube(bm,size=1)
        for v in bm.verts:
            k=taper if v.co.z>0 else 1
            v.co=Vector((v.co.x*size[0]*k,v.co.y*size[1]*k,v.co.z*size[2]))
        bevel=min(bevel,min(size)*.45)
        return s._add(bm,m,loc,rot,bevel>0,bevel,seg)
    def cushion(s,size,loc,m,rot=(0,0,0)): return s.box(size,loc,m,rot,bevel=min(size)*.42,seg=5)
    def cyl(s,r,h,loc,m,rot=(0,0,0),r2=None,n=28,bevel=.004):
        bm=bmesh.new(); r2=r if r2 is None else r2
        bmesh.ops.create_cone(bm,cap_ends=True,segments=n,radius1=r,radius2=r2,depth=h)
        rs=[x for x in (r,r2) if x>0]
        return s._add(bm,m,loc,rot,True,min(bevel,h*.3,min(rs)*.4),2)
    def ball(s,r,loc,m,scale=(1,1,1),rot=(0,0,0),n=24):
        bm=bmesh.new(); bmesh.ops.create_uvsphere(bm,u_segments=n,v_segments=max(6,n//2),radius=r)
        for v in bm.verts: v.co=Vector(a*b for a,b in zip(v.co,scale))
        return s._add(bm,m,loc,rot,True,0,1)
    def torus(s,R,r,loc,m,rot=(0,0,0),arc=360,n=36,k=10,scale=(1,1,1)):
        bm=bmesh.new(); full=arc>=360; rings=[]
        cnt=n if full else n+1
        for i in range(cnt):
            a=math.radians(arc)*i/n
            rings.append([bm.verts.new(((R+r*math.cos(t))*math.cos(a)*scale[0],(R+r*math.cos(t))*math.sin(a)*scale[1],r*math.sin(t)*scale[2])) for t in [2*math.pi*j/k for j in range(k)]])
        for i in range(cnt if full else cnt-1):
            A,B=rings[i],rings[(i+1)%cnt]
            for j in range(k): bm.faces.new((A[j],B[j],B[(j+1)%k],A[(j+1)%k]))
        if not full: bm.faces.new(rings[0]); bm.faces.new(rings[-1][::-1])
        return s._add(bm,m,loc,rot,True,0,1)
    def lathe(s,prof,loc,m,rot=(0,0,0),n=32):
        """prof: list of (radius,z), bottom to top."""
        bm=bmesh.new(); rings=[]
        for r,z in prof:
            rings.append([bm.verts.new((max(r,1e-4)*math.cos(2*math.pi*i/n),max(r,1e-4)*math.sin(2*math.pi*i/n),z)) for i in range(n)])
        for A,B in zip(rings,rings[1:]):
            for i in range(n): bm.faces.new((A[i],A[(i+1)%n],B[(i+1)%n],B[i]))
        bm.faces.new(rings[0][::-1]); bm.faces.new(rings[-1])
        return s._add(bm,m,loc,rot,True,0,1)
    def tube(s,pts,r,m,loc=(0,0,0),rot=(0,0,0),closed=False,k=8,smooth_pts=True):
        cu=bpy.data.curves.new('c','CURVE'); cu.dimensions='3D'; cu.bevel_depth=r; cu.bevel_resolution=max(1,k//4); cu.use_fill_caps=True; cu.resolution_u=6
        sp=cu.splines.new('BEZIER' if smooth_pts else 'POLY')
        if smooth_pts:
            sp.bezier_points.add(len(pts)-1)
            for p,c in zip(sp.bezier_points,pts): p.co=c; p.handle_left_type=p.handle_right_type='AUTO'
        else:
            sp.points.add(len(pts)-1)
            for p,c in zip(sp.points,pts): p.co=(*c,1)
        sp.use_cyclic_u=closed
        t=bpy.data.objects.new('c',cu); bpy.context.collection.objects.link(t)
        me=bpy.data.meshes.new_from_object(t.evaluated_get(bpy.context.evaluated_depsgraph_get()))
        bpy.data.objects.remove(t)
        o=bpy.data.objects.new('p',me); bpy.context.collection.objects.link(o)
        me.materials.clear(); me.materials.append(mat(m))
        for p in me.polygons: p.use_smooth=True; p.material_index=0
        o.location=loc; o.rotation_euler=[math.radians(a) for a in rot]
        s.parts.append(o); return o
    def poly(s,pts,depth,loc,m,rot=(0,0,0),bevel=.002):
        """Extruded XZ outline."""
        bm=bmesh.new(); f=bm.faces.new([bm.verts.new((x,-depth/2,z)) for x,z in pts])
        r=bmesh.ops.extrude_face_region(bm,geom=[f]); bmesh.ops.translate(bm,vec=(0,depth,0),verts=[v for v in r['geom'] if isinstance(v,bmesh.types.BMVert)])
        return s._add(bm,m,loc,rot,False,bevel,1)
    def finish(s):
        dg=bpy.context.evaluated_depsgraph_get(); out=[]
        for o in s.parts:
            ev=o.evaluated_get(dg); me=bpy.data.meshes.new_from_object(ev); me.transform(o.matrix_world)
            n=bpy.data.objects.new('j',me); bpy.context.collection.objects.link(n); out.append(n); bpy.data.objects.remove(o)
        bpy.ops.object.select_all(action='DESELECT')
        for o in out: o.select_set(True)
        bpy.context.view_layer.objects.active=out[0]
        if len(out)>1: bpy.ops.object.join()
        o=bpy.context.view_layer.objects.active; o.name='SM_'+s.name; o.data.name='SM_'+s.name
        bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT')
        bpy.ops.uv.cube_project(cube_size=1,correct_aspect=False); bpy.ops.object.mode_set(mode='OBJECT')
        return o

def dump_palette(path):
    """Material values for Unreal, so both renderers use the same numbers."""
    import json
    out={}
    for n,(c,me,ro,em,al) in PALETTE.items():
        out[n]=dict(color=c,metal=me,rough=ro,glow=em)
        if n in TEX:
            st,sc,ph,rm=TEX[n]; im=bpy.data.images.load(TEXDIR+f'/T_{st}_D.jpg',check_existing=True); out[n]['tex']=(st,sc,ph,rm,round(max(.02,avg_lum(im)),4))
    json.dump(out,open(path,'w'),indent=1)
