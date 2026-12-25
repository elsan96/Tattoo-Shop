"""Shop shell + storefront + street, exported as modular meshes, and layout.json shared with Unreal."""
import sys, os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kit import *
import json
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.join(HERE,'..','Export')
R={}
def asset(f): R[f.__name__]=f; return f
H=3.3
def wall(a,x0,x1,y0,y1,m,z0=0,z1=H): a.box((abs(x1-x0),abs(y1-y0),z1-z0),((x0+x1)/2,(y0+y1)/2,(z0+z1)/2),m,bevel=0)
@asset
def Shell(a):     # main room x -5..5, y -4..4 ; rooms behind it y 4..8
    wall(a,-5,5,-4,4,'Floor',-.1,0); wall(a,-5,5,4.15,8,'Terrazzo',-.1,0); wall(a,-5,5,4,4.15,'DarkWood',-.1,.004)
    wall(a,-5.2,5.2,-4.2,8.2,'Concrete',H,H+.15)
    wall(a,-5.2,-5,-4.2,8.2,'Brick'); wall(a,5,5.2,-4.2,8.2,'Plaster'); wall(a,-5.2,5.2,8,8.2,'Plaster')
    for x0,x1 in ((-5,-3.2),(-1.8,1.8),(3.2,5)): wall(a,x0,x1,4,4.15,'Plaster')
    for x0,x1 in ((-3.2,-1.8),(1.8,3.2)): wall(a,x0,x1,4,4.15,'Plaster',2.3,H)
    wall(a,-.08,.08,4.15,8,'Plaster')
    for x in (-3.2,-1.8,1.8,3.2): a.box((.06,.21,2.3),(x,4.075,1.15),'DarkWood')
    for x in (-2.5,2.5): a.box((1.46,.21,.08),(x,4.075,2.32),'DarkWood')
    for y in (-2.4,0,2.4): a.box((10,.16,.22),(0,y,H-.11),'Black')
    for x,y0,y1 in ((4.985,-4,8),(-4.985,-4,8)): a.box((.03,y1-y0,.12),(x,(y0+y1)/2,.06),'DarkWood')
    for x0,x1 in ((-5,-3.23),(-1.77,1.77),(3.23,5)): a.box((x1-x0,.03,.12),((x0+x1)/2,3.985,.06),'DarkWood')
    a.cyl(.05,12,(-4.8,2,2.95),'Steel',(90,0,0)); a.cyl(.03,12,(-4.8,2,2.80),'Steel',(90,0,0))
    a.cyl(.16,9.8,(0,3.4,2.85),'Steel',(0,90,0))
    for x in range(-4,5,2): a.torus(.165,.012,(x,3.4,2.85),'Steel',(0,90,0))
@asset
def Storefront(a):   # y=-4 ; door gap x 2.2..3.2
    wall(a,-5,2.17,-4.2,-4,'Charcoal',0,.55); wall(a,3.25,5,-4.2,-4,'Charcoal',0,.55); wall(a,-5.2,5.2,-4.2,-4,'Charcoal',2.75,H)
    for x in (-5,-3.2,-1.4,.4,2.17,3.26,5): a.box((.08,.14,2.75),(x,-4.1,1.375),'Black')
    for x0,x1 in ((-5,-3.2),(-3.2,-1.4),(-1.4,.4),(.4,2.17),(3.26,5)): a.box((x1-x0,.012,2.2),((x0+x1)/2,-4.1,1.65),'Glass',bevel=0); a.box((x1-x0,.10,.06),((x0+x1)/2,-4.1,2.25),'Black')
    a.box((10.4,.9,.05),(0,-4.62,2.80),'Red',(9,0,0)); a.box((10.4,.02,.26),(0,-5.06,2.60),'Black')
    a.box((10.4,.30,.60),(0,-4.3,3.62),'Black'); a.box((7.17,.34,.05),(-1.42,-3.86,.57),'Wood')
