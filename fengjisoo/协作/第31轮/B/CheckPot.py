"""Serial, headless checks against the reviewed build. No game client or renderer."""
from pathlib import Path
from tempfile import TemporaryDirectory
import hashlib,os,subprocess,sys

here=Path(__file__).resolve().parent
collab=here.parents[1]
r=collab.parent/'.work/round27'
base=r/'initial'
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
manifest=r/'base/source.sha256'
assert digest(manifest)=='1dda637b0f1d5d47ca955727483ab829a097379bd78e5b474436da577a048f96'
hashes={s.split(None,1)[1]:s.split()[0] for s in manifest.read_text().splitlines() if s.strip()}
for f,h in hashes.items():
    if f.startswith(('Game/','Tests/')) and f.endswith(('.hpp','.cpp','.inc','.def')):
        assert digest(base/f)==h,f
def pin():
    for folder in [r/'team/Objects',r/'base/Objects',r.parent/'Game']:
        files=sorted(folder.glob('*.o'))
        if len(files)==89 and hashlib.sha256(''.join(o.name+':'+digest(o) for o in files).encode()).hexdigest()=='136922308e4264f5e33456c24150931868600dacc5b0630f04a9a8ac21540e2c':
            return files
    sys.exit('R27 object set changed. Use the archived 26 build. Do not link another set.')
objs=pin()
with TemporaryDirectory(dir=here) as tmp:
    t=Path(tmp)
    env=dict(os.environ,TMPDIR=tmp,CLANG_MODULE_CACHE_PATH=str(t/'modules'))
    def call(*args,**kw):
        v=subprocess.run(args,cwd=t,env=env,**kw)
        if v.returncode:raise SystemExit(v.returncode)
        return v
    def apply(p,reverse=False):
        call('patch','-f','-F0','-p1','-s',*(['-R'] if reverse else []),input=p.read_bytes())
    game=t/'Game'
    game.mkdir()
    flags=['clang++','-std=c++20','-O3','-ffp-contract=fast','-fno-math-errno',
           '-mmacosx-version-min=13.0','-Wall','-Wextra','-Werror','-Wno-unused-parameter',
           '-I'+str(game),'-I'+str(base/'Game'),'-I'+str(base/'Tests'),'-I'+str(here)]
    call(*flags,str(here/'Pot.cpp'),*map(str,objs),'-o','probe')
    assert objs==pin()
    call('./probe',*sys.argv[1:])
