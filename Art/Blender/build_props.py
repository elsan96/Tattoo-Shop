import sys, os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kit import *
import json
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.join(HERE,'..','Export'); reset()
R={}
def asset(f): R[f.__name__]=f; return f
sin=lambda d:math.sin(math.radians(d)); cos=lambda d:math.cos(math.radians(d))

# ---------- stations ----------
@asset
def TattooChair(a):
    a.cyl(.34,.05,(0,0,.025),'Steel'); a.cyl(.07,.36,(0,0,.22),'Chrome'); a.cyl(.10,.12,(0,0,.11),'Black')
    a.box((.52,.60,.06),(0,0,.43),'Charcoal'); a.cushion((.60,.62,.15),(0,0,.53),'Leather')
    a.cushion((.58,.16,.82),(0,.50,.86),'Leather',(-32,0,0)); a.cushion((.34,.13,.24),(0,.80,1.29),'Leather',(-32,0,0))
    a.cushion((.52,.62,.13),(0,-.56,.42),'Leather',(18,0,0)); a.box((.40,.16,.04),(0,-.90,.27),'Steel',(18,0,0))
    for x in (-1,1):
        a.box((.04,.05,.26),(x*.35,.05,.60),'Steel'); a.cushion((.13,.50,.08),(x*.37,-.05,.76),'RedLeather')
        a.tube([(x*.30,.28,.52),(x*.31,.52,.86),(x*.29,.74,1.2)],.008,'RedLeather')
    a.cyl(.014,.22,(.24,.05,.34),'Chrome',(0,60,0)); a.ball(.025,(.34,.05,.40),'Red')
@asset
def PiercingBed(a):
    for x in (-.28,.28):
        for y in (-.75,.75): a.cyl(.022,.62,(x,y,.34),'Chrome'); a.cyl(.04,.04,(x,y,.02),'Black')
        a.cyl(.014,1.5,(x,0,.22),'Chrome',(90,0,0))
    a.box((.66,1.76,.05),(0,0,.64),'Steel'); a.cushion((.70,1.15,.12),(0,-.32,.72),'Purple')
    a.cushion((.70,.66,.12),(0,.54,.84),'Purple',(24,0,0)); a.box((.40,1.10,.006),(0,-.34,.785),'Paper',bevel=0)
    a.cyl(.05,.42,(0,.88,.98),'White',(0,90,0))
@asset
def LaserMachine(a):
    a.box((.46,.52,.86),(0,0,.52),'White',bevel=.05,seg=4,taper=.86); a.box((.48,.54,.10),(0,0,.12),'Charcoal',bevel=.03)
    for x in (-.18,.18):
        for y in (-.2,.2): a.cyl(.045,.035,(x,y,.045),'Black',(0,90,0))
    a.box((.36,.05,.28),(0,-.12,1.10),'Charcoal',(-22,0,0),bevel=.02); a.box((.31,.01,.22),(0,-.146,1.108),'Screen',(-22,0,0),bevel=0)
    a.box((.20,.02,.03),(0,-.252,.62),'Teal'); a.cyl(.022,.02,(.13,-.262,.72),'Red',(90,0,0)); a.cyl(.012,.012,(-.13,-.256,.72),'LedGreen',(90,0,0))
    for i in range(5): a.box((.24,.006,.012),(0,-.262,.28+i*.035),'Charcoal',bevel=0)
    a.cyl(.018,.95,(.17,.16,1.35),'Steel'); a.tube([(.17,.16,1.82),(.10,-.06,1.92),(-.02,-.26,1.66),(.10,-.34,1.18),(.27,-.12,.98)],.018,'Charcoal')
    a.cyl(.026,.17,(.27,-.06,.92),'White',(18,0,0),r2=.02); a.cyl(.016,.04,(.27,-.026,.81),'Teal',(18,0,0),r2=.009); a.torus(.045,.007,(.25,-.02,.94),'Steel',(90,0,90))
