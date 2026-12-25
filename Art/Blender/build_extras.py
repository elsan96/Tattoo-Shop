"""Later additions: the partition that keeps the first shop small, the ink mixing bench, and jewellery/accessories people wear.
Worn pieces have their origin where they touch the skin and point along -Y."""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kit import *
R={}
def asset(f): R[f.__name__]=f; return f
@asset
def Partition(a):   # runs along Y, 8 m, full height
    a.box((.14,8.0,3.3),(0,0,1.65),'Plaster',bevel=0)
    for s in(1,-1): a.box((.03,8.0,.12),(s*.08,0,.06),'DarkWood'); a.box((.02,8.0,.05),(s*.075,0,1.15),'DarkWood')
@asset
def InkBench(a):
    a.box((1.2,.55,.05),(0,0,.90),'DarkWood'); a.box((1.1,.48,.02),(0,0,.28),'Steel')
    for x in(-.55,.55):
        for y in(-.22,.22): a.box((.045,.045,.88),(x,y,.44),'Black')
    a.box((1.2,.03,.75),(0,.26,1.30),'Charcoal'); a.box((1.1,.14,.025),(0,.18,1.30),'Wood'); a.box((1.1,.14,.025),(0,.18,1.55),'Wood')
    cols=['Gold','Steel','Pink','Red','Teal','Purple','Blue','Yellow','Black','White','Green']
    for r,z in enumerate((1.3125,1.5625)):
        for i in range(9):
            x=-.48+i*.12; a.cyl(.026,.10,(x,.18,z+.05),cols[(i+r*4)%len(cols)],n=20); a.cyl(.012,.035,(x,.18,z+.115),'Black',r2=.005,n=14)
    a.lathe([(.05,0),(.085,.02),(.10,.07),(.095,.07),(.08,.025),(.0,.012)],(-.30,-.04,.925),'Steel'); a.tube([(-.30,-.04,.95),(-.25,-.08,1.06)],.006,'Chrome')
    a.box((.26,.22,.05),(.08,-.02,.95),'White'); a.cyl(.075,.012,(.08,-.02,.982),'Chrome'); a.box((.09,.012,.022),(.08,-.133,.95),'LedGreen',bevel=0)
    for i,m in enumerate(('Gold','Steel','NeonBlue')): a.cyl(.03,.05,(.32+i*.09,-.06,.95),'Glass',n=20,bevel=0); a.cyl(.025,.025,(.32+i*.09,-.06,.94),m,n=20)
@asset
def A_Stud(a): a.cyl(.0016,.003,(0,-.0005,0),'Chrome',(90,0,0),n=12,bevel=0); a.ball(.0026,(0,-.002,0),'Chrome',n=16)
@asset
def A_Ring(a): a.torus(.0058,.0008,(0,-.0012,-.0045),'Gold',(90,0,0),n=28,k=8); a.ball(.0014,(0,-.0012,-.0103),'Gold',n=12)
@asset
def A_Barbell(a): a.cyl(.0009,.013,(0,-.003,0),'Steel',(0,0,0),n=10,bevel=0); [a.ball(.0021,(0,-.003,s*.0065),'Steel',n=14) for s in(1,-1)]
@asset
def A_Septum(a): a.torus(.0062,.0010,(0,-.001,-.005),'Steel',(90,0,0),arc=300,n=28,k=8); [a.ball(.0017,(x,-.001,-.0085),'Steel',n=12) for x in(.0045,-.0045)]
@asset
def A_Plug(a): a.torus(.0055,.0018,(0,-.001,0),'Black',(90,0,0),n=28); a.cyl(.0045,.004,(0,-.001,0),'Red',(90,0,0),n=20,bevel=0)
@asset
def A_Glasses(a):   # origin between the eyes, on the eye plane
    for s in(1,-1): a.torus(.0245,.0016,(s*.033,-.022,-.002),'Gold',(90,0,0),n=36,k=8); a.cyl(.0237,.0012,(s*.033,-.022,-.002),'Black',(90,0,0),n=32,bevel=0); a.tube([(s*.057,-.021,.004),(s*.076,-.004,.006),(s*.080,.055,.004),(s*.078,.09,-.012)],.0014,'Gold')
    a.tube([(-.0095,-.022,.004),(0,-.025,.008),(.0095,-.022,.004)],.0014,'Gold')
@asset
def A_Beanie(a):    # origin at the brow line, centred on the head; scaled to the head in game
    a.lathe([(.098,-.015),(.103,0),(.102,.035),(.094,.038)],(0,0,0),'Charcoal'); a.lathe([(.099,.03),(.099,.06),(.086,.095),(.055,.122),(.02,.134),(.0,.135)],(0,0,0),'Charcoal')
    a.box((.035,.004,.022),(0,-.104,.012),'Red')
@asset
def A_Choker(a):    # origin at the centre of the neck, radius 6 cm
    a.torus(.060,.0055,(0,0,0),'Leather',n=48,scale=(1,1,1.6)); [a.cyl(.0042,.013,(.069*math.sin(t),-.069*math.cos(t),0),'Chrome',(90,0,math.degrees(t)),r2=.0003,n=12,bevel=0) for t in [math.radians(-100+i*20) for i in range(11)]]
reset(); OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','Export')
for n,f in R.items():
    a=Asset(n); f(a); o=a.finish(); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT,o.name+'.fbx'),use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',bake_anim=False); print('OK',n,[round(v,3) for v in o.dimensions])
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(os.path.dirname(os.path.abspath(__file__)),'TattooShop_Extras.blend')); print('EXTRAS OK')