@asset
def Street(a):
    a.box((40,3,.15),(0,-5.7,-.08),'Pavement',bevel=0); a.box((40,.18,.17),(0,-7.25,-.08),'Concrete'); a.box((40,8,.1),(0,-11.3,-.20),'Asphalt',bevel=0); a.box((40,3,.15),(0,-16.8,-.08),'Pavement',bevel=0)
    for i in range(-6,7): a.box((1.6,.14,.004),(i*3,-11.3,-.147),'White',bevel=0)
    for i,(m,h) in enumerate((('Brick',7.5),('Plaster',9),('Concrete',6.5),('Brick',8.5),('Charcoal',7.2))):
        x=-16+i*8; a.box((7.9,1,h),(x,-18.8,h/2),m,bevel=0); a.box((6.4,.1,2.3),(x,-18.27,1.5),'LightWarm' if i in(1,3) else 'Black',bevel=0)
        for j in range(3):
            for k in range(int((h-3.6)//1.9)+1): a.box((1.1,.08,1.2),(x-2.3+j*2.3,-18.27,4+k*1.9),'LightWarm' if (i*7+j*3+k*5)%4==0 else 'Black',bevel=0)
@asset
def StreetLamp(a):
    a.cyl(.07,4.6,(0,0,2.3),'Black'); a.cyl(.14,.4,(0,0,.2),'Black'); a.tube([(0,0,4.55),(0,.35,4.95),(0,1.0,4.95)],.04,'Black'); a.box((.22,.5,.08),(0,1.15,4.93),'Black'); a.box((.17,.42,.02),(0,1.15,4.885),'LightWarm',bevel=0)
@asset
def ExpansionWall(a):
    a.box((1.34,.06,2.26),(0,0,1.13),'Cardboard'); 
    for z in (.4,1.2,2.0): a.box((1.38,.03,.12),(0,-.045,z),'Yellow'); [a.box((.09,.032,.122),(x,-.046,z),'Black',(0,28,0),bevel=0) for x in (-.5,-.25,0,.25,.5)]
@asset
def TrackLight(a):
    a.box((2.0,.04,.03),(0,0,0),'Black')
    for x in (-.7,0,.7): a.cyl(.008,.10,(x,0,-.06),'Black'); a.cyl(.05,.16,(x,-.02,-.17),'Black',(-35,0,0)); a.cyl(.042,.01,(x,-.071,-.243),'LightWarm',(-35,0,0),bevel=0)

# asset, x, y, z, rotZ, unlock tag ('' = there from day one)
LAYOUT=[('Shell',0,0,0,0,''),('Storefront',0,0,0,0,''),('Street',0,0,0,0,''),('StreetLamp',-6,-6.7,0,0,''),('StreetLamp',6.5,-6.7,0,0,''),
 ('Door',2.715,-4.1,0,0,''),('DoorLeaf',2.25,-4.1,0,0,'door'),('NeonTattoo',-4.93,-1.4,2.15,90,'neon'),('Partition',-1.47,0,0,0,'wall_hall'),
 ('ReceptionDesk',2.3,-.5,0,0,'register'),('Computer',1.85,-.41,.78,180,'computer'),('CashRegister',2.6,-.38,.78,180,'register'),
 ('Sofa',-4.35,-1.4,0,90,'sofa'),('CoffeeTable',-2.95,-1.4,0,0,'sofa'),('Plant',-4.5,-3.3,0,0,'plants'),('Plant',4.5,3.5,0,40,'plants'),
 ('Shelf',4.75,.9,0,-90,'shelf1'),('Shelf',4.75,2.25,0,-90,'shelf2'),('DisplayCase',4.6,-1.5,0,-90,'case'),('InkBench',4.62,-3.1,0,-90,'bench'),
 ('TattooChair',.5,1.9,0,0,'tattoo1'),('Workstation',-.5,2.4,0,90,''),('Stool',1.3,1.6,0,0,''),
 ('TattooChair',-2.5,1.9,0,0,'tattoo2'),('Workstation',-3.55,2.2,0,90,'tattoo2'),('Stool',-1.6,1.6,0,20,'tattoo2'),('FloorLamp',-3.45,3.2,0,30,'tattoo2'),
 ('Mirror',-4.8,.6,0,90,'mirror'),('Sink',.0,3.68,0,0,'sink'),('Autoclave',-3.2,7.6,.0,0,'piercing'),('TrashBin',-1.15,3.65,0,0,'trash'),('Mop',1.05,3.7,0,0,'mop'),
 ('ExpansionWall',-2.5,4.08,0,0,'wall_piercing'),('ExpansionWall',2.5,4.08,0,0,'wall_laser'),
 ('PiercingBed',-2.5,6.3,0,0,'piercing'),('Workstation',-3.9,6.4,0,90,'piercing'),('Stool',-1.5,6.0,0,0,'piercing'),
 ('TattooChair',2.5,6.3,0,0,'laser'),('LaserMachine',3.9,6.3,0,-90,'laser'),('Stool',1.5,6.0,0,0,'laser')]
FF=['FlashFrame'+c for c in ('B','','C','D','F','E')]
LAYOUT+=[(FF[i],-4.98,(1.6,2.35,3.1)[i%3],(2.3,1.45)[i//3],90,'flash') for i in range(6)]+[(n,x,3.98,1.75,0,'') for n,x in (('FlashFrameC',-1.2),('FlashFrameE',-.5),('FlashFrameB',.95))]
LAYOUT+=[('TrackLight',x,y,H-.24,r,'') for x,y,r in ((-2.5,2.4,0),(.6,2.4,0),(2.4,0,0),(-3,0,0),(3.4,2.4,0))]+[('CeilingLamp',x,-2.4,H-.22,0,'') for x in (-3,-.3,2.6)]+[('CeilingLamp',x,6,H,0,'') for x in (-2.5,2.5)]

if __name__=='__main__':
    reset(); 
    for n,f in R.items():
        a=Asset(n); f(a); o=a.finish(); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
        bpy.ops.export_scene.fbx(filepath=os.path.join(OUT,o.name+'.fbx'),use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',bake_anim=False)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE,'TattooShop_Room.blend'))
    json.dump([dict(asset=a,x=x,y=y,z=z,yaw=r,tag=t) for a,x,y,z,r,t in LAYOUT],open(os.path.join(OUT,'layout.json'),'w'),indent=1)
    print('ROOM OK')
