"""Turns strand hairstyles (MakeHuman hair editor pack, CC0, by Tomas Klecer) into game-ready hair cards that fit a given head."""
import bpy,math,random,os
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from mathutils.noise import noise_vector
HERE=os.path.dirname(os.path.abspath(__file__)); LIB=os.path.join(HERE,'..','Assets','hair_styles.blend')

def strand_atlas(path,W=2048,H=2048):
    """Four upright cards of fine strands, thick to wispy, root at the top; the rightmost sliver is solid, for the scalp."""
    rng=np.random.default_rng(7); A=np.zeros((H,W),np.float32); C=np.full((H,W),.42,np.float32); cw=int(W*.24); t=np.linspace(0,1,H)
    for k,(n,wid) in enumerate(((150,3.2),(105,3.0),(64,2.7),(30,2.4))):
        x0=k*cw; order=rng.permutation(n)
        for i in order:
            u=(i+rng.uniform(.1,.9))/n; clump=round(u*9)/9; pull=rng.uniform(.15,.75); L=rng.uniform(.72,1.0) if rng.random()<.75 else rng.uniform(.4,.75)
            x=u+(clump-u)*pull*t**1.6+.012*np.sin(t*rng.uniform(3,9)+rng.uniform(0,6.3))*t; x=np.clip(x,.012,.988)*cw+x0
            w=wid*rng.uniform(.65,1.25)*np.clip((L-t)/.22,0,1)**.7*np.clip(.55+t*6,0,1); br=rng.uniform(.30,.62)*(.72+.28*np.clip(t*4,0,1))
            for d in range(-4,5):
                xi=np.floor(x).astype(int)+d; a=np.clip(w/2+.5-np.abs(xi+.5-x),0,1); ok=(xi>=x0)&(xi<x0+cw)&(a>0); r=np.nonzero(ok)[0]; c=xi[ok]; a=a[ok]; sh=1-.35*np.abs(d)/4
                C[r,c]=C[r,c]*(1-a)+br[r]*sh*a; A[r,c]=np.maximum(A[r,c],a)
    s=int(W*.965); nz=rng.random((H,W-s)); nz=(nz+np.roll(nz,1,0)+np.roll(nz,2,0)+np.roll(nz,3,0)+np.roll(nz,4,0)); nz=(nz-nz.min())/(nz.max()-nz.min()); g=(1-t)[:,None]*1.5-.25   # fades out towards the bottom: soft hairline
    A[:,s:]=np.clip((g-nz)*5+.5,0,1); C[:,s:]=.30+.14*nz
    # colour bleeds outwards so the mip levels stay clean
    im=bpy.data.images.new('strands',W,H,alpha=True); px=np.stack([C,C,C,A],-1)[::-1]; im.pixels.foreach_set(px.astype(np.float32).ravel()); im.filepath_raw=path; im.file_format='PNG'; im.save(); return im

def scalp_frame(body,eyes):
    bpy.context.view_layer.update(); ec=[eyes.matrix_world@v.co for v in eyes.data.vertices]; ez=sum(p.z for p in ec)/len(ec)
    dg=bpy.context.evaluated_depsgraph_get(); me=body.evaluated_get(dg).to_mesh(); V=[v.co.copy() for v in me.vertices]; F=[tuple(p.vertices) for p in me.polygons]
    head=[v for v in V if v.z>ez+.02]; top=max(v.z for v in head); c=Vector((0,(min(v.y for v in head)+max(v.y for v in head))/2,ez+.045)); return dict(ez=ez,top=top,c=c,bvh=BVHTree.FromPolygons(V,F),V=V,F=F)

def load_strands(name,body):
    with bpy.data.libraries.load(LIB,link=False) as (a,b): b.objects=[name]
    o=b.objects[0]; bpy.context.collection.objects.link(o); o.data.surface=body; o.parent=body; o.matrix_parent_inverse=body.matrix_world.inverted()
    for m in list(o.modifiers):
        g=m.node_group.name if m.node_group else ''
        if not g.startswith(('Surface Deform','Braid','Roll')): m.show_viewport=False
    bpy.context.view_layer.update(); ev=o.evaluated_get(bpy.context.evaluated_depsgraph_get()); d=ev.data; P=np.empty(len(d.points)*3,np.float32); d.points.foreach_get('position',P); P=P.reshape(-1,3); mw=np.array(o.matrix_world)
    P=P@mw[:3,:3].T+mw[:3,3]; out=[P[c.first_point_index:c.first_point_index+c.points_length].copy() for c in d.curves if c.points_length>1]; bpy.data.objects.remove(o); return out

