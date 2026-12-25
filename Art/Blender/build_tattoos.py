"""Writes the catalogue of ready tattoos, Content/Data/tattoos.txt, one per line:  name|Persian name|level|price in percent|x,y x,y;x,y ...  (thousandths, y up)
   python build_tattoos.py <folder with the game-icons.net svg files>
The first twelve are the shop's own drawings from designs.json and keep their places; the rest is sorted from easy to hard."""
import sys,os,glob,json,math,re,collections
HERE=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,HERE); import linework as W, numpy as np
from multiprocessing import Pool
OUT=os.path.join(HERE,'..','..','TattooShop','Content','Data','tattoos.txt'); MAXLEN,MAXLEVEL=27.,30
FA=dict(Heart='قلب',Bolt='صاعقه',Star='ستاره',Anchor='لنگر',Skull='جمجمه',Rose='رز',Dagger='خنجر',Snake='مار',Butterfly='پروانه',Eye='چشم',Mandala='ماندالا',Wave='موج'); OWN=dict(Heart=1,Bolt=1,Star=1,Anchor=1,Skull=2,Rose=1,Dagger=1,Snake=1,Butterfly=2,Eye=2,Mandala=4,Wave=1)
EN={'jason-mask':'Hockey Mask','king-ju-mask':'King Mask','fuji':'Mount Fuji','coa-de-jima':'Snail','moai':'Moai Statue','cigale':'Cicada','all-for-one':'All for One','at-sea':'At Sea','axe-in-log':'Axe in a Log','sword-in-stone':'Sword in Stone','life-in-the-balance':'Life in the Balance','sands-of-time':'Sands of Time','crown-of-thorns':'Crown of Thorns','eye-of-horus':'Eye of Horus','raven':'Black Raven','rose':'Thorny Rose','snake':'Coiled Snake','anchor':'Ship Anchor','saphir':'Sapphire','stalagtite':'Stalactite','spoted-flower':'Spotted Flower','snowflake-1':'Snowflake','snowflake-2':'Crystal Snowflake','flake':'Small Snowflake','pharoah':'Pharaoh','skeleton':'Full Skeleton','sky':'Sky','t-rex-skull':'T. Rex Skull','clover':'Four-Leaf Clover','ufo':'Flying Saucer','wolverine-claws':'Beast Claws','pick-of-destiny':'Guitar Pick'}
DROP={'slipknot','millenium-key','dragon-balls','thunderball','triforce'}
def name(k):
    if k in EN: return EN[k]
    k=re.sub(r'^tarot-\d+-','Tarot ',k); return ' '.join(w if w in('of','and','the') and i else w[:1].upper()+w[1:] for i,w in enumerate(re.split(r'[- ]',k)))
def one(a):
    k,f=a; q=W.tidy(W.svg(open(f,encoding='utf8').read())); return k,q,os.path.basename(os.path.dirname(f))
# ---- drawn by rule
def P(f,a,b,n): return np.array([f(a+(b-a)*i/n) for i in range(n+1)])
def ring(r,n=40,c=(0,0)): return P(lambda t:(c[0]+r*math.cos(t),c[1]+r*math.sin(t)),0,2*math.pi,n)
def pol(r,t): return (r*math.cos(t),r*math.sin(t))
def poly(n,r,o=math.pi/2): return np.array([pol(r,o+2*math.pi*i/n) for i in range(n+1)])
def petals(n,r0,r1,w,o=0,point=1.):   # n petals from radius r0 to r1
    S=[]
    for i in range(n):
        a=o+2*math.pi*i/n; S.append(np.vstack([P(lambda t:pol(r0+(r1-r0)*t,a+w*math.sin(math.pi*t**point)),0,1,9),P(lambda t:pol(r1-(r1-r0)*t,a-w*math.sin(math.pi*(1-t)**point)),0,1,9)]))
    return S
def starpoly(n,k,r):
    S=[]; seen=set()
    for s in range(n):
        if s in seen: continue
        p=[s]; seen.add(s); j=(s+k)%n
        while j!=s: p.append(j); seen.add(j); j=(j+k)%n
        S.append(np.array([pol(r,math.pi/2+2*math.pi*i/n) for i in p+[s]]))
    return S