@asset
def Workstation(a):
    a.box((.72,.46,.03),(0,0,.86),'Steel'); a.box((.68,.42,.62),(0,0,.50),'Red',bevel=.015)
    for i in range(3): a.box((.62,.012,.17),(0,-.214,.30+i*.20),'Charcoal'); a.cyl(.007,.30,(0,-.236,.35+i*.20),'Chrome',(0,90,0))
    for x in (-.28,.28):
        for y in (-.16,.16): a.cyl(.05,.03,(x,y,.05),'Black',(0,90,0)); a.cyl(.012,.12,(x,y,.13),'Chrome')
    a.box((.18,.14,.09),(-.23,.1,.92),'Charcoal'); a.box((.11,.004,.04),(-.23,.028,.93),'Screen',bevel=0)
    for i,c in enumerate(('Black','Red','Blue','Yellow','Green','Purple')):
        x=.0+(i%3)*.075; y=.13-(i//3)*.08
        a.cyl(.023,.085,(x,y,.918),c); a.cyl(.012,.03,(x,y,.975),'White',r2=.004)
    a.box((.15,.10,.08),(.27,.12,.915),'Teal'); a.box((.07,.05,.02),(.27,.12,.965),'White',bevel=.008)
    a.box((.26,.15,.012),(-.12,-.12,.882),'Chrome'); a.cyl(.012,.13,(-.12,-.12,.90),'Gold',(0,90,25))
    a.cyl(.042,.10,(.24,-.12,.925),'White'); a.cyl(.030,.015,(.24,-.12,.98),'Teal')
@asset
def Stool(a):
    for i in range(5):
        t=i*72; a.box((.27,.035,.025),(.135*cos(t),.135*sin(t),.075),'Chrome',(0,0,t)); a.cyl(.026,.022,(.27*cos(t),.27*sin(t),.028),'Black',(90,0,t))
    a.cyl(.025,.42,(0,0,.28),'Chrome'); a.cyl(.035,.18,(0,0,.18),'Black'); a.cushion((.38,.38,.10),(0,0,.54),'RedLeather'); a.torus(.14,.009,(0,0,.25),'Chrome')
@asset
def Autoclave(a):
    a.box((.55,.42,.38),(0,0,.21),'White',bevel=.03,seg=3); a.cyl(.14,.03,(-.08,-.22,.21),'Steel',(90,0,0)); a.cyl(.105,.02,(-.08,-.238,.21),'Charcoal',(90,0,0))
    a.box((.06,.03,.16),(.07,-.235,.21),'Black'); a.box((.12,.006,.07),(.19,-.212,.30),'Screen',bevel=0)
    for i,c in enumerate(('LedGreen','Red','Teal')): a.cyl(.011,.01,(.15+i*.04,-.214,.22),c,(90,0,0))
    for x in (-.2,.2):
        for y in (-.14,.14): a.cyl(.022,.03,(x,y,.015),'Black')
@asset
def Sink(a):
    a.box((.70,.50,.78),(0,0,.41),'DarkWood',bevel=.01); a.box((.76,.55,.05),(0,0,.83),'White')
    a.lathe([(.13,0),(.19,.03),(.21,.11),(.195,.11),(.17,.03),(.02,.015)],(0,-.03,.855),'Steel')
    a.tube([(0,.2,.85),(0,.2,1.08),(0,.12,1.14),(0,.02,1.05)],.014,'Chrome')
    for x in (-.17,.17): a.box((.30,.012,.66),(x,-.255,.42),'Wood'); a.cyl(.007,.12,(x*.35,-.272,.48),'Chrome')
    a.cyl(.03,.12,(.28,.12,.915),'Teal'); a.tube([(.28,.12,.97),(.28,.12,1.02),(.28,.06,1.02)],.006,'White')

# ---------- shop furniture ----------
@asset
def ReceptionDesk(a):
    a.box((1.80,.06,1.02),(0,-.32,.53),'DarkWood'); a.box((1.90,.36,.05),(0,-.26,1.07),'Wood'); a.box((1.76,.62,.04),(0,.05,.76),'Wood')
    for x in (-.88,.88): a.box((.05,.70,1.02),(x,0,.52),'DarkWood')
    for i in range(9): a.box((.10,.02,.86),(-.72+i*.18,-.358,.50),'Charcoal')
    a.box((1.80,.012,.02),(0,-.365,.98),'NeonPink',bevel=0); a.box((.42,.50,.70),(.62,.05,.37),'Charcoal')
    for i in range(3): a.cyl(.007,.18,(.62,.31,.18+i*.22),'Chrome',(0,90,0))
@asset
def Computer(a):   # the shop laptop
    a.box((.36,.25,.016),(0,-.03,.010),'Steel',bevel=.006); a.box((.31,.115,.003),(0,.012,.0185),'Black',bevel=.001)
    for r in range(4):
        for c in range(12): a.box((.0205,.021,.004),(-.1375+c*.025,.052-r*.0265,.021),'Charcoal',bevel=.001)
    a.box((.10,.062,.0015),(0,-.105,.0185),'Charcoal',bevel=.0005)
    a.box((.36,.010,.235),(0,.128,.128),'Steel',(-14,0,0),bevel=.004); a.box((.335,.004,.205),(0,.1215,.130),'Screen',(-14,0,0),bevel=0)
    a.cyl(.007,.30,(0,.098,.017),'Black',(0,90,0)); a.box((.05,.003,.035),(-.11,.139,.17),'Red',(-14,0,12),bevel=0); a.box((.035,.003,.035),(.10,.142,.19),'Yellow',(-14,0,-20),bevel=0)
    a.ball(.035,(.25,-.05,.012),'Black',(.8,1.3,.55))
@asset
def CashRegister(a):
    a.box((.36,.38,.10),(0,0,.05),'Charcoal'); a.box((.32,.01,.06),(0,-.192,.05),'Steel'); a.box((.32,.24,.10),(0,.04,.14),'Black',(18,0,0))
    for i in range(4):
        for j in range(3): a.box((.035,.028,.014),(-.10+i*.048,-.04+j*.045,.172+j*.0146),'Red' if i==3 else 'White',(18,0,0),bevel=.004)
    a.box((.02,.02,.14),(0,.14,.24),'Steel'); a.box((.22,.03,.11),(0,.13,.33),'Black',(-10,0,0)); a.box((.19,.004,.08),(0,.112,.333),'LedGreen',(-10,0,0),bevel=0)
@asset
def Shelf(a):
    for x in (-.58,.58):
        for y in (-.18,.18): a.box((.035,.035,1.9),(x,y,.95),'Black',bevel=.004)
    for i in range(4): a.box((1.20,.42,.035),(0,0,.20+i*.50),'Wood',bevel=.005); a.box((1.16,.008,.045),(0,-.212,.19+i*.50),'Black',bevel=0)
    a.box((1.16,.015,1.72),(0,.20,.96),'Charcoal',bevel=0)
@asset
def DisplayCase(a):
    a.box((1.30,.52,.46),(0,0,.25),'DarkWood'); a.box((1.32,.54,.03),(0,0,.49),'Black')
    for x in (-.64,.64):
        for y in (-.25,.25): a.box((.02,.02,.56),(x,y,.78),'Chrome',bevel=0)
    a.box((1.30,.52,.02),(0,0,1.06),'Chrome',bevel=.004); a.box((1.24,.46,.012),(0,0,1.075),'Glass',bevel=0)
    a.box((1.24,.44,.008),(0,.01,.78),'Glass',bevel=0); a.box((1.26,.006,.54),(0,-.255,.78),'Glass',bevel=0)
    for x in (-.642,.642): a.box((.006,.48,.54),(x,0,.78),'Glass',bevel=0)
    a.box((1.2,.015,.012),(0,-.22,1.04),'LightWarm',bevel=0); a.box((1.2,.42,.012),(0,0,.512),'RedLeather',bevel=0)
@asset
def Sofa(a):
    a.box((1.86,.78,.20),(0,0,.22),'Leather',bevel=.04,seg=3)
    for x in (-.44,.44): a.cushion((.84,.70,.20),(x,-.06,.40),'Leather'); a.cushion((.84,.22,.46),(x,.28,.64),'Leather',(-10,0,0))
    for x in (-.98,.98): a.cushion((.20,.84,.46),(x,0,.40),'Leather')
    for x in (-.85,.85):
        for y in (-.3,.3): a.cyl(.025,.12,(x,y,.06),'Chrome')
    for x in (-.64,-.24,.24,.64):
        for z in (.58,.74): a.ball(.013,(x,.17+(z-.5)*.17,z),'Chrome')
    a.cushion((.36,.13,.34),(-.66,.10,.62),'Red',(-18,0,12))
@asset
def CoffeeTable(a):
    a.cyl(.38,.035,(0,0,.42),'Wood'); a.cyl(.03,.38,(0,0,.21),'Black'); a.cyl(.24,.025,(0,0,.013),'Black')
    for i,c in enumerate(('Red','Teal','Charcoal')): a.box((.21,.28,.012),(-.06,.02,.445+i*.012),c,(0,0,i*17),bevel=.002)
    a.lathe([(.035,0),(.04,.02),(.045,.09),(.04,.09),(.034,.015)],(.20,-.12,.438),'White')
@asset
def Mirror(a):
    a.box((.78,.05,1.80),(0,0,.95),'Black',(-4,0,0)); a.box((.68,.01,1.68),(0,-.026,.95),'Mirror',(-4,0,0),bevel=0); a.box((.06,.42,.04),(0,.18,.03),'Black')
@asset
def FloorLamp(a):
    a.cyl(.16,.03,(0,0,.015),'Black'); a.cyl(.012,1.5,(0,0,.77),'Black'); a.torus(.21,.022,(0,-.03,1.74),'LightWarm',(90,0,0)); a.torus(.21,.028,(0,-.005,1.74),'Black',(90,0,0))
@asset
def CeilingLamp(a):
    a.cyl(.05,.03,(0,0,-.015),'Black'); a.cyl(.006,.60,(0,0,-.32),'Black'); a.lathe([(.21,-.80),(.20,-.78),(.09,-.65),(.035,-.60),(.0,-.59)],(0,0,0),'Black'); a.ball(.065,(0,0,-.76),'LightWarm')
@asset
def Plant(a):
    a.lathe([(.12,0),(.17,.28),(.185,.28),(.185,.33),(.16,.33),(.15,.27)],(0,0,0),'Terracotta'); a.cyl(.15,.02,(0,0,.28),'DarkWood')
    for i in range(16):
        t=i*137.5; L=.42+.13*(i%4); lean=14+(i%5)*11
        p=[(0,-.018),(.045,L*.35),(.032,L*.75),(0,L),(-.032,L*.75),(-.045,L*.35)]
        d=.05+L*.5*sin(lean)*0; a.poly(p,.006,(.05*cos(t),.05*sin(t),.29),'Green',(lean,0,t+90),bevel=0)
@asset
def TrashBin(a):
    a.lathe([(.14,0),(.17,.42),(.175,.42)],(0,0,0),'Steel'); a.lathe([(.18,.42),(.18,.46),(.10,.51),(0,.52)],(0,0,0),'Black'); a.box((.10,.06,.02),(0,-.17,.03),'Black')
@asset
def NeonTattoo(a):
    a.box((1.60,.03,.50),(0,.03,0),'Black',bevel=.02)
    r=.013
    def st(p,c='NeonPink'): a.tube([(x,-.012,z) for x,z in p],r,c,smooth_pts=False)
    x=-.68; w=.17; h=.13
    for ch in 'TATTOO':
        if ch=='T': st([(x,h),(x+w,h)]); st([(x+w/2,h),(x+w/2,-h)])
        elif ch=='A': st([(x,-h),(x+w/2,h),(x+w,-h)]); st([(x+w*.24,-.03),(x+w*.76,-.03)])
        else: a.torus(.105,r,(x+w/2,-.012,0),'NeonBlue',(90,0,0),scale=(.86,1.24,1))
        x+=.235
DES=json.load(open(os.path.join(HERE,'..','Export','designs.json')))
def flash(a,items):
    a.box((.56,.03,.76),(0,0,0),'Black'); a.box((.50,.006,.70),(0,-.016,0),'Paper',bevel=0)
    for (n,cx,cz,sc,c) in items:
        for st in DES[n]: a.tube([(cx+x*sc,-.0205,cz+z*sc) for x,z in st],.0042,c,smooth_pts=False,k=4)
FL={'FlashFrame':[('Heart',-.115,.18,.10,'Red'),('Dagger',.12,.17,.13,'Ink'),('Rose',-.11,-.14,.14,'Ink'),('Star',.12,-.15,.10,'Teal')],'FlashFrameB':[('Skull',0,.13,.19,'Ink'),('Bolt',-.13,-.2,.10,'Yellow'),('Anchor',.10,-.19,.12,'Blue')],
 'FlashFrameC':[('Mandala',0,.0,.23,'Ink')],'FlashFrameD':[('Butterfly',0,.17,.17,'Purple'),('Eye',0,-.17,.16,'Ink')],'FlashFrameE':[('Snake',-.02,.02,.24,'Ink')],'FlashFrameF':[('Wave',0,.0,.22,'Blue')]}
for _n,_i in FL.items(): R[_n]=(lambda a,i=_i:flash(a,i))
@asset
def Door(a):
    a.box((.06,.12,2.2),(-.50,0,1.10),'Black'); a.box((.06,.12,2.2),(.50,0,1.10),'Black'); a.box((1.06,.12,.08),(0,0,2.20),'Black')
@asset
def DoorLeaf(a):   # origin on the hinge edge
    a.box((.93,.045,2.12),(.465,0,1.08),'Red'); a.box((.66,.05,1.15),(.465,0,1.36),'Black'); a.box((.60,.054,1.09),(.465,0,1.36),'Glass',bevel=0)
    for y in (-.05,.05): a.cyl(.012,.34,(.85,y,1.02),'Chrome')
@asset
def DeliveryBox(a):
    a.box((.46,.36,.32),(0,0,.16),'Cardboard',bevel=.004); a.box((.462,.06,.322),(0,0,.161),'Cream',bevel=0); a.box((.13,.003,.09),(.12,-.181,.20),'White',bevel=0)

# ---------- tools ----------
@asset
def TattooMachine(a):
    a.cyl(.014,.10,(0,0,.09),'Gold'); a.cyl(.017,.035,(0,0,.15),'Black'); a.cyl(.011,.045,(0,0,.022),'Charcoal',r2=.013)
    for i in range(5): a.torus(.0143,.0014,(0,0,.055+i*.013),'Black',k=6)
    a.cyl(.004,.022,(0,0,-.010),'Steel',r2=.003,bevel=0); a.cyl(.0009,.016,(0,0,-.027),'Chrome',bevel=0,n=8); a.tube([(0,0,.165),(0,.02,.20),(.01,.08,.21),(.02,.15,.17)],.0035,'Black')
@asset
def PiercingTool(a):
    a.torus(.017,.004,(-.022,0,.0),'Chrome',(90,0,0)); a.torus(.017,.004,(.022,0,.0),'Chrome',(90,0,0))
    a.tube([(-.017,0,.017),(.004,0,.07),(.014,0,.145)],.004,'Chrome'); a.tube([(.017,0,.017),(-.004,0,.07),(-.014,0,.145)],.004,'Chrome'); a.cyl(.006,.007,(0,0,.066),'Steel',(90,0,0))
    a.torus(.012,.0025,(.016,0,.157),'Chrome',(90,0,0)); a.torus(.012,.0025,(-.016,0,.157),'Chrome',(90,0,0))
@asset
def LaserHandpiece(a):
    a.cyl(.02,.15,(0,0,.09),'White',r2=.024); a.cyl(.009,.035,(0,0,.0),'Teal',r2=.018); a.cyl(.004,.02,(0,0,-.025),'NeonBlue'); a.cyl(.006,.006,(0,-.022,.10),'LedGreen',(90,0,0)); a.tube([(0,0,.165),(0,.03,.21),(0,.12,.22)],.009,'Charcoal')
@asset
def Mop(a):
    a.cyl(.012,1.2,(0,0,.72),'Wood'); a.cyl(.05,.06,(0,0,.13),'Red')
    for i in range(12): t=i*30; a.tube([(.03*cos(t),.03*sin(t),.12),(.08*cos(t),.08*sin(t),.05),(.13*cos(t),.13*sin(t),.012)],.012,'White')

# ---------- products ----------
def pyramid(a,x,y,z,rot,s=.011,m='Chrome'): a.cyl(s,s*1.5,(x,y,z),m,rot,r2=.001,n=4,bevel=0)
@asset
def P_SpikedChoker(a):
    a.torus(.062,.011,(0,0,.018),'Leather',scale=(1,1,1.5),k=12)
    for i in range(12): t=i*30; a.cyl(.007,.032,(.086*cos(t),.086*sin(t),.018),'Chrome',(0,90,t),r2=.0006,n=14,bevel=0)
@asset
def P_StuddedBelt(a):
    a.tube([(.03*(1+i*.02)*cos(i*45),.03*(1+i*.02)*sin(i*45),.02) for i in range(25)],.003,'Black')
    a.torus(.075,.006,(0,0,.02),'Leather',scale=(1,1,3.2)); a.torus(.058,.006,(0,0,.02),'Leather',scale=(1,1,3.2))
    for i in range(18): t=i*20; pyramid(a,.084*cos(t),.084*sin(t),.02,(0,90,t))
    a.box((.05,.008,.045),(0,-.086,.022),'Chrome')
@asset
def P_WalletChain(a):
    for i in range(16):
        t=i/15*180; a.torus(.012,.0028,(.09*cos(t),.09*sin(t)-.03,.013),'Chrome',(90 if i%2 else 20,0,t+90),scale=(1.4,1,1),n=16,k=6)
@asset
def P_BandTee(a):
    a.box((.24,.30,.035),(0,0,.018),'Black',bevel=.014,seg=4); a.torus(.05,.006,(0,.13,.036),'Charcoal',arc=180,rot=(0,0,180)); a.cyl(.045,.003,(0,-.01,.0365),'White',bevel=0); a.box((.045,.035,.003),(0,-.06,.0365),'White',bevel=0)
    for x in (-.017,.017): a.cyl(.012,.003,(x,-.012,.0385),'Red',bevel=0)
@asset
def P_PatchPins(a):
    a.box((.15,.20,.006),(0,0,.10),'Paper',(-78,0,0),bevel=.001)
    for i,c in enumerate(('Red','Teal','Yellow','Pink','Black','Purple')): a.cyl(.019,.006,(-.042+(i%3)*.042,-.012-(i//3)*.012+.006,.13-(i//3)*.055),c,(102,0,0))
@asset
def P_Beanie(a):
    a.lathe([(.088,0),(.094,.01),(.094,.05),(.088,.055),(.086,.09),(.065,.135),(.025,.158),(0,.16)],(0,0,0),'Charcoal'); a.box((.05,.004,.03),(0,-.096,.03),'Red',bevel=.001)
@asset
def P_CombatBoots(a):
    for x in (-.065,.065):
        a.box((.095,.27,.035),(x,0,.018),'Black',bevel=.012); a.cushion((.09,.17,.09),(x,-.05,.07),'Leather'); a.box((.088,.105,.21),(x,.075,.14),'Leather',bevel=.03,seg=4)
        for i in range(5): a.cyl(.004,.07,(x,.018-i*.0*.01,.10+i*.027),'White',(0,90,0),bevel=0)
def card(a): a.box((.075,.004,.11),(0,0,.055),'Black',bevel=.001); a.box((.05,.001,.012),(0,-.0026,.096),'Red',bevel=0)
@asset
def P_Barbell(a):
    card(a); a.cyl(.0025,.036,(0,-.007,.052),'Chrome',(0,90,0)); [a.ball(.006,(x,-.007,.052),'Chrome') for x in (-.02,.02)]
@asset
def P_HoopRing(a): card(a); a.torus(.018,.0022,(0,-.005,.05),'Gold',(90,0,0)); a.ball(.005,(0,-.005,.032),'Gold')
@asset
def P_StudGem(a):
    card(a)
    for x,c in ((-.015,'Pink'),(.015,'Teal')): a.cyl(.007,.005,(x,-.005,.052),'Chrome',(90,0,0)); a.ball(.0055,(x,-.009,.052),c,n=10)
@asset
def P_Septum(a): card(a); a.torus(.017,.0026,(0,-.005,.055),'Steel',(90,0,0),arc=300); [a.ball(.005,(x,-.005,.052),'Steel') for x in (.0165,.0085)]
@asset
def P_GaugePlug(a): card(a); [ (a.torus(.011,.003,(x,-.006,.05),'Purple',(90,0,0)),a.cyl(.009,.004,(x,-.005,.05),'Black',(90,0,0))) for x in (-.016,.016)]
@asset
def P_AftercareBalm(a): a.cyl(.036,.018,(0,0,.009),'Gold'); a.cyl(.038,.010,(0,0,.023),'Gold'); a.cyl(.030,.001,(0,0,.0285),'Teal',bevel=0)
@asset
def P_AntibacterialSoap(a): a.cyl(.032,.11,(0,0,.055),'White'); a.cyl(.0325,.05,(0,0,.05),'Teal',bevel=0); a.cyl(.012,.025,(0,0,.122),'Charcoal'); a.box((.02,.05,.012),(0,-.015,.14),'Charcoal')
@asset
def P_SecondSkin(a): a.box((.07,.07,.15),(0,0,.075),'Teal',bevel=.002); a.box((.05,.001,.05),(0,-.0355,.09),'White',bevel=0); a.box((.05,.001,.012),(0,-.0355,.045),'Yellow',bevel=0)
@asset
def P_Sunscreen(a): a.box((.055,.028,.12),(0,0,.085),'Yellow',bevel=.012,seg=4,taper=1.1); a.cyl(.017,.026,(0,0,.013),'White')
@asset
def P_SalineSpray(a): a.cyl(.021,.10,(0,0,.05),'Blue'); a.cyl(.0213,.04,(0,0,.05),'White',bevel=0); a.cyl(.02,.03,(0,0,.114),'White',r2=.015)
@asset
def S_InkSet(a):
    a.box((.20,.10,.025),(0,0,.0125),'Black')
    for i,c in enumerate(('Black','Red','Blue','Yellow','Green')): x=-.076+i*.038; a.cyl(.015,.065,(x,0,.055),c); a.cyl(.008,.024,(x,0,.099),'White',r2=.002)
@asset
def S_NeedleBox(a): a.box((.13,.09,.06),(0,0,.03),'White',bevel=.002); a.box((.131,.03,.0605),(0,0,.0305),'Red',bevel=0)
@asset
def S_Gloves(a): a.box((.22,.12,.08),(0,0,.04),'Purple',bevel=.003); a.box((.10,.04,.004),(0,0,.081),'Charcoal',bevel=0); a.cushion((.07,.03,.05),(0,0,.095),'Black')

if __name__=='__main__':
    only=[x for x in sys.argv[sys.argv.index('--')+1:]] if '--' in sys.argv else []
    os.makedirs(OUT,exist_ok=True); info={}; objs=[]
    for n,f in R.items():
        if only and n not in only: continue
        a=Asset(n); f(a); o=a.finish(); d=o.dimensions
        bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
        bpy.ops.export_scene.fbx(filepath=os.path.join(OUT,o.name+'.fbx'),use_selection=True,object_types={'MESH'},apply_scale_options='FBX_SCALE_NONE',mesh_smooth_type='FACE',use_mesh_modifiers=False,bake_anim=False)
        info[n]=dict(size=[round(x,3) for x in d],tris=sum(len(p.vertices)-2 for p in o.data.polygons),mats=[m.name for m in o.data.materials]); objs.append(o)
    json.dump(info,open(os.path.join(OUT,'props.json'),'w'),indent=1)
    # lay the assets out for the .blend library: big ones in back rows, small ones in front
    big=[o for o in objs if max(o.dimensions)>.42]; small=[o for o in objs if o not in big]
    x=y=0
    for i,o in enumerate(big):
        o.location=((i%8)*2.3,(i//8)*2.6,1.4 if 'Flash' in o.name or 'Neon' in o.name else (2 if o.name=='SM_CeilingLamp' else 0))
    for i,o in enumerate(small): o.location=((i%13)*.3,-3-(i//13)*.4,0)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE,'TattooShop_Props.blend'))
    print('BUILT',len(objs),'tris',sum(v['tris'] for v in info.values()))
