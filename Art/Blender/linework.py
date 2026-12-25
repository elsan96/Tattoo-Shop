"""Turns filled SVG drawings into single tattoo lines on a -1..1 square (y up). Plain python + numpy."""
import re,math,numpy as np
NUM=re.compile(r'[MmLlHhVvCcSsQqTtAaZz]|[-+]?(?:\d*\.\d+|\d+\.?)(?:[eE][-+]?\d+)?')
def tokens(d):
    """Arc flags may be written without spaces, so arcs are split by hand."""
    out=[]; i=0; cmd=''; k=0
    sep=re.compile(r'[\s,]*')
    while True:
        i=sep.match(d,i).end()
        if i>=len(d): return out
        if d[i].isalpha() and d[i] not in 'eE': cmd=d[i]; out.append(cmd); i+=1; k=0; continue
        if cmd in 'Aa' and k%7 in (3,4): out.append(float(d[i])); i+=1; k+=1; continue
        m=NUM.match(d,i)
        if not m: return out
        out.append(float(m.group())); i=m.end(); k+=1
def path(d,step=5.):
    T=tokens(d); i=0; P=[]; cur=None; x=y=sx=sy=0.; last=None; c=''
    def bez(*q):
        n=max(2,int(sum(math.dist(a,b) for a,b in zip(q,q[1:]))/step)); t=np.linspace(0,1,n+1)[1:,None]; q=[np.array(p) for p in q]
        r=(1-t)**3*q[0]+3*(1-t)**2*t*q[1]+3*(1-t)*t*t*q[2]+t**3*q[3] if len(q)==4 else (1-t)**2*q[0]+2*(1-t)*t*q[1]+t*t*q[2]; cur.extend(map(tuple,r))
    while i<len(T):
        if isinstance(T[i],str): c=T[i]; i+=1
        r=c.islower(); C=c.upper(); n={'M':2,'L':2,'H':1,'V':1,'C':6,'S':4,'Q':4,'T':2,'A':7,'Z':0}[C]; a=T[i:i+n]; i+=n
        if C=='Z':
            if cur: cur.append((sx,sy))
            x,y=sx,sy; last=None; cur=None
            continue
        if len(a)<n or any(isinstance(v,str) for v in a): break
        if C=='M':
            x,y=(x+a[0],y+a[1]) if r else (a[0],a[1]); sx,sy=x,y; cur=[(x,y)]; P.append(cur); c='l' if r else 'L'; last=None; continue
        if cur is None: cur=[(x,y)]; P.append(cur)
        o=(x,y)
        if C in 'LHV':
            nx=(a[0]+(x if r else 0)) if C in 'LH' else x; ny=(a[-1]+(y if r else 0)) if C in 'LV' else y; k=max(1,int(math.hypot(nx-x,ny-y)/step)); cur.extend((x+(nx-x)*j/k,y+(ny-y)*j/k) for j in range(1,k+1)); x,y=nx,ny; last=None; continue
        if C=='A':
            rx,ry,ph,la,sw,nx,ny=a; 
            if r: nx+=x; ny+=y
            cur.extend(arc(x,y,abs(rx),abs(ry),math.radians(ph),la,sw,nx,ny,step)); x,y=nx,ny; last=None; continue
        p=[(a[j]+(x if r else 0),a[j+1]+(y if r else 0)) for j in range(0,n,2)]
        if C=='C': bez(o,*p); last=('C',p[1])
        elif C=='S': q=(2*x-last[1][0],2*y-last[1][1]) if last and last[0]=='C' else o; bez(o,q,*p); last=('C',p[0])
        elif C=='Q': bez(o,*p); last=('Q',p[0])
        elif C=='T': q=(2*x-last[1][0],2*y-last[1][1]) if last and last[0]=='Q' else o; bez(o,q,*p); last=('Q',q)
        x,y=p[-1]
    return [np.array(p) for p in P if len(p)>2]
