"""Transfer unchanged game data through short browser uploads on a slow uplink.

Use only when the single-ZIP release repeatedly times out. Packs are inert data,
staged on preview branches, then merged into one self-contained site. No auth is used here.
"""
from pathlib import Path
from zipfile import ZipFile, ZIP_STORED
from html import escape
from base64 import b64encode
from hashlib import sha384
import json, math, sys

tools = Path(__file__).resolve().parent
root = tools.parents[1]
work = root/'.work/weblab'
stage = work/'transfer'
stage.mkdir(exist_ok=True)
def save_zip(label, files):
    target = stage/(label+'.zip')
    if target.exists():
        with ZipFile(target) as z:
            if set(z.namelist())==set(files) and all(z.read(k)==(v.encode() if isinstance(v,str) else v) for k,v in files.items()):
                return target.stat().st_size
    with ZipFile(target, 'w', compression=ZIP_STORED) as z:
        for name, data in files.items():
            if isinstance(data, str): data=data.encode()
            assert not name.startswith(('.', '/')) and '..' not in name
            assert data and b'/Users/' not in data and b'streetTest' not in data
            z.writestr(name, data)
    with ZipFile(target) as z:
        assert z.testzip() is None
    return target.stat().st_size

def sri(data):
    return 'sha384-'+b64encode(sha384(data).digest()).decode()

with ZipFile(work/'old-street.zip') as z:
    payload={path:z.read(path) for path in z.namelist()}
headers=b"""/*
  X-Content-Type-Options: nosniff
  Referrer-Policy: no-referrer
  X-Robots-Tag: noindex
  Access-Control-Allow-Origin: *
"""
# The illustrated gallery also serves all the original form/trial thumbnails.
thumbs={k:v for k,v in payload.items() if k.startswith(('art/body','art/start'))}
assert len(thumbs)==120
labels=json.loads((stage/'atlas.json').read_text())
def pictures(key, prefix):
    frames=[]
    for i,label in enumerate(labels[key]):
        name=f'art/{prefix}{i}.webp'
        assert name in thumbs
        frames.append(f'<figure><img src="/{name}" alt="" loading="lazy"><figcaption><small>{i+1:02}</small>{escape(label)}</figcaption></figure>')
    return ''.join(frames)
gallery=(tools/'atlas.html').read_text().replace('__TRIALS__',pictures('trials','start')).replace('__FORMS__',pictures('forms','body'))
atlas={**thumbs,'_headers':headers,'index.html':gallery,'banner.webp':(stage/'banner.webp').read_bytes()}
for k in ['wordmark.svg','mark.svg','licenses.txt']:atlas[k]=payload[k]
assert save_zip('atlas',atlas)<1600000

# Keep engine data, full materials and sounds separate to allow progressive loading.
# A transfer group can be split again without changing any other group.
streams=[
 ('street',4,['town.bin','shade.bin','gl.bin','art/Canopy.webp','art/River.webp','art/letters.bin']+
             [f'art/m{i}.webp' for i in range(12)]+['art/light.bin']),
 ('detail',11,[f'art/f{i}.webp' for i in range(12)]),
 ('sound',3,[f'audio/{i}.bin' for i in range(6)])]
sizes={}
blocks={}
files={}
bundles={}
for group,count,names in streams:
    tape=b''.join(payload[name] for name in names)
    size=math.ceil(len(tape)/count)
    boundaries=[]
    for j in range(count):
        k=f'{group}{j+1:02}'
        begin=j*size
        data=tape[begin:begin+size]
        segments=[(k,begin,data)]
        if (stage/(k+'.split')).is_file():
            pivot=len(data)//2
            segments=[(k+'a',begin,data[:pivot]), (k+'b',begin+pivot,data[pivot:])]
        for key,start,part in segments:
            name=key+'.bin'
            boundaries.append((key,start,start+len(part)))
            blocks[key]=part
            tag='?v='+sha384(part).hexdigest()[:12]
            bundles[key]=['./'+name+tag,sri(part)]
            h=headers+b'/*.bin\n  Cache-Control: public, max-age=31536000, immutable\n'
            sizes[key]=save_zip(key,{name:part,'_headers':h,'404.html':'<!doctype html><title>一口老街</title><a href="https://yikoulaojie.pages.dev/">一口老街</a>'})
    start=0
    for name in names:
        stop=start+len(payload[name])
        refs=[]
        for k,a,b in boundaries:
            left,right=max(a,start),min(b,stop)
            if left<right:refs.append([k,left-a,right-left])
        files[name]=refs
        assert b''.join(blocks[k][offset:offset+n] for k,offset,n in refs)==payload[name]
        start=stop
    assert start==len(tape)

# Optional combining of complete short groups for faster connections.
if '--combine' in sys.argv:
    keys=sys.argv[sys.argv.index('--combine')+1:]
    assert keys and all(k in blocks for k in keys)
    entries={k+'.bin':blocks[k] for k in keys}
    entries['_headers']=headers+b'/*.bin\n  Cache-Control: public, max-age=31536000, immutable\n'
    entries['404.html']='<!doctype html><title>一口老街</title><a href="https://yikoulaojie.pages.dev/">一口老街</a>'
    print('merged bytes',save_zip('-'.join(keys),entries))

site={k:v for k,v in payload.items() if k not in files and k not in thumbs}
assert len(site)+len(thumbs)+len(files)==len(payload)
assert all(not x.startswith(('art/','audio/')) or x=='art/cover.webp' for x in site)
js=site['loader.mjs'].decode()
token="fetch(new URL(path,import.meta.url),{cache:i===0?'default':'reload'})"
assert js.count(token)==1
js=js.replace(token,"readGameFile(path,i!==0)")
js=js.replace("  const module=source.gunzip", "  let transferred=0\n  warmStreet((n,t)=>{if(n>=transferred){transferred=n;progress(n,t)}})\n  const module=source.gunzip")
js=js.replace("if(x>=complete){complete=x;progress(x,label)}","if(x>=Math.max(complete,transferred)){complete=transferred=x;progress(x,label)}")
site['loader.mjs']=("import {readGameFile,warmStreet} from './data.mjs'\n"+js).encode()
manifest=json.dumps({'bundles':bundles,'files':files},separators=(',',':'))
site['data.mjs']=(tools/'split-client.mjs').read_text().replace('__BUNDLE_MAP__',manifest).encode()
site['_headers']+=b"""/*.mjs
  Content-Type: application/javascript; charset=UTF-8
/*.wasm
  Content-Type: application/wasm
"""
site.update(thumbs)
for k,v in blocks.items():
    site[k+'.bin']=v
    site['_headers']+=('/'+k+'.bin\n  Cache-Control: public, max-age=2592000, immutable\n').encode()
assert len(site)==len(thumbs)+22+1+len(blocks)
assert b'.pages.dev' not in site['data.mjs']
print('Self-contained site',len(site),'files',save_zip('play',site),'bytes')
for name,data in site.items():
    dest=stage/'unified'/name
    dest.parent.mkdir(exist_ok=True,parents=True)
    dest.write_bytes(data)
