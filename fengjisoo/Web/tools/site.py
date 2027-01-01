"""Stage only the browser runtime, never the development tree."""
from pathlib import Path
import zipfile,json,gzip,sys
root=Path(__file__).resolve().parents[2]
base=root/'Web'
work=root/'.work/weblab'
dist=base/'dist'
out=work/'public'
files={}
def put(path,data):
    assert path not in files and not path.startswith(('.','/')) and '..' not in path
    if isinstance(data,Path):
        assert data.is_file() and not data.is_symlink()
        data=data.read_bytes()
    if isinstance(data,str):data=data.encode()
    assert data and len(data)<25*1024**2,path
    assert b'/Users/' not in data,path
    files[path]=data
    dst=out/path
    dst.parent.mkdir(exist_ok=True,parents=True)
    if not dst.is_file() or dst.read_bytes()!=data:dst.write_bytes(data)
for f in sorted((base/'src').iterdir()):
    if f.is_file() and f.suffix in ('.svg','.mjs','.css','.html'):
        s=f.read_text()
        if f.name=='app.mjs' and '--dev' not in sys.argv:
            s='\n'.join(l for l in s.splitlines() if 'activeTest' not in l)
        put(f.name,s)
for folder in ['audio','art']:
    for item in sorted((dist/folder).glob('*')):
        if item.suffix in ('.webp','.bin'):put(folder+'/'+item.name,item)
put('speaker.wasm',dist/'speaker.wasm')
put('town.mjs',dist/'town.mjs')
put('town.bin',gzip.compress((dist/'town.wasm').read_bytes(),compresslevel=7,mtime=0))
shaders={'shaders/'+f.name:f.read_text() for f in sorted((dist/'shaders').glob('*.wgsl'))}
assert len(shaders)==12
put('shade.bin',gzip.compress(json.dumps(shaders,separators=(',',':')).encode(),compresslevel=8,mtime=0))
if (dist/'gl.bin').exists():put('gl.bin',dist/'gl.bin')
art=[s for s in (root/'CREDITS.md').read_text().splitlines() if s.startswith('|') or '原始材质来自' in s]
licenses='一口老街　网页试玩\n\n'+'\n'.join(art)+'\n\n'
for label,f in [('Emscripten','toolchain/emscripten/LICENSE'),('Slang','slang/LICENSE')]:
    licenses+=label+'\n'+(work/f).read_text()+'\n'
put('licenses.txt',licenses)
put('_headers',"""/*
  X-Content-Type-Options: nosniff
  Referrer-Policy: no-referrer
  Permissions-Policy: camera=(), microphone=(), geolocation=()
/index.html
  Cache-Control: no-cache
""")
assert len(files)<1000
def mb(n):return str(round(n/1048576,2))+' MiB'
print(len(files),'files, total',mb(sum(map(len,files.values()))),'maximum',mb(max(map(len,files.values()))),'WASM compressed',mb(len(files['town.bin'])))
if '--zip' in sys.argv:
    assert '--dev' not in sys.argv
    assert not any(b'streetTest' in data for data in files.values())
    dst=work/'old-street.zip'
    with zipfile.ZipFile(dst,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=5) as z:
        for name,data in files.items():z.writestr(name,data)
    with zipfile.ZipFile(dst) as z:
        assert z.testzip() is None and 'index.html' in z.namelist()
    print(dst,mb(dst.stat().st_size))