def resample(P,n):
    s=np.r_[0,np.cumsum(np.linalg.norm(np.diff(P,axis=0),axis=1))]
    if s[-1]<1e-6: return np.repeat(P[:1],n,0),0
    q=np.linspace(0,s[-1],n); return np.stack([np.interp(q,s,P[:,k]) for k in range(3)],1),s[-1]

def cards(name,strands,fr,mat,width=.011,seg=7,spread=.004,copies=1,lift=.002,mix=(.45,.35,.15,.05),roll=22,seed=1,cap=None,clear=.0025):
    """strands: list of (n,3) arrays from root to tip."""
    rnd=random.Random(seed); vs=[]; fs=[]; uv=[]; c=fr['c']; bvh=fr['bvh']
    for S in strands:
        for q in range(copies):
            P,L=resample(np.asarray(S,float),seg+1)
            if L<.004: continue
            jit=Vector((rnd.gauss(0,1),rnd.gauss(0,1),rnd.gauss(0,1)))*spread; ph=rnd.random()*50; r=rnd.random(); col=0; acc=0
            for i,m in enumerate(mix):
                acc+=m
                if r<acc: col=i; break
            u0=col*.24+.004; u1=u0+.232; 
            if rnd.random()<.5: u0,u1=u1,u0
            ang=math.radians(rnd.uniform(-roll,roll)); w0=width*rnd.uniform(.75,1.3); pts=[]
            for i in range(seg+1):
                t=i/seg; p=Vector(P[i])+jit*(.4+.6*t)+noise_vector(Vector((ph,t*2.2,0)))*spread*t*1.5; h=bvh.find_nearest(p)
                if h[0] is not None:   # keep every card outside the skin
                    dd=(p-h[0]).dot(h[1]); need=clear+lift*(.3+rnd.random()*.2)
                    if dd<need and (p-h[0]).length<.05: p=p+h[1]*(need-dd)
                pts.append(p)
            base=len(vs)
            for i,p in enumerate(pts):
                t=i/seg; tan=(pts[min(i+1,seg)]-pts[max(i-1,0)]); tan=tan.normalized() if tan.length>1e-6 else Vector((0,0,-1))
                ax=Vector((c.x,c.y,min(max(p.z,c.z-.02),c.z+.03))); out=(p-ax); out=(out-tan*out.dot(tan)); out=out.normalized() if out.length>1e-5 else Vector((0,-1,0)); side=tan.cross(out).normalized(); side=side*math.cos(ang)+out*math.sin(ang)
                w=w0*(.75+.35*math.sin(math.pi*min(1,t*1.1)))*.5; vs+=[p-side*w,p+side*w]; uv+=[(u0,1-t*.995),(u1,1-t*.995)]
            for i in range(seg): a=base+2*i; fs.append((a,a+1,a+3,a+2))
    if cap:   # hair-coloured layer on the scalp, so no skin shines through
        lo,off=cap; keep=[f for f in fr['F'] if any(lo(fr['V'][k])>0 for k in f)]; m={}; nr={}
        for f in keep:
            a,b,d=[fr['V'][k] for k in f[:3]]; n=(b-a).cross(d-a)
            for k in f: nr[k]=nr.get(k,Vector())+n
        for f in keep:
            for k in f:
                if k not in m: m[k]=len(vs); vs.append(fr['V'][k]+nr[k].normalized()*off); uv.append((.970+.024*((fr['V'][k].y*37+fr['V'][k].x*23)%1),.03+.94*max(0,min(1,lo(fr['V'][k])))))
            fs.append(tuple(m[k] for k in f))
    me=bpy.data.meshes.new(name); me.from_pydata(vs,[],fs); l=me.uv_layers.new(name='UVMap'); idx=np.empty(len(me.loops),np.int32); me.loops.foreach_get('vertex_index',idx); l.data.foreach_set('uv',np.asarray(uv,np.float32)[idx].ravel()); me.materials.append(mat); [setattr(p,'use_smooth',True) for p in me.polygons]
    o=bpy.data.objects.new(name,me); bpy.context.collection.objects.link(o); return o

