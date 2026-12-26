# neon words: a white mask from Blender, the glow added here
import bpy,numpy as np,os
H=os.path.dirname(os.path.abspath(__file__)); O=os.path.join(H,'titles'); os.makedirs(O,exist_ok=True)
S=bpy.context.scene
for o in list(S.objects): bpy.data.objects.remove(o)
R=S.render; R.engine='BLENDER_WORKBENCH'; R.film_transparent=True; R.resolution_x,R.resolution_y,R.resolution_percentage=1920,1080,100; R.image_settings.file_format='PNG'; R.image_settings.color_mode='RGBA'
S.display.shading.light='FLAT'; S.display.shading.color_type='SINGLE'; S.display.shading.single_color=(1,1,1); S.display.render_aa='16'; S.view_settings.view_transform='Standard'
c=bpy.data.cameras.new('c'); c.type='ORTHO'; c.ortho_scale=19.2; C=bpy.data.objects.new('c',c); C.location=(0,0,10); S.collection.objects.link(C); S.camera=C
F=bpy.data.fonts.load(os.path.join(H,'fonts','TiltNeon.ttf'))
def mask(parts):
    obs=[]
    for t,size,x,y,sp in parts:
        d=bpy.data.curves.new('t','FONT'); d.body=t; d.font=F; d.size=size; d.space_character=sp; d.align_x='CENTER'; d.align_y='CENTER'; o=bpy.data.objects.new('t',d); o.location=(x,y,0); S.collection.objects.link(o); obs.append(o)
    R.filepath=os.path.join(O,'m.png'); bpy.ops.render.render(write_still=True); 
    for o in obs: bpy.data.objects.remove(o)
    i=bpy.data.images.load(R.filepath,check_existing=False); a=np.array(i.pixels[:],dtype=np.float32).reshape(1080,1920,4)[:,:,3]; bpy.data.images.remove(i); return a
fy,fx=np.fft.fftfreq(1080)[:,None],np.fft.rfftfreq(1920)[None]
def blur(a,s): return np.maximum(np.fft.irfft2(np.fft.rfft2(a)*np.exp(-2*(np.pi*s)**2*(fx**2+fy**2)),s=a.shape),0)
PINK,CYAN=np.array([1,.10,.50]),np.array([.10,.78,1])
def neon(layers,name):
    rgb=np.zeros((1080,1920,3)); al=np.zeros((1080,1920))
    for a,col in layers:
        g=np.clip(blur(a,5)*.9+blur(a,16)*.9+blur(a,48)*.8,0,1); core=np.clip(blur(a,1.0)*1.05,0,1)
        dark=np.clip(blur(a,30)*1.1,0,.55)                               # keeps the words readable over a bright picture
        A=dark; C=np.zeros((1080,1920,3)); 
        for al2,c2 in ((g,col),(core,col*.25+.78)):
            c2=np.minimum(c2,1); n=al2+A*(1-al2); C=(c2*al2[...,None]+C*(A*(1-al2))[...,None])/np.maximum(n,1e-4)[...,None]; A=n
        n=A+al*(1-A); rgb=(C*A[...,None]+rgb*(al*(1-A))[...,None])/np.maximum(n,1e-4)[...,None]; al=n
    i=bpy.data.images.new(name,1920,1080,alpha=True); i.alpha_mode='STRAIGHT'; i.pixels=np.dstack([rgb,al]).astype(np.float32).ravel(); i.filepath_raw=os.path.join(O,name+'.png'); i.file_format='PNG'; i.save()
low=-3.35
for n,t,col in (('t1','RUN YOUR OWN SHOP',PINK),('t2','1500+ DESIGNS',CYAN),('t3','MAKE IT YOURS',PINK),('t4','PLAY WITH FRIENDS',CYAN)): neon([(mask([(t,2.0,0,low,1.05)]),col)],n)
big=mask([('TATTOO SHOP',2.75,0,.35,1.04)]); sub=mask([('SIMULATOR',.95,0,-1.75,1.5)])
neon([(big,PINK),(sub,CYAN)],'title'); neon([(big,PINK)],'title_a'); print('TITLES',os.listdir(O))