def drawn():
    D=[]; add=lambda en,fa,S:D.append((en,fa,[np.asarray(p,float) for p in S])); o=math.pi/2
    for n,(e,f) in {5:('Five','پنج'),6:('Six','شش'),8:('Eight','هشت'),10:('Ten','ده'),12:('Twelve','دوازده')}.items():
        w=2.2/n; add(f'{e}-Petal Flower',f'گل {f}‌پر',petals(n,.2,.95,w,o)+[ring(.17,20)])
        add(f'Double {e}-Petal Flower',f'گل دولایه {f}‌پر',petals(n,.5,.95,w*.6,o)+petals(n,.16,.6,w,o+math.pi/n)+[ring(.13,18)])
        add(f'{e}-Fold Mandala',f'ماندالای {f}‌تایی',[ring(.95,48),ring(.14,16)]+petals(n,.14,.55,w*.9,o)+petals(n,.55,.92,w*.55,o+math.pi/n))
        add(f'{e}-Fold Lace Mandala',f'ماندالای توری {f}‌تایی',[ring(.55,36),ring(.12,16)]+petals(n,.13,.53,w*.8,o)+petals(n,.57,.95,w*.8,o))
        add(f'{e}-Point Sunburst',f'خورشید {f}‌پرتو',[ring(.42,30)]+[np.array([pol(.5,o+2*math.pi*(i-.28)/n),pol(.95,o+2*math.pi*i/n),pol(.5,o+2*math.pi*(i+.28)/n)]) for i in range(n)])
        add(f'{e}-Point Compass',f'قطب‌نمای {f}‌پر',[ring(.6,36)]+[np.array([pol(r,o+math.pi*i/n) for i,r in enumerate([.95,.3]*n+[.95])]),ring(.12,14)])
    for n,k,f in ((5,2,'پنج'),(6,2,'شش'),(7,2,'هفت'),(7,3,'هفت'),(8,2,'هشت'),(8,3,'هشت'),(9,2,'نه'),(9,4,'نه'),(10,3,'ده'),(12,5,'دوازده')):
        x='Slim' if k>n/3+.1 else 'Wide'; y='باریک' if x=='Slim' else 'پهن'; add(f'{x} {n}-Point Star',f'ستاره {y} {f}‌پر',starpoly(n,k,.95)); add(f'{x} {n}-Point Star Seal',f'مهر ستاره {y} {f}‌پر',starpoly(n,k,.8)+[ring(.95,48)])
    for n,e,f in ((3,'Triangle','مثلث'),(4,'Square','مربع'),(6,'Hexagon','شش‌ضلعی'),(8,'Octagon','هشت‌ضلعی')):
        add(f'Nested {e}s',f'{f}‌های تودرتو',[poly(n,r) for r in(.95,.66,.38)]); add(f'Turning {e}s',f'{f}‌های چرخان',[poly(n,.95*(.82 if n<5 else .9)**i,o+i*math.pi/n/3) for i in range(5)])
        add(f'{e} with Orbit',f'{f} و مدار',[poly(n,.95),ring(.95*math.cos(math.pi/n)*.93,40),ring(.12,14)])
    for i,(e,f) in enumerate((('Loose','باز'),('Tight','فشرده'),('Double','دوتایی'),('Triple','سه‌تایی'))):
        a=(1,1,2,3)[i]; tn=(2.5,4.2,1.8,1.2)[i]; add(f'{e} Spiral',f'مارپیچ {f}',[P(lambda t:pol(.06+.89*t,o+2*math.pi*(tn*t+j/a)),0,1,70) for j in range(a)])
    for n,f in ((3,'سه'),(4,'چهار'),(5,'پنج'),(7,'هفت')):
        add(f'{n}-Loop Knot',f'گره {f}‌حلقه',[P(lambda t:pol(.62+.33*math.cos(n*t),2*t+o),0,2*math.pi,90) if n%2 else P(lambda t:pol(.55+.4*math.cos(n*t),t+o),0,2*math.pi,90),ring(.95,44)] )
    moon=lambda x,r,k:np.vstack([P(lambda t:(x+r*math.sin(t),r*math.cos(t)),0,math.pi,14),P(lambda t:(x+k*r*math.sin(t),-r*math.cos(t)),0,math.pi,14)])
    add('Moon Phases','فازهای ماه',[moon(-.78,.17,.5),moon(.78,.17,.5)*[1,1]*np.array([1,1]),ring(.26,28),moon(-.42,.2,-.2),moon(.42,.2,-.2)]); add('Crescent and Stars','هلال و ستاره‌ها',[moon(-.35,.9,.62)]+[np.array([(x+pol(r*(1 if i%2==0 else .42),o+math.pi*i/5)[0],y+pol(r*(1 if i%2==0 else .42),o+math.pi*i/5)[1]) for i in range(11)]) for x,y,r in((.0,.3,.2),(-.1,-.25,.15),(.3,-.02,.12))]); add('Sun and Moon','خورشید و ماه',[ring(.55,34),moon(-.1,.5,.55)]+[np.array([pol(.63,o+math.pi*i/6),pol(.95,o+math.pi*i/6)]) for i in range(12)])
    band=lambda f,n=60:P(lambda t:(t,f(t)),-.95,.95,n); edge=lambda y:np.array([(-.95,y),(.95,y)])
    for k,(e,f) in ((3,('Slow','آرام')),(5,('Quick','تند')),(8,('Fine','ریز'))):
        add(f'{e} Wave Band',f'نوار موج {f}',[edge(.4),edge(-.4),band(lambda t:.25*math.sin(math.pi*k*t))]); add(f'{e} Zigzag Band',f'نوار زیگزاگ {f}',[edge(.42),edge(-.42),np.array([(-.95+1.9*i/(2*k),.28*(-1)**i) for i in range(2*k+1)])]); add(f'{e} Braid Band',f'نوار بافته {f}',[edge(.42),edge(-.42),band(lambda t:.27*math.sin(math.pi*k*t),70),band(lambda t:-.27*math.sin(math.pi*k*t),70)])
        add(f'{e} Diamond Band',f'نوار لوزی {f}',[edge(.42),edge(-.42)]+[np.array([(x-.8/k,0),(x,.28),(x+.8/k,0),(x,-.28),(x-.8/k,0)]) for x in [-.95+1.9*(i+.5)/k for i in range(k)]]); add(f'{e} Heartbeat',f'ضربان {f}',[np.array([(-.95,0)]+[q for i in range(max(1,k//2)) for q in((lambda c,u:[(c-.5*u,0),(c-.3*u,.15),(c-.15*u,0),(c-.05*u,.6),(c+.1*u,-.5),(c+.2*u,0)])(-.95+1.9*(i+.5)/max(1,k//2),1.7/max(1,k//2)))]+[(.95,0)])])
    for n,(e,f) in {3:('Three','سه'),5:('Five','پنج'),7:('Seven','هفت')}.items():
        L=[np.array([(0,-.95),(0,.9)])]
        for i in range(n):
            y=-.6+1.25*i/n
            for s in(1,-1): L.append(np.vstack([P(lambda t:(s*(.55*t),y+.42*t+.16*math.sin(math.pi*t)),0,1,8),P(lambda t:(s*.55*(1-t),y+.42*(1-t)-.1*math.sin(math.pi*t)),0,1,8)]))
        add(f'{e}-Pair Branch',f'شاخه {f}‌برگی',L)
    Z=dict(Orion=('جبار',[(-.45,.8),(.35,.75),(.12,.05),(0,0),(-.12,-.05),(-.35,-.8),(.45,-.72)],[(0,2),(1,2),(2,3),(3,4),(4,5),(2,6),(0,1),(5,6)][:7]),Cassiopeia=('ذات‌الکرسی',[(-.9,.3),(-.45,-.3),(0,.15),(.4,-.35),(.9,.25)],[(0,1),(1,2),(2,3),(3,4)]),Dipper=('ملاقه بزرگ',[(-.95,.45),(-.55,.5),(-.25,.25),(.1,.1),(.2,-.35),(.75,-.4),(.9,.1)],[(0,1),(1,2),(2,3),(3,4),(4,5),(5,6),(6,3)]),Cygnus=('دجاجه',[(0,.9),(0,.35),(0,-.3),(0,-.9),(-.75,.1),(.75,.15)],[(0,1),(1,2),(2,3),(4,1),(1,5)]),Lyra=('شلیاق',[(.1,.9),(-.2,.45),(.3,.35),(0,-.8),(.5,-.85)],[(0,1),(0,2),(1,3),(2,4),(3,4),(1,2)]))
    for e,(f,p,l) in Z.items():
        r=.075; S=[ring(r,10,q) for q in p]
        for a,b in l: a,b=np.array(p[a]),np.array(p[b]); u=(b-a)/np.hypot(*(b-a))*r*1.25; S.append(np.array([a+u,b-u]))
        add(f'{e} Constellation',f'صورت فلکی {f}',S)
    return D
def hard(S):
    t=0
    for p in S:
        d=np.diff(p,axis=0); a=np.unwrap(np.arctan2(d[:,1],d[:,0])) if len(d)>1 else np.zeros(1); t+=np.abs(np.diff(a)).sum()
    return sum(map(W.length,S))+.35*len(S)+.05*t
if __name__=='__main__':
    src=sys.argv[1]; files={}
    for f in sorted(glob.glob(os.path.join(src,'*','*.svg')),key=lambda f:('lorc' not in f,'delapouite' not in f,f)): files.setdefault(os.path.basename(f)[:-4],f)
    fa=dict(l.strip().split(' ',1) for l in open(os.path.join(HERE,'tattoo_names.txt'),encoding='utf8') if ' ' in l); miss=[k for k in fa if k not in files]
    with Pool(8) as p: R=p.map(one,[(k,files[k]) for k in fa if k in files and k not in DROP],chunksize=16)
    long=[k for k,q,_ in R if sum(map(W.length,q))>MAXLEN]; few=[k for k,q,_ in R if sum(map(W.length,q))<3]; R=[r for r in R if r[0] not in long and r[0] not in few]; by=collections.Counter(a for *_,a in R)
    A=[(name(k),fa[k],q) for k,q,_ in R]+[(e,f,[W.rdp(p,.004) for p in W.fit([p*[1,-1] for p in S])]) for e,f,S in drawn()]
    own=json.load(open(os.path.join(HERE,'..','Export','designs.json'))); first=[(k,FA[k],[np.array(p) for p in s]) for k,s in own.items()]
    seenE,seenF=set(own),set(FA.values()); B=[]
    for e,f,S in A:
        if e in seenE or f in seenF: print('TWICE',e,len(S)); continue
        seenE.add(e); seenF.add(f); B.append((hard(S),e,f,S))
    B.sort(key=lambda b:b[0]); n=len(B); H=[b[0] for b in B]; start=36; rows=[]
    def pay(h): return int(round((100+300*max(0,min(1,(h-H[0])/(H[-1]-H[0])))**1.15)/5)*5)
    enc=lambda S:';'.join(' '.join('%d,%d'%(round(x*1000),round(y*1000)) for x,y in p) for p in S)
    for k,f,S in first: rows.append((k,f,OWN[k],pay(hard(S)),enc(S)))
    for i,(h,e,f,S) in enumerate(B): rows.append((e,f,1 if i<start else 2+int((i-start)/(n-start)*(MAXLEVEL-1)),pay(h),enc(S)))
    open(OUT,'w',encoding='utf8',newline='\n').write('\n'.join('|'.join(map(str,r)) for r in rows)+'\n')
    print(len(rows),'designs; missing',miss,'; too long',len(long),'; too small',few); print('by',dict(by)); print('levels',collections.Counter(r[2] for r in rows).most_common(4),'pay',rows[12][3],rows[-1][3],'len',[round(sum(map(W.length,B[int(q*(n-1))][3])),1) for q in(0,.25,.5,.75,1)],os.path.getsize(OUT))
