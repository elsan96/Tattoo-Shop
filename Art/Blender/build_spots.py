"""Where a tattoo can sit on the body: for each place a map from the design square to the skin texture, plus the skin itself (triangles with bone weights), so the game can work on the real surface.
   Also which outfits leave which places bare.   blender -b --python build_spots.py -- F|M [only these places]      -> Content/Data/tattoo_spots_F|M.json"""
import bpy,os,json,sys,math,numpy as np
from mathutils import Vector,Quaternion
from mathutils.bvhtree import BVHTree
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.join(HERE,'..','..','TattooShop','Content','Data','tattoo_spots.json'); N,EDGE=25,1.1
#        name     half size F/M   outfit that shows it F/M
SPOTS=[('arm_l',.030,.032),('arm_r',.030,.032),('hand_l',.023,.026),('hand_r',.023,.026),('neck',.019,.021),('upper_l',.034,.040),('upper_r',.034,.040),('calf_l',.036,.040),('calf_r',.036,.040)]
def run(G,I):
    bpy.ops.wm.open_mainfile(filepath=os.path.join(HERE,f'Person{I}_wardrobe.blend')); M=[]
    for i in range(14):
        o=bpy.data.objects[f'V{G}{i}']; me=o.data; me.calc_loop_triangles(); names=[(m.name if m else '') for m in me.materials]; V=np.empty(len(me.vertices)*3,np.float32); me.vertices.foreach_get('co',V); V=V.reshape(-1,3)
        T=np.array([t.vertices[:] for t in me.loop_triangles]); L=np.array([t.loops[:] for t in me.loop_triangles]); S=np.array([('_Skin' in names[t.material_index]) for t in me.loop_triangles]); M.append((o,V,T,L,S,BVHTree.FromPolygons([Vector(v) for v in V],T.tolist())))
    old=set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=os.path.join(HERE,'..','Export','Wardrobe',f'SK_{G}_Outfit0.fbx'),use_anim=False); rig=next(o for o in bpy.data.objects if o not in old and o.type=='ARMATURE'); B={b.name:(rig.matrix_world@b.head_local) for b in rig.data.bones}; NEXT=dict(lowerarm='hand',upperarm='lowerarm',calf='foot',neck_01='head')
    H=lambda n:Vector(B[n]); E=lambda n:Vector(B[NEXT[n] if n in NEXT else NEXT[n[:-2]]+n[-2:]]); res={}
    def aim(s,dt=0):   # a point inside, the way out, and up on the design
        k=-1 if s.endswith('_r') else 1; x='_l' if k>0 else '_r'
        if s.startswith('arm'): a,e=H('lowerarm'+x),E('lowerarm'+x); return a.lerp(e,.45+dt),Vector((k*.9,0,.55)),a-e
        if s.startswith('hand'): a,e=H('hand'+x),H('middle_01'+x); return a.lerp(e,.55+dt),Vector((k*.75,.15,.65)),a-e
        if s.startswith('upper'): a,e=H('upperarm'+x),E('upperarm'+x); return a.lerp(e,.46+dt),Vector((k*.95,-.25,.35)),a-e
        if s.startswith('calf'): a,e=H('calf'+x),E('calf'+x); return a.lerp(e,.42+dt),Vector((k*.55,-.8,0)),a-e
        if s=='neck': return H('neck_01').lerp(E('neck_01'),.12+dt),Vector((1,-.33,0)),Vector((0,0,1))
        c=(H('clavicle_l')+H('clavicle_r'))/2; return Vector((.075,H('spine_03').y,c.z-(.05 if G=='F' else .06)-dt*.1)),Vector((.1,-1,.25)),Vector((0,0,1))
    for si,(s,hf,hm) in enumerate(SPOTS):
      if ONLY and s not in ONLY: continue
      half=hf if G=='F' else hm; best=None
      for dt,turn in sorted(((a,b) for a in(-.15,0,.15) for b in(-40,-20,0,20,40)),key=lambda q:abs(q[0])*100+abs(q[1])):
        c,n,up=aim(s,dt); n=(n-up.normalized()*n.dot(up.normalized())).normalized() if s!='chest' else n.normalized(); n=Quaternion(up,math.radians(turn))@n; got=None; tries=0
        for i,(o,V,T,L,S,bvh) in enumerate(M):
            h=bvh.ray_cast(c+n*.3,-n,.6)
            if h[0] is None or not S[h[2]] or tries>2 or (got and got[0]<1.5): continue
            tries+=1
            uvl=o.data.uv_layers[0].data; UV=np.empty(len(uvl)*2,np.float32); uvl.foreach_get('uv',UV); UV=UV.reshape(-1,2); st=np.flatnonzero(S); P3=V[T[st]].astype(float); P2=UV[L[st]].astype(float)
            def jac(t,nrm):   # texture per metre along side and up on one triangle
                a,q,r=P3[t]; ua,uq,ur=P2[t]; nn=np.cross(q-a,r-a); nn/=np.linalg.norm(nn); nn*=np.sign(nn@nrm) or 1; u=np.array(up)-nn*(np.array(up)@nn); u/=np.linalg.norm(u); sd=np.cross(u,nn); E2=np.stack([q-a,r-a]); U2=np.stack([uq-ua,ur-ua]); out=[]
                for d in (sd,u): w=np.linalg.lstsq(E2.T,d,rcond=None)[0]; out.append(w@U2)
                return np.array(out)
            t0=int(np.flatnonzero(st==h[2])[0]); a,q,r=P3[t0]; w=np.linalg.lstsq(np.stack([q-a,r-a]).T,np.array(h[0])-a,rcond=None)[0]; cen=P2[t0][0]+w@np.stack([P2[t0][1]-P2[t0][0],P2[t0][2]-P2[t0][0]]); J=jac(t0,np.array(n))*half
            e1=P2[:,1]-P2[:,0]; e2=P2[:,2]-P2[:,0]; det=e1[:,0]*e2[:,1]-e1[:,1]*e2[:,0]; det[abs(det)<1e-14]=1e-14
            def look(uv):
                d=uv-P2[:,0]; b1=(d[:,0]*e2[:,1]-d[:,1]*e2[:,0])/det; b2=(e1[:,0]*d[:,1]-e1[:,1]*d[:,0])/det; m=np.minimum(np.minimum(b1,b2),1-b1-b2); t=int(m.argmax()); return t,b1[t],b2[t],m[t]
            for _ in range(3):   # use the average over the middle, not one triangle
                g=np.linspace(-.7,.7,9); Js=[]; 
                for y in g:
                    for x in g: t,_,_,m=look(cen+J[0]*x+J[1]*y); Js.append(jac(t,np.array(n))*half) if m>-1e-3 else None
                J=np.median(Js,0)
            g=np.linspace(-EDGE,EDGE,N); pts=[]; worst=1; pos=[]
            for y in g:
                for x in g: t,b1,b2,m=look(cen+J[0]*x+J[1]*y); worst=min(worst,m); pts.append((t,b1,b2)); pos.append(P3[t][0]*(1-b1-b2)+P3[t][1]*b1+P3[t][2]*b2)
            pos=np.array(pos); gap=max(np.linalg.norm(np.diff(pos.reshape(N,N,3),axis=a),axis=2).max() for a in(0,1))/(half*2*EDGE/(N-1)); 
            if got is None or gap<got[0]: got=(gap,worst,i,cen,J,[(st[t],b1,b2) for t,b1,b2 in pts],pos)
        if not got or got[0]>2: continue
        gap,worst,i,cen,J,pts,pos=got; o,V,T,L,S,_=M[i]; ids={}; vt=[]; gn=o.vertex_groups if len(o.vertex_groups) else o.data.vertex_groups
        def vid(v):
            if v not in ids:
                w=sorted(((g.weight,gn[g.group].name) for g in o.data.vertices[v].groups if g.weight>.004),reverse=True)[:8]; tot=sum(x for x,_ in w); ids[v]=len(vt); vt.append([round(float(x),5) for x in V[v]]+[[[nm,round(x/tot,4)] for x,nm in w]])
            return ids[v]
        P=[[vid(int(T[t][0])),vid(int(T[t][1])),vid(int(T[t][2])),round(float(b1),4),round(float(b2),4)] for t,b1,b2 in pts]
        # which outfits leave it bare
        nr=[]
        for t,_,_ in pts: a,q,r=(V[x].astype(float) for x in T[t]); k=np.cross(q-a,r-a); k/=np.linalg.norm(k); nr.append(k*(np.sign(k@np.array(n)) or 1) if s!='x' else k)
        inner=[j for j in range(N*N) if abs(g[j%N])<=1 and abs(g[j//N])<=1]; bare=[]
        for oi,(_,_,_,_,S2,bv) in enumerate(M):
            ok=0
            for j in inner[::2]:
                p,k=Vector(pos[j]),Vector(nr[j]); h=bv.ray_cast(p+k*.09,-k,.094); ok+=h[0] is not None and bool(S2[h[2]]) and abs(h[3]-.09)<.002
            if ok/len(inner[::2])>.985: bare.append(oi)
        score=len(bare)-abs(turn)/90-abs(dt)*2-max(0,gap-1.4)*8
        if best is None or score>best[0]: best=(score,dict(c=[round(float(v),6) for v in cen],x=[round(float(v),6) for v in J[0]],y=[round(float(v),6) for v in J[1]],half=half,bare=bare,verts=vt,pts=P),(G,s,'moved',dt,turn,'from outfit',i,'gap %.2f inside %.3f'%(gap,worst),'verts',len(vt),'bare',bare))
      if best: res[s]=best[1]; print('SPOT',*best[2],flush=True)
      else: print('NO SKIN',G,s)
    return res
a=sys.argv[sys.argv.index('--')+1:]; ONLY=a[1:]; OUT=OUT.replace('.json','_'+a[0]+'.json'); old=json.load(open(OUT)) if ONLY else {}; old.update(run(a[0],'FM'.index(a[0]))); json.dump({k:v for k,v in old.items() if k in [s[0] for s in SPOTS]},open(OUT,'w'),separators=(',',':'))