def cut(S,z,rnd,var=.012):
    """Trims strands at a height, a little uneven."""
    out=[]
    for P in S:
        k=np.nonzero(P[:,2]<z+rnd.uniform(-var,var))[0]; P=P[:k[0]+1] if len(k) else P
        if len(P)>1: out.append(P)
    return out

# ------------------------------------------------------------------ styles, grown from the roots of the pack's shoulder-length hair
class Head:
    def __init__(s,body,fr,seed=3):
        s.fr=fr; s.c=fr['c']; s.rnd=random.Random(seed); s.b=fr['bvh']; s.body=body; k0=(fr['top']-fr['ez'])/.1065; R=[(Vector(p[0])-Vector((0,-.0503,1.585)))*k0+s.c for p in load_strands('hair_to_shoulder',body)]   # the pack's head is the woman's
        from mathutils.kdtree import KDTree
        s.k=KDTree(len(R)); [s.k.insert(p,i) for i,p in enumerate(R)]; s.k.balance(); s.R=[]
        for p in R:
            if not (p.z<s.c.z-.045 and p.y<s.c.y-.012) and p.z>s.c.z-.125: s.root(p)
        fy=min(p.y for p in R if abs(p.x)<.03 and p.z>s.c.z)+.006   # the pack leaves its parting bare: fill the crown
        for i in range(900):
            q=Vector((s.rnd.uniform(-.06,.06),s.rnd.uniform(fy,s.c.y+.09),s.c.z+.12)); h=s.b.ray_cast(q,Vector((0,0,-1)))
            if h[0] is not None and h[0].z>s.c.z+.022: s.root(h[0])
        s.k=KDTree(len(s.R)); [s.k.insert(p[0],i) for i,p in enumerate(s.R)]; s.k.balance()
        s.neck=fr['ez']-.13
    def root(s,p):
        h=s.b.find_nearest(p)
        if h[0] is not None: s.R.append((h[0]+h[1]*.0005,h[1].copy()))
    def roots(s,n,ok=lambda p:True):
        """n roots, denser than the pack's by walking between neighbours."""
        good=[r for r in s.R if ok(r[0])]; out=[]
        while len(out)<n and good:
            p,_=s.rnd.choice(good); near=s.k.find_n(p,5); q=near[s.rnd.randrange(len(near))][0]; m=p.lerp(q,s.rnd.random()); h=s.b.find_nearest(m)
            if ok(h[0]): out.append((h[0]+h[1]*.0005,h[1].copy()))
        return out
    def cap(s,ok=lambda p:True): return (lambda v:(1.15-(s.k.find(v)[2]-.003)/.010 if v.z>s.neck and ok(v) else -1),.0012)
    def grow(s,root,L,comb,start,k=.35,layer=.008,n=14,body=.016,wave=0,freq=2.2,hug=0):
        p,nr=root; d=start.normalized(); st=L/n; P=[np.array(p)]; ph=s.rnd.random()*40; p=p.copy()
        for i in range(n):
            t=(i+1)/n; g=comb(p,t)
            if g is None: break
            if hug and p.z>s.fr['ez']-.01:   # lie along the skull instead of flying off it
                o=(p-s.c).normalized(); g=g.normalized(); g=g-o*max(0,g.dot(o))-o*hug; d=d-o*max(0,d.dot(o))*min(1,t*2.5)
            d=(d*(1-k)+g.normalized()*k).normalized(); p=p+d*st; h=s.b.find_nearest(p)
            if h[0] is not None:
                need=(layer*min(1,t*5) if p.z>s.neck else max(layer,body)); dd=(p-h[0]).dot(h[1]); near=(p-h[0]).length
                if dd<need and near<.07: p=p+h[1]*(need-dd)
            q=p.copy()
            if wave: q+=noise_vector(Vector((ph,t*freq*L*8,0)))*wave*t+Vector((math.sin(t*L*freq*22+ph),math.cos(t*L*freq*22+ph),0))*wave*.6*min(1,t*2)
            P.append(np.array(q))
        return np.array(P)