def arc(x1,y1,rx,ry,ph,la,sw,x2,y2,step):
    if rx<1e-6 or ry<1e-6 or (x1==x2 and y1==y2): return [(x2,y2)]
    c,s=math.cos(ph),math.sin(ph); dx,dy=(x1-x2)/2,(y1-y2)/2; a,b=c*dx+s*dy,-s*dx+c*dy; L=a*a/rx/rx+b*b/ry/ry
    if L>1: rx*=math.sqrt(L); ry*=math.sqrt(L)
    q=max(0,(rx*rx*ry*ry-rx*rx*b*b-ry*ry*a*a)/(rx*rx*b*b+ry*ry*a*a)); k=(-1 if la==sw else 1)*math.sqrt(q); u,v=k*rx*b/ry,-k*ry*a/rx; cx,cy=c*u-s*v+(x1+x2)/2,s*u+c*v+(y1+y2)/2
    t1=math.atan2((b-v)/ry,(a-u)/rx); t2=math.atan2((-b-v)/ry,(-a-u)/rx); dt=t2-t1
    if sw and dt<0: dt+=2*math.pi
    if not sw and dt>0: dt-=2*math.pi
    n=max(2,int(abs(dt)*max(rx,ry)/step)); return [(cx+rx*math.cos(t)*c-ry*math.sin(t)*s,cy+rx*math.cos(t)*s+ry*math.sin(t)*c) for t in (t1+dt*j/n for j in range(1,n+1))]
def even(p,h):
    d=np.r_[0,np.cumsum(np.hypot(*np.diff(p,axis=0).T))]; L=d[-1]
    if L<1e-6: return p[:1]
    n=max(2,int(round(L/h))); t=np.linspace(0,L,n+1); return np.c_[np.interp(t,d,p[:,0]),np.interp(t,d,p[:,1])]
def length(p): return float(np.hypot(*np.diff(p,axis=0).T).sum())
def rdp(p,e):
    if len(p)<3: return p
    a,b=p[0],p[-1]; d=b-a; n=math.hypot(*d); q=p-a; r=np.abs(q[:,0]*d[1]-q[:,1]*d[0])/n if n>1e-9 else np.hypot(*q.T); i=int(r.argmax())
    return np.vstack([rdp(p[:i+1],e)[:-1],rdp(p[i:],e)]) if r[i]>e else np.array([a,b])
def single(polys,gap=.05,h=.012,small=.16):
    """Two edges of the same thin line become one line; crumbs go."""
    S=[even(p,h) for p in sorted(polys,key=length,reverse=True) if length(p)>small]; kept=[]; K=np.zeros((0,2)); own=int(gap*3.2/h)
    for p in S:
        n=len(p); drop=np.zeros(n,bool)
        if len(K): 
            for a in range(0,n,200): drop[a:a+200]=(((p[a:a+200,None]-K[None])**2).sum(2).min(1)<gap*gap)
        # the way back along a thin tip follows the way there
        closed=math.dist(p[0],p[-1])<1.5*h; use=~drop
        for i in range(own,n):
            if use[i]:
                q=p[:i-own][use[:i-own]]
                if closed: q=q[max(0,own-(n-i)):]
                if len(q) and ((q-p[i])**2).sum(1).min()<(gap*.85)**2: use[i]=False
        i=0
        while i<n:
            if not use[i]: i+=1; continue
            j=i
            while j+1<n and use[j+1]: j+=1
            seg=p[i:j+1]
            if (j-i)*h>small*.7:
                R=np.vstack([K]+[p[:i]]) if i else K   # let the ends touch the line they branch from
                for end in (0,-1):
                    if len(R):
                        dd=((R-seg[end])**2).sum(1); m=dd.argmin()
                        if h*.5<math.sqrt(dd[m])<gap*1.5: seg=np.vstack([R[m],seg]) if end==0 else np.vstack([seg,R[m]])
                kept.append(seg); K=np.vstack([K,p[i:j+1]])
            i=j+1
    return kept
def fit(polys):
    A=np.vstack(polys); lo,hi=A.min(0),A.max(0); c=(lo+hi)/2; k=.95/max((hi-lo).max()/2,1e-6); return [(p-c)*k*np.array([1,-1]) for p in polys]
def svg(text):
    """All shapes but the square background."""
    P=[]
    for d in re.findall(r'<path[^>]*?\sd="([^"]+)"',text):
        if re.sub(r'\s','',d).lower() in('m00h512v512h0z','m0,0h512v512h0z'): continue
        P+=path(d)
    return [p for p in P if not (np.ptp(p[:,0])>505 and np.ptp(p[:,1])>505 and len(p)<430 and length(p)>2030)]
def tidy(polys,e=.006): return [q for q in (rdp(p,e) for p in single(fit(polys))) if len(q)>1]
