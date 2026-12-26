import bpy,glob,os
H=os.path.dirname(os.path.abspath(__file__)); D=r"C:\Users\sara9\Documents\Tattoo Shop\TattooShop\Saved\ShopTest\trailer"; OUT=r"C:\Users\sara9\Documents\Tattoo Shop\Pictures\trailer_10s.mp4"; SONG=r"C:\Users\sara9\Documents\Tattoo Shop\Music\Menu\Late Answer (1).mp3"
S=bpy.context.scene; S.sequence_editor_create(); E=S.sequence_editor; R=S.render
R.resolution_x,R.resolution_y,R.resolution_percentage,R.fps=1920,1080,100,30; S.view_settings.view_transform='Standard'; S.sequencer_colorspace_settings.name='sRGB'; S.frame_start,S.frame_end=1,300
def key(s,p,L):
    for f,v in L: setattr(s,p,v); s.keyframe_insert(p,frame=f)
def fcurves(a):
    for l in a.layers:
        for st in l.strips:
            for b in st.channelbags: yield from b.fcurves
# cuts sit on the beats of the song (1.0, 2.07, 3.13 ... seconds)
CUT=[('night',1,31,6),('shop',31,63,2),('ink',63,95,2),('done',95,111,4),('pierce',111,127,2),('laser',127,143,43),('mood0',143,155,4),('mood1',155,166,4),('mood2',166,179,4),('face0',179,191,4),('face1',191,206,4),('friends',206,234,2),('title',234,301,0)]
for n,(p,a,b,skip) in enumerate(CUT):
    F=[os.path.basename(x) for x in sorted(glob.glob(os.path.join(D,p+'_*.png')))][skip:skip+b-a]; print('SHOT',p,a,b-a,len(F)); assert len(F)==b-a,p
    s=E.strips.new_image(p,os.path.join(D,F[0]),1+n%2,a)
    for f in F[1:]: s.elements.append(f)
    s.blend_type='ALPHA_OVER'; s.color_multiply={'face0':.72,'laser':.85,'shop':.9}.get(p,1)
    if a>31 and a<234:      # a small punch on the beat
        for q in ('scale_x','scale_y'):
            for f,v in ((a,1.045),(a+7,1.0)): setattr(s.transform,q,v); s.transform.keyframe_insert(q,frame=f)
b=E.strips.new_effect('soft','GAUSSIAN_BLUR',3,234,length=67,input1=E.strips['title']); b.blend_type='ALPHA_OVER'; key(b,'size_x',[(234,0),(246,26)]); key(b,'size_y',[(234,0),(246,26)])
def color(ch,a,b,c,L,mode='ALPHA_OVER'):
    s=E.strips.new_effect('c%d_%d'%(ch,a),'COLOR',ch,a,length=b-a); s.color=c; s.blend_type=mode; key(s,'blend_alpha',L); return s
color(3,1,31,(0,0,0),[(1,1),(12,.05),(24,0),(28,0),(30,.85)])      # out of the dark, and a breath before the hit
color(3,31,37,(1,.75,.9),[(31,.75),(36,0)]); color(5,234,301,(.02,0,.03),[(234,.25),(240,.62),(290,.62),(300,1)])
color(4,234,241,(1,.6,.85),[(234,.7),(240,0)])
def words(n,a,b,L,ch=6):
    s=E.strips.new_image(n+str(a),os.path.join(H,'titles',n+'.png'),ch,a); s.frame_final_duration=b-a; s.blend_type='ALPHA_OVER'; key(s,'blend_alpha',L); return s
def flick(a,b): return [(a,0),(a+2,1),(a+4,.25),(a+6,1),(b-5,1),(b-1,0)]
words('t1',35,63,flick(35,63)); words('t2',70,111,flick(70,111)); words('t3',145,179,flick(145,179)); words('t4',207,234,flick(207,234))
words('title_a',236,254,[(236,0),(237,1),(239,.15),(241,1),(243,.35),(246,1),(253,1)]); s=words('title',254,301,[(254,1),(257,.6),(259,1),(292,1),(300,0)])
m=E.strips.new_sound('song',SONG,9,1-int(206.5*30)); m.frame_offset_start=int(206.5*30); m.frame_final_end=301; key(m,'volume',[(1,.6),(29,1),(282,1),(300,0)])
if hasattr(R.image_settings,'media_type'): R.image_settings.media_type='VIDEO'
R.image_settings.file_format='FFMPEG'; f=R.ffmpeg; f.format='MPEG4'; f.codec='H264'; f.constant_rate_factor='HIGH'; f.ffmpeg_preset='GOOD'; f.audio_codec='AAC'; f.audio_bitrate=192
R.use_sequencer=True; R.use_file_extension=False; R.filepath=OUT; bpy.ops.render.render(animation=True); print('SIZE',os.path.getsize(OUT))