def styles(body,fr,mt):
    H=Head(body,fr); r=H.rnd; c=H.c; ez=fr['ez']; V=Vector; top=fr['top']; u=r.uniform
    back=lambda p:p.y>c.y+.01
    def make(n,S,w=.011,seg=7,cap=None,**k): return cards(n,S,fr,mt,width=w,seg=seg,cap=cap,**k)
    def fuzz(ok=lambda p:True,L=.011,n=1500,dirn=V((0,.35,-1))): return [H.grow(x,L*u(.7,1.3),lambda p,t:dirn,x[1]*.35+dirn*.6,k=.3,layer=.001,n=3) for x in H.roots(n,ok)]
    def part_long(L0,px=.012,wave=.0,n=1150,layer=(.004,.020),stop=None):
        S=[]
        for x in H.roots(n):
            p0=x[0]; s=1 if p0.x>px else -1; front=max(0,min(1,(c.y-p0.y)/.08)); high=max(0,min(1,(p0.z-ez-.03)/.07))
            def comb(p,t,s=s,front=front):
                bk=max(0,min(1,(p.y-c.y+.01)/.055))   # hair at the back falls straight down instead of parting
                if p.z>c.z+.012: return V((s*.9*(1-.88*bk),.30*front+.15,-.45-.4*bk))
                if p.z>ez-.10: return V((s*.10*(1-bk)-p.x*2.5*bk,.20*front*(p.y<c.y-.015),-1))
                return V((-p.x*1.2,.0,-1))
            S.append(H.grow(x,L0*u(.88,1.08)-(.04 if high<.3 else 0),comb,x[1]*.6+V((s*.5*(1-.85*max(0,min(1,(p0.y-c.y+.01)/.055))),.2*front,.1)),k=.42,layer=u(*layer),n=22,wave=wave,hug=.35))
        return cut(S,stop,r) if stop else S
    def tied(tie,n=900,layer=(.002,.007)):
        S=[]
        for x in H.roots(n):
            def comb(p,t):
                d=tie-p; low=tie.z<ez; return None if d.length<.013 else (V((p.x*4,1,.10 if p.z<c.z+.03 else -.05)) if low and p.y<c.y+.02 else d)
            S.append(H.grow(x,(tie-x[0]).length*1.45+.01,comb,(V((0,1,.1)) if tie.z<ez else (tie-x[0]).normalized())+x[1]*.25,k=.55,layer=u(*layer),n=16,hug=.15 if tie.z<ez else 0))
        return S
    def tail(tie,L,out,n=230,spread=.016,wave=.003,kk=.22):
        S=[]
        for i in range(n):
            a=u(0,6.283); o=V((math.cos(a),0,math.sin(a)))*spread*math.sqrt(r.random()); S.append(H.grow((tie+o*.45,V(out)),L*u(.75,1.05),lambda p,t:V((-(p.x-tie.x)*2,.06,-1)),V(out)+o*18,k=kk,layer=.006+u(0,.012),n=14,wave=wave))
        return S
    def ball(cn,R,n=170):
        S=[]
        for i in range(n):
            ax=V((r.gauss(0,1),r.gauss(0,1),r.gauss(0,1))).normalized(); e=ax.orthogonal().normalized(); f=ax.cross(e); a0=u(0,6.283); rr=R*u(.82,1.05); S.append(np.array([cn+(e*math.cos(a0+t*.28)+f*math.sin(a0+t*.28))*rr for t in range(10)]))
        return S
    def afro(n=2100,L=.075,curl=.007):
        S=[]
        for x in H.roots(n):
            o=(x[0]-c).normalized(); o=(o+x[1]*.4+V((r.gauss(0,.16),r.gauss(0,.16),r.gauss(0,.16)))).normalized(); e=o.orthogonal().normalized(); f=o.cross(e); LL=L*u(.7,1.05)*(.72 if x[0].y<c.y-.05 else 1)*(.55+.45*max(0,min(1,(x[0].z-ez+.05)/.10))); ph=u(0,6.283); tn=u(1.6,2.6); S.append(np.array([x[0]+o*LL*t+(e*math.cos(ph+t*tn*6.28)+f*math.sin(ph+t*tn*6.28))*curl*min(1,t*3) for t in np.linspace(0,1,9)]))
        return S
    def short(n,L,comb,lift=.6,ok=lambda p:True,k=.3,layer=(.003,.012),wave=.002,hug=0): return [H.grow(x,L(x[0])*u(.75,1.15),comb,x[1]*lift+comb(x[0],0).normalized()*.6,k=k,layer=u(*layer),n=8,wave=wave,hug=hug) for x in H.roots(n,ok)]
    def curls(n,L,ok,rad=.008):
        S=[]
        for x in H.roots(n,ok):
            o=(x[1]+V((r.gauss(0,.35),r.gauss(0,.35)-.25,r.gauss(0,.2)))).normalized(); e=o.orthogonal().normalized(); f=o.cross(e); LL=L*u(.7,1.15); ph=u(0,6.283); S.append(np.array([x[0]+o*LL*t+V((0,0,-.25*LL))*t*t+(e*math.cos(ph+t*9)+f*math.sin(ph+t*9))*rad*min(1,t*3) for t in np.linspace(0,1,9)]))
        return S
    def braid(tie,L,R=.013):
        S=[]
        cl=lambda t:tie+V((0,.028*math.sin(min(1,t*3)*1.57)-.02*t,-L*t)); 
        for i in range(3):
            for j in range(34):
                a=u(0,6.283); o=V((math.cos(a),math.sin(a),0))*R*.62*u(.8,1); P=[]
                for t in np.linspace(0,1,44): f=t*L*62+i*2.0944; q=1-.45*t; P.append(np.array(cl(t)+(V((math.sin(f)*R*1.05,math.sin(2*f)*R*.55,0))+o)*q))
                S.append(np.array(P))
        fx=[]
        for P in S:   # keep it off the back
            for k in range(len(P)):
                p=V(P[k]); h=H.b.find_nearest(p); dd=(p-h[0]).dot(h[1]); 
                if (p-h[0]).length<.08: P[k]=P[k]+np.array(h[1])*max(0,.03-cl_d(cl(k/43),H.b))
        return S,cl(1)
    def cl_d(p,b): h=b.find_nearest(p); return (p-h[0]).dot(h[1])
    side=lambda p:abs(p.x)>.044 or p.z<ez+.035; hawk=lambda p:abs(p.x)<.024 and p.z>ez-.04; topz=lambda p:not side(p)
    solid=(.8,.2,0,0); D={}
    def sty(f): D[f.__name__]=f; return f
    @sty
    def long(): return [make('h',part_long(.44,wave=.0035,n=1300),w=.013,seg=11,cap=H.cap(),mix=(.5,.3,.15,.05))]
    @sty
    def bob():
        S=part_long(.30,px=.0,n=1200,stop=ez-.105,layer=(.005,.022)); B=[]
        for x in H.roots(240,lambda p:p.y<c.y-.045 and p.z>ez+.045 and abs(p.x)<.058): B.append(H.grow(x,.105,lambda p,t:V((p.x*1.5,-.9 if p.z>ez+.075 else 0,-.35 if p.z>ez+.075 else -1)),x[1]*.5+V((0,-1,.1)),k=.45,layer=u(.004,.012),n=12,hug=.3))
        return [make('h',S,w=.013,seg=8,cap=H.cap(),mix=(.6,.3,.1,0)),make('b',cut(B,ez+.017,r,.003),w=.010,seg=6,mix=(.5,.4,.1,0),roll=8)]
    @sty
    def pony():
        t=V((0,c.y+.108,c.z+.055)); return [make('h',tied(t),w=.012,seg=7,cap=H.cap(),mix=(.85,.15,0,0),roll=8),make('t',tail(t,.36,(0,.9,.45)),w=.013,seg=10,mix=(.4,.35,.2,.05)),make('k',ball(t,.012,40),w=.008,seg=5,mix=(1,0,0,0))]
    @sty
    def afro_(): return [make('h',afro(),w=.013,seg=6,cap=H.cap(),mix=(.35,.4,.25,0),roll=80,spread=.002)]
    @sty
    def braid_():
        t=V((0,c.y+.080,ez-.065)); S,e=braid(t,.30); return [make('h',tied(t,1000),w=.012,seg=7,cap=H.cap(),mix=(.85,.15,0,0),roll=8),make('t',S,w=.009,seg=40,mix=(.8,.2,0,0),roll=15,spread=.0008),make('e',tail(e,.055,(0,.1,-1),50,.007,.001),w=.008,seg=4)]
    @sty
    def pixie():
        comb=lambda p,t:V((.55,-.75,-.25)) if p.z>c.z+.02 and p.y<c.y+.03 else V((p.x*2,.35,-1)); return [make('h',short(1500,lambda p:.085 if p.z>c.z+.015 else .05,comb,k=.42,layer=(.003,.016),hug=.3),w=.011,seg=6,cap=H.cap(),mix=(.5,.35,.15,0))]
    @sty
    def mohawk():
        S=[H.grow(x,.105*u(.85,1.08),lambda p,t:V((0,.30,1)) if p.y<c.y+.04 else V((0,1,.35)),x[1],k=.25,layer=.0,n=7) for x in H.roots(620,hawk)]
        return [make('h',S,w=.012,seg=6,mix=(.5,.35,.15,0),roll=70,spread=.002),make('f',fuzz(lambda p:not hawk(p),.007,1700),w=.006,seg=2,cap=H.cap(),roll=8,mix=(.3,.5,.2,0))]
    @sty
    def buns():
        A=[V((s*.062,c.y+.030,c.z+.075)) for s in(1,-1)]; S=[]
        for x in H.roots(950):
            t=A[0 if x[0].x>0 else 1]; S.append(H.grow(x,(t-x[0]).length*1.4+.01,lambda p,q,t=t:None if (t-p).length<.02 else t-p,(t-x[0]).normalized()+x[1]*.25,k=.55,layer=u(.002,.006),n=12))
        o=[make('h',S,w=.012,seg=7,cap=H.cap(),mix=(.85,.15,0,0),roll=8)]
        for t in A: o.append(make('b',ball(t+(t-c).normalized()*.018,.034,230),w=.013,seg=8,mix=(.8,.2,0,0),roll=10,spread=.002))
        return o
    @sty
    def messy():
        comb=lambda p,t:V((r.gauss(0,.4),-.55,.25)) if p.z>c.z+.03 else V((p.x,.3,-1)); return [make('h',short(1500,lambda p:.055 if p.z>c.z+.02 else .024,comb,lift=.9,k=.3,layer=(.002,.012)),w=.010,seg=5,cap=H.cap(),mix=(.4,.4,.2,0),roll=35)]
    @sty
    def undercut():
        comb=lambda p,t:V((.75,.25,-.02 if p.x<.03 else -.55)); return [make('h',short(800,lambda p:.105,comb,lift=.9,ok=topz,k=.42,layer=(.006,.022),hug=.22),w=.012,seg=7,mix=(.6,.3,.1,0)),make('f',fuzz(side,.007,1500),w=.006,seg=2,cap=H.cap(),roll=8,mix=(.3,.5,.2,0))]
    @sty
    def spiky():
        comb=lambda p,t:V(((p.x)*6,(p.y-c.y)*3+.1,.75)) if p.z>c.z+.02 else V((p.x,.5,-.8)); return [make('h',short(1300,lambda p:.055 if p.z>c.z+.016 else .02,comb,lift=1.2,k=.2,layer=(.001,.004),wave=.001),w=.011,seg=5,cap=H.cap(),mix=(.25,.45,.3,0),roll=60)]
    @sty
    def longm(): return [make('h',part_long(.29,px=-.008,wave=.005,n=1250),w=.013,seg=9,cap=H.cap(),mix=(.45,.33,.17,.05))]
    @sty
    def manbun():
        t=V((0,c.y+.085,c.z+.062)); return [make('h',tied(t,950),w=.012,seg=7,cap=H.cap(),mix=(.8,.2,0,0),roll=8),make('b',ball(t+V((0,.018,.012)),.027,170),w=.011,seg=8,mix=(.8,.2,0,0),roll=10)]
    @sty
    def curly(): return [make('h',curls(1500,.055,topz),w=.011,seg=7,mix=(.4,.4,.2,0),roll=70),make('f',fuzz(side,.010,1500),w=.009,seg=2,cap=H.cap(),mix=(.35,.5,.15,0))]
    return D
ORDER={'F':['long','bob','pony','afro_','braid_','pixie','mohawk','buns'],'M':['messy','undercut','spiky','afro_','longm','manbun','mohawk','curly']}
