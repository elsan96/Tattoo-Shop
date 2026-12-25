"""The neighbourhood around the shop. Our shop keeps its place at the origin, facing -Y.
Roads: y -7.3..-15.3 (ours), y -49..-57, and x +-30..38 joining them. Suppliers stand on the block across the road."""
import sys,os,json,random; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kit import *
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.join(HERE,'..','Export'); R={}; LAY=[]
def asset(f): R[f.__name__]=f; return f
def named(n,f): R[n]=f
def slab(a,x0,x1,y0,y1,m,z1=0,h=.15): a.box((x1-x0,y1-y0,h),((x0+x1)/2,(y0+y1)/2,z1-h/2),m,bevel=0)
def text(a,s,size,loc,m,rot=(90,0,0),depth=.03):
    c=bpy.data.curves.new('t','FONT'); c.body=s; c.size=size; c.align_x='CENTER'; c.align_y='CENTER'; c.extrude=depth; t=bpy.data.objects.new('t',c); bpy.context.collection.objects.link(t)
    me=bpy.data.meshes.new_from_object(t.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(t); me.materials.clear(); me.materials.append(mat(m))
    for p in me.polygons: p.material_index=0
    o=bpy.data.objects.new('p',me); bpy.context.collection.objects.link(o); o.location=loc; o.rotation_euler=[math.radians(r) for r in rot]; a.parts.append(o)

@asset
def CityGround(a):
    P,A='Pavement','Asphalt'; rd=-.15
    slab(a,-62,62,-15.3,-7.3,A,rd); slab(a,-62,62,-57,-49,A,rd)
    for s in(1,-1): slab(a,min(s*30,s*38),max(s*30,s*38),-49,-15.3,A,rd)
    slab(a,-62,62,-7.3,-4.2,P); slab(a,-62,-5.2,-4.2,10,P); slab(a,5.2,62,-4.2,10,P); slab(a,-62,62,-61,-57,P)
    slab(a,-30,30,-49,-15.3,P); slab(a,-62,-38,-49,-15.3,P); slab(a,38,62,-49,-15.3,P)
    slab(a,-13,13,-40,-28,'Green',.02,.04)                                   # small park in the middle of the block
    for i in range(-14,15): a.box((1.7,.14,.004),(i*4.2,-11.3,rd+.003),'White',bevel=0); a.box((1.7,.14,.004),(i*4.2,-53,rd+.003),'White',bevel=0)
    for s in(1,-1): [a.box((.14,1.7,.004),(s*34,-19-i*4,rd+.003),'White',bevel=0) for i in range(8)]
    for cx,cy,v in((0,-11.3,0),(26,-11.3,0),(-26,-11.3,0),(0,-53,0)):         # crossings
        for i in range(9): a.box((.5,7.4,.005),(cx-2+i*.5*1.0+(i*.0),cy,rd+.004),'White' if i%2==0 else 'Asphalt',bevel=0)
def building(w,d,h,wall,trim,seed,shop):
    def f(a):
        rnd=random.Random(seed); a.box((w,d,h),(0,d/2,h/2),wall,bevel=0); a.box((w+.3,.35,.35),(0,.02,h),trim); a.box((w+.1,.2,.25),(0,-.04,3.35),trim)
        n=max(2,int(w//2.4)); 
        for k in range(int((h-4.2)//2.7)+1):
            for j in range(n):
                x=(j-(n-1)/2)*(w/n); z=5.0+k*2.7
                if z+.9>h-.4: continue
                a.box((1.25,.10,1.65),(x,-.02,z),trim); a.box((1.08,.06,1.48),(x,-.055,z),'LightWarm' if rnd.random()<.28 else 'Black',bevel=0); a.box((1.4,.22,.07),(x,-.09,z-.86),trim)
                if rnd.random()<.18: a.box((.75,.35,.5),(x,-.22,z-1.2),'Steel')
        if shop:
            a.box((w-1.2,.12,2.3),(0,-.03,1.55),'Black',bevel=0); a.box((w-1.6,.05,1.7),(.0,-.10,1.75),'LightWarm' if rnd.random()<.45 else 'Charcoal',bevel=0); [a.box((.09,.16,2.4),((i-1.5)*(w-1.3)/3,-.12,1.5),trim) for i in range(4)]; a.box((w-1,1.0,.06),(0,-.5,2.95),shop,(-12,0,0))
        else:
            a.box((1.2,.14,2.3),(0,-.03,1.15),'DarkWood'); [a.box((1.3,.12,1.3),(s*w*.3,-.03,1.7),trim) for s in(1,-1)]; [a.box((1.12,.06,1.12),(s*w*.3,-.07,1.7),'Black',bevel=0) for s in(1,-1)]
    return f
VAR=[(9,10,11,'Brick','Charcoal','Red'),(9,10,14,'Plaster','Black','Teal'),(9,10,9.5,'Concrete','DarkWood',None),(9,10,12.5,'Brick','White',None),(9,10,15.5,'Charcoal','Steel','Yellow'),(9,10,10.5,'Concrete','Black','Purple')]
for i,(w,d,h,m,t,s) in enumerate(VAR): named(f'Building{i}',building(w,d,h,m,t,i*7+3,s))
def supplier(title,col,neon,decor):
    """7.4 x 7 m, open doorway in the front (y=0), counter at the back."""
    def f(a):
        W,D,H=7.4,7.0,3.3; w2=W/2
        slab(a,-w2,w2,0,D,'Terrazzo',.012,.02); slab(a,-w2,w2,0,D,'Plaster',H+.15); a.box((.2,D,H+3.2),(-w2-.1,D/2,(H+3.2)/2),'Brick',bevel=0); a.box((.2,D,H+3.2),(w2+.1,D/2,(H+3.2)/2),'Brick',bevel=0); a.box((W+.4,.2,H+3.2),(0,D+.1,(H+3.2)/2),'Brick',bevel=0)
        a.box((W+.4,.2,3.6),(0,.1,H+1.4),'Brick',bevel=0); slab(a,-w2-.2,w2+.2,0,D+.2,'Concrete',H+3.2)
        for x0,x1 in((-w2,-.75),(.75,w2)): a.box((x1-x0,.18,.6),((x0+x1)/2,.09,.3),'Charcoal'); a.box((x1-x0,.012,2.2),((x0+x1)/2,.09,1.7),'Glass',bevel=0); [a.box((.08,.16,2.9),(x,.09,1.45),'Black') for x in(x0,x1)]
        a.box((W,.18,.5),(0,.09,3.05),'Black'); a.box((W+.2,.08,.75),(0,-.06,3.75),'Black'); text(a,title,.52,(0,-.12,3.75),neon); a.box((W,.95,.06),(0,-.5,2.95),col,(-10,0,0))
        for x in(-1.8,1.8):
            for y in(2,5): a.box((1.3,.18,.05),(x,y,H-.04),'LightWarm',bevel=0)
        a.box((3.6,.65,1.0),(0,4.9,.5),col); a.box((3.8,.8,.06),(0,4.9,1.03),'DarkWood'); decor(a)
        a.box((W-.4,.06,.08),(0,D-.42,1.0),'Black')
    return f
def racks(a,fill):
    for s in(1,-1):
        for z in(.45,1.05,1.65,2.25): a.box((.45,3.6,.05),(s*3.35,2.4,z),'Wood'); fill(a,s*3.35,z+.025,s)
        for y in(.65,4.15): a.box((.45,.05,2.4),(s*3.35,y,1.2),'Black')
    for z in(1.35,1.85,2.35): a.box((4.6,.35,.05),(0,6.75,z),'Wood')
C=['Red','Blue','Green','Yellow','Purple','Pink','White','Black','Teal']
def d_ink(a):
    def fill(a,x,z,s): [a.cyl(.075,.26,(x,.9+i*.33,z+.13),C[(i+int(z*4)+(s>0)*3)%9],n=14,bevel=0) for i in range(10)]
    racks(a,fill)
    for k,z in enumerate((1.375,1.875,2.375)): [a.cyl(.09,.22,(-2.1+i*.35,6.75,z+.11),C[(i+k*2)%9],n=14,bevel=0) for i in range(13)]
def d_metal(a):
    def fill(a,x,z,s): [a.box((.24,.2,.13),(x,.95+i*.42,z+.065),['Gold','Steel','Terracotta','Chrome'][(i+int(z*3))%4],bevel=.02) for i in range(8)]
    racks(a,fill); [a.lathe([(.05,0),(.12,.05),(.14,.12),(.13,.12),(.0,.05)],(-1.2+i*.5,4.85,1.06),m,n=20) for i,m in enumerate(('Gold','Steel','Terracotta','Pink','Chrome'))]
    [a.cyl(.10,.3,(-2+i*.5,6.75,z),['Steel','Gold','Chrome'][i%3],n=16,bevel=0) for i in range(9) for z in(1.525,2.025)]
def d_med(a):
    def fill(a,x,z,s): [a.box((.28,.3,.22),(x,.95+i*.42,z+.11),['White','Teal','White','Blue'][(i+int(z*2))%4]) for i in range(8)]
    racks(a,fill); [a.box((.35,.24,.28),(-2+i*.5,6.75,z),['White','Teal','White'][i%3]) for i in range(9) for z in(1.52,2.02)]; a.box((.55,.05,.17),(0,6.96,2.85),'LedGreen',bevel=0); a.box((.17,.05,.55),(0,6.95,2.85),'LedGreen',bevel=0)
def d_punk(a):
    def fill(a,x,z,s): [a.box((.33,.3,.17),(x,.95+i*.42,z+.085),['Black','Red','Charcoal','Pink'][(i+int(z*2))%4]) for i in range(8)]
    racks(a,fill)
    for i in range(11): a.box((.05,.42,.62),(-1.4+i*.13,2.4,1.35),['Black','Charcoal','Red','Black'][i%4]); 
    a.cyl(.02,2.0,(-.75,2.4,1.72),'Chrome',(0,90,0)); [a.cyl(.02,1.7,(x,2.4,.85),'Chrome') for x in(-1.7,.2)]; [a.box((.4,.28,.28),(-2+i*.5,6.75,z),['Black','Red'][i%2]) for i in range(9) for z in(1.52,2.02)]
for n,t,c,ne,d in(('SupInk','INK & PIGMENT','Purple','NeonPink',d_ink),('SupMetal','METAL WORKS','Yellow','LightWarm',d_metal),('SupMed','MEDI SUPPLY','Teal','LedGreen',d_med),('SupPunk','PUNK WHOLESALE','Red','NeonPink',d_punk)): named(n,supplier(t,c,ne,d))
@asset
def Till(a): a.box((.34,.30,.10),(0,0,.05),'Charcoal'); a.box((.30,.03,.2),(0,.10,.21),'Black',(-14,0,0)); a.box((.27,.004,.17),(0,.082,.212),'Screen',(-14,0,0),bevel=0)
@asset
def Tree(a):
    a.tube([(0,0,0),(.05,.02,1.2),(-.02,.05,2.4),(.03,0,3.2)],.11,'DarkWood'); rnd=random.Random(4); a.box((1.3,1.3,.05),(0,0,.01),'Terracotta')
    for i in range(9): r=.62+rnd.random()*.4; t=i*2.4; a.ball(r,(math.cos(t)*.75*(i>0),math.sin(t)*.75*(i>0),3.4+rnd.random()*1.3),'Green',(1,1,.8),n=12)
@asset
def Bench(a):
    for y in(-.16,0,.16): a.box((1.7,.12,.04),(0,y,.45),'Wood')
    for z in(.65,.82): a.box((1.7,.04,.12),(0,.27,z),'Wood')
    for x in(-.7,.7): a.box((.06,.5,.44),(x,.02,.22),'Black'); a.box((.06,.05,.5),(x,.3,.65),'Black')
# the parked cars are real models: see build_cars.py
@asset
def Scooter(a):    # rider faces -Y, seat at 0.78
    for y in(-.62,.58): a.cyl(.23,.10,(0,y,.23),'Black',(0,90,0),n=28,bevel=.025); a.cyl(.12,.11,(0,y,.23),'Chrome',(0,90,0),n=20)
    a.box((.30,.55,.10),(0,-.10,.30),'Charcoal',bevel=.03); a.box((.32,.72,.34),(0,.45,.50),'Pink',bevel=.10,seg=4); a.box((.28,.62,.10),(0,.38,.73),'Leather',bevel=.045,seg=4); a.box((.36,.08,.62),(0,-.40,.62),'Pink',(-14,0,0),bevel=.035,seg=3)
    a.tube([(0,-.60,.25),(0,-.52,.60),(0,-.42,1.02)],.025,'Chrome'); a.tube([(-.33,-.32,1.06),(-.12,-.42,1.04),(.12,-.42,1.04),(.33,-.32,1.06)],.014,'Black'); a.ball(.085,(0,-.47,.94),'LightWarm',(1,.6,1)); a.box((.05,.03,.09),(0,.83,.62),'Red')
    a.box((.42,.40,.34),(0,.72,.98),'Black',bevel=.03); a.box((.30,.004,.10),(0,.922,1.0),'NeonPink',bevel=0); [a.cyl(.012,.10,(x,-.33,1.12),'Black') for x in(-.27,.27)]; [a.ball(.05,(x,-.33,1.19),'Chrome',(1,.35,.7),n=12) for x in(-.27,.27)]
@asset
def PostBox(a):    # online orders go in here
    a.cyl(.05,.75,(0,0,.375),'Black'); a.box((.50,.42,.62),(0,0,1.05),'Red',bevel=.05,seg=3); a.box((.36,.03,.05),(0,-.21,1.20),'Black'); a.box((.40,.10,.03),(0,-.24,1.25),'Red'); a.box((.24,.012,.15),(0,-.212,.98),'White'); a.cyl(.17,.03,(0,0,.015),'Black')
D=json.load(open(os.path.join(OUT,'designs.json'))); ART=[n for n in D if n not in('Heart','Bolt','Star','Anchor','Skull')]
def mural(n,m):
    def f(a):
        a.box((2.3,.02,2.3),(0,0,0),'Charcoal',bevel=0)
        for st in D[n]:
            pts=[(x*1.0,-.022,y*1.0) for x,y in st]
            if len(pts)>40: pts=pts[::max(1,len(pts)//40)]+[pts[-1]]
            a.tube(pts,.022,m,smooth_pts=False,k=4)
    return f
for i,n in enumerate(ART): named('Mural'+n,mural(n,['Pink','Yellow','Teal','White','Red','NeonBlue','NeonPink'][i%7]))
# -------- where everything stands: asset, x, y, z, yaw, tag.  yaw 0 faces -Y, 180 faces +Y (our shop)
def put(n,x,y,z=0,r=0,t=''): LAY.append((n,x,y,z,r,t))
put('CityGround',0,0); k=0
for x in(-55.8,-46.7,-37.6,-28.5,-19.4,-10.3): put(f'Building{k%6}',x+.4,-3.9); k+=1
for x in(10.3,19.4,28.5,37.6,46.7,55.8): put(f'Building{(k+2)%6}',x-.4,-3.9); k+=1
S=[('SupInk',-19),('SupMetal',-6.5),('SupMed',6.5),('SupPunk',19)]
for i,(n,x) in enumerate(S): put(n,x,-18.6,0,180); put('Till',x-.9,-23.5,1.06,180,f'sup_{i}')
for x in(-55,-45.9): put(f'Building{(k:=k+1)%6}',x+2,-18.6,0,180)
for x in(45.9,55): put(f'Building{(k:=k+1)%6}',x-2,-18.6,0,180)
for x in(-24.5,-15.4,15.4,24.5): put(f'Building{(k:=k+1)%6}',x,-45.8)                      # faces the far road
for i in range(13): put(f'Building{(i*5+1)%6}',-55+i*9.15,-60.6,0,180)
for s,r in((1,-90),(-1,90)):                                                              # close the ends of the streets
    for y in(-11.3,-53): put('Building4',s*61.5,y,0,r)
for i,(x,y) in enumerate([(-10,-31),(-4,-37),(4,-31),(10,-37),(-10,-37.5),(10,-30.5),(0,-34)]): put('Tree',x,y,0,i*51)
for x in(-13,13,-26,26): put('Tree',x,-16.5); put('Tree',x*1.05,-5.9 if abs(x)>14 else -6.4)
for x,y,r in((-7,-29,180),(7,-29,180),(-7,-39,0),(7,-39,0)): put('Bench',x,y,0,r)
for x in(-33,-20,20,33): put('StreetLamp',x,-6.7)
for x in(-24,-12.7,0,12.7,24): put('StreetLamp',x,-15.9,0,180)
for x in(-20,0,20): put('StreetLamp',x,-48.4)
put('CarG500',-14,-8.6,-.15,90); put('CarE30',14.5,-14.1,-.15,-90); put('Car911Turbo',-19,-14.1,-.15,-90); put('Car300SL',22,-50.3,-.15,90); put('CarBeetle',-9,-55.8,-.15,-90); put('CarE36',36.6,-30,-.15,0); put('Car911',19,-8.6,-.15,90)
SP=[(-15.07,-22.5,90),(15.07,-22.0,-90),(-29.02,-41,-90),(29.02,-41,90),(-39.38,-23.5,90),(39.38,-23.5,-90),(-10.88,-41.5,90)]
for i,n in enumerate(ART): x,y,r=SP[i]; put('Mural'+n,x,y,1.75,r,'art_'+n)
put('Scooter',7.4,-6.2,0,0,'scooter')
put('PostBox',-3.6,-6.8,0,180,'post')
if __name__=='__main__':
    reset(); tri=0
    for n,f in R.items():
        a=Asset(n); f(a); o=a.finish(); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o; tri+=sum(len(p.vertices)-2 for p in o.data.polygons)
        bpy.ops.export_scene.fbx(filepath=os.path.join(OUT,o.name+'.fbx'),use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',bake_anim=False)
    json.dump([dict(asset=a,x=x,y=y,z=z,yaw=r,tag=t) for a,x,y,z,r,t in LAY],open(os.path.join(OUT,'layout_city.json'),'w'),indent=1)
    lib={o.name[3:]:o for o in bpy.data.objects if o.name.startswith('SM_')}
    with bpy.data.libraries.load(os.path.join(HERE,'TattooShop_Room.blend')) as (s,d): d.objects=[n for n in s.objects if n in('SM_StreetLamp','SM_Shell','SM_Storefront')]
    for o in d.objects: lib[o.name[3:]]=o; (o.name in bpy.context.scene.collection.objects) or bpy.context.collection.objects.link(o)
    for n in lib: lib[n].hide_render=True
    for n,x,y,z,r,t in [e for e in LAY if e[0] in lib]+[('Shell',0,0,0,0,''),('Storefront',0,0,0,0,'')]: o=bpy.data.objects.new('C_'+n,lib[n].data); bpy.context.collection.objects.link(o); o.location=(x,y,z); o.rotation_euler[2]=math.radians(r)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE,'TattooShop_City.blend')); print('CITY OK assets',len(R),'tris',tri,'placed',len(LAY),'art',ART)
