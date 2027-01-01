"""Fetch original CC0 surface maps. Only needed to change the surface selection."""
import json, subprocess, sys, os, concurrent.futures
from pathlib import Path
from urllib.parse import urlparse
root = Path(__file__).resolve().parents[1]
cache = root/'.work/materials'
cache.mkdir(exist_ok=True,parents=True)

def fetch(url, dest):
    if urlparse(url).hostname not in ('api.polyhaven.com','dl.polyhaven.org','dl.polyhaven.com','cdn.polyhaven.com') or not url.startswith('https://'):
        raise ValueError(url)
    if not dest.exists():
        subprocess.run(['curl','-fsS','--retry','2','--max-time','50','-A','OldStreet-local-prototype/1.0',url,'-o',str(dest)+'.part'],check=True)
        os.replace(str(dest)+'.part',dest)
def material(name):
    try:
        meta=cache/(name+'.json')
        fetch('https://api.polyhaven.com/files/'+name,meta)
        files=json.loads(meta.read_text())
        for channel in sys.argv[2].split(','):
            item=files[channel][sys.argv[1]]['jpg']
            dest=cache/(name+'_'+channel+'_'+sys.argv[1]+'.jpg')
            fetch(item['url'],dest)
            if dest.stat().st_size!=item['size']:raise ValueError(str(dest)+' wrong size')
            print(dest.name,dest.stat().st_size,flush=True)
    except Exception as err:print('Error',name,err,flush=True)
with concurrent.futures.ThreadPoolExecutor(4) as pool:
    list(pool.map(material,sys.argv[3:]))
