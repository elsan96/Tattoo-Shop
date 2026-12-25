"""Downloads CC0 texture sets from Poly Haven (https://polyhaven.com/license). Run with any Python 3."""
import json,os,sys,hashlib,urllib.request
from concurrent.futures import ThreadPoolExecutor
HERE=os.path.dirname(os.path.abspath(__file__)); T=os.path.join(HERE,'..','Textures'); os.makedirs(T,exist_ok=True)
SETS={'Leather':'fabric_leather_02','Walnut':'american_walnut_veneer','DarkWalnut':'black_walnut_veneer_01','Floor':'herringbone_parquet','Brick':'brick_wall_001',
 'Plaster':'painted_plaster_wall','Concrete':'smooth_concrete_floor','Jersey':'cotton_jersey','Denim':'denim_fabric','Asphalt':'asphalt_02','Pavement':'concrete_pavement','Terrazzo':'terrazzo_tiles'}
def get(u):
    return urllib.request.urlopen(urllib.request.Request(u,headers={'User-Agent':'asset-fetch'}),timeout=120).read()
def one(job):
    name,slug=job; f=json.loads(get('https://api.polyhaven.com/files/'+slug)); done=[]
    for key,suf in (('Diffuse','D'),('nor_dx','NDX'),('nor_gl','NGL'),('arm','ARM')):
        e=f.get(key,{}).get('2k',{}).get('jpg')
        if not e: done.append('MISSING '+key); continue
        p=os.path.join(T,f'T_{name}_{suf}.jpg')
        if not os.path.exists(p):
            b=get(e['url'])
            assert hashlib.md5(b).hexdigest()==e['md5'],slug
            open(p,'wb').write(b)
        done.append(suf)
    return name,slug,done
def hdri(slug):
    p=os.path.join(T,'HDRI_Street.hdr')
    if not os.path.exists(p): open(p,'wb').write(get(json.loads(get('https://api.polyhaven.com/files/'+slug))['hdri']['2k']['hdr']['url']))
    return slug
with ThreadPoolExecutor(6) as ex:
    for r in ex.map(one,SETS.items()): print(*r)
print(hdri('potsdamer_platz'))
