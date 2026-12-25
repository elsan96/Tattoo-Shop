"""Songs from Music/Menu, Music/Shop and Music/Street -> Art/Export/Music/S_<place>_<n>.wav, all equally loud and without the silence at the end.
blender -b --factory-startup --python build_music.py      (new songs: put them in the folders, run this, then Tools/setup.bat)"""
import aud,wave,os,glob,json,numpy as np
HERE=os.path.dirname(os.path.abspath(__file__)); SRC=os.path.join(HERE,'..','..','Music'); OUT=os.path.join(HERE,'..','Export','Music'); os.makedirs(OUT,exist_ok=True); GOAL=-19.; J={}
for f in glob.glob(os.path.join(OUT,'*.wav')): os.remove(f)
for place in ('Menu','Shop','Street'):
    fs=sorted(f for f in glob.glob(os.path.join(SRC,place,'*')) if f.lower().endswith(('.mp3','.wav','.ogg','.flac')))
    for i,f in enumerate(fs):
        s=aud.Sound(f); rate,ch=int(s.specs[0]),s.specs[1]; d=np.array(s.data(),np.float32).reshape(-1,ch); w=rate//2; e=np.sqrt(np.add.reduceat((d**2).mean(1),np.arange(0,len(d),w))/w); loud=np.nonzero(e>.003)[0]; d=d[:min(len(d),int((loud[-1]+2)*w))]
        g=10**((GOAL-20*np.log10(np.sqrt((e[e>.01]**2).mean())))/20); g=min(g,.95/np.abs(d).max()); d*=g; n=min(len(d),rate//50); d[-n:]*=np.linspace(1,0,n,dtype=np.float32)[:,None]
        name=f'S_{place}_{i}'; x=wave.open(os.path.join(OUT,name+'.wav'),'wb'); x.setnchannels(ch); x.setsampwidth(2); x.setframerate(rate); x.writeframes((np.clip(d,-1,1)*32767).astype('<i2').tobytes()); x.close(); J[name]=os.path.splitext(os.path.basename(f))[0]; print('SONG',name,J[name],'%.0f s'%(len(d)/rate),'gain %.2f'%g)
json.dump(J,open(os.path.join(OUT,'songs.json'),'w'),indent=1,ensure_ascii=False)
