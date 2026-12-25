"""Wallpapers and tiled floors for the decor page. Seamless, made from the game's own tattoo designs. Plain python + numpy."""
import numpy as np,json,os,struct,zlib,math
H=os.path.dirname(os.path.abspath(__file__)); O=os.path.join(H,'..','Textures'); D=json.load(open(os.path.join(H,'..','Export','designs.json'))); N=1024
def png(name,a):
    a=(np.clip(a,0,1)*255+.5).astype(np.uint8); raw=b''.join(b'\0'+r.tobytes() for r in a); c=lambda t,d: struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
    open(os.path.join(O,name),'wb').write(b'\x89PNG\r\n\x1a\n'+c(b'IHDR',struct.pack('>IIBBBBB',N,N,8,2,0,0,0))+c(b'IDAT',zlib.compress(raw,6))+c(b'IEND',b''))
rng=np.random.default_rng(5); Y,X=np.mgrid[0:N,0:N]/N
grain=sum(np.kron(rng.random((N//k,N//k)),np.ones((k,k))) for k in(1,2,4))/3-.5
def fill(c): return np.ones((N,N,3))*np.array(c)
def stamp(img,name,cx,cy,r,col,w=.0045):
    """Draws a design with wrap-around, so the edges tile."""
    m=np.zeros((N,N),bool); q=int(w*N)+1; yy,xx=np.mgrid[-q:q+1,-q:q+1]; disc=xx**2+yy**2<=(w*N)**2; dy,dx=yy[disc],xx[disc]
    for st in D[name]:
        P=[(cx+x*r,cy-y*r) for x,y in st]
        for (a,b),(c,d) in zip(P,P[1:]):
            n=max(1,int(math.hypot(c-a,d-b)*N/1.5))
            for i in range(n+1): m[(int((b+(d-b)*i/n)*N)+dy)%N,(int((a+(c-a)*i/n)*N)+dx)%N]=True
    img[m]=col
def paper(n,bg,items,extra=None):
    a=fill(bg)
    if extra: extra(a)
    for it in items: stamp(a,*it)
    png(f'T_Paper{n}_D.png',a+grain[...,None]*.035)
G=(.72,.55,.27)
paper('Skulls',(.075,.075,.085),[('Skull',.25,.25,.15,(.62,.60,.56)),('Skull',.75,.75,.15,(.62,.60,.56)),('Bolt',.75,.25,.10,(.60,.08,.14)),('Bolt',.25,.75,.10,(.60,.08,.14))])
paper('Roses',(.09,.17,.15),[('Rose',.25,.25,.19,G),('Rose',.75,.75,.19,G),('Butterfly',.75,.25,.12,(.55,.42,.22)),('Butterfly',.25,.75,.12,(.55,.42,.22))])
def stripes(a): a[(X*8).astype(int)%2==0]=(.42,.07,.12); a[np.abs((X*8)%1-.5)>.47]=G
paper('Stripes',(.12,.05,.07),[],stripes)
paper('Mandala',(.17,.12,.26),[('Mandala',.5,.5,.36,(.55,.45,.72)),('Star',.0,.0,.12,(.70,.55,.80))])
def tile(n,f,gap=.008,cells=4,rough=.0):
    u,v=(X*cells)%1,(Y*cells)%1; i,j=(X*cells).astype(int),(Y*cells).astype(int); a=f(u,v,i,j)+grain[...,None]*.03; g=np.minimum(np.minimum(u,1-u),np.minimum(v,1-v))<gap*cells; a[g]=(.22,.21,.20); png(f'T_Tile{n}_D.png',a)
tile('Checker',lambda u,v,i,j: np.where(((i+j)%2==0)[...,None],(.86,.84,.80),(.055,.055,.06)))
def moor(u,v,i,j):
    r=np.hypot(u-.5,v-.5); k=np.minimum.reduce([np.hypot(u-a,v-b) for a in(0,1) for b in(0,1)]); a=fill((.82,.79,.71)); a[k<.42]=(.10,.25,.30); a[k<.34]=(.82,.79,.71); a[r<.20]=(.55,.16,.13); a[r<.12]=(.82,.79,.71); a[k<.14]=(.10,.25,.30); return a
tile('Moroccan',moor)
print('DECOR OK',sorted(f for f in os.listdir(O) if f.startswith(('T_Paper','T_Tile'))))
