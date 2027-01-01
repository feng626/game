"""Serial CPU probe. All temporary files stay in this delivery directory."""
from pathlib import Path
from tempfile import TemporaryDirectory
from hashlib import sha256
from subprocess import run
import os,sys

here=Path(__file__).resolve().parent
collab=here.parents[1]
base=collab.parent/'.work/round17'
pinned=base/'view-zgdbrs68'
fallback=base/'initial'
objects=base/'teamK/Objects'
def source(f):
    p=pinned/f
    return p if p.is_file() else fallback/f

def digest(p):return sha256(p.read_bytes()).hexdigest()

files={
    "Game/Motion.cpp":"07a7e2346cf13bf80f0c89ad007b82433c3624ffc93f29f2317dbd9eff5eb508",
    "Game/Objects.cpp":"a5e912516597a060eeb7f6ff0640692b7c7ec8f1f2dd074660613a0bf68ef65c",
    "Game/Play.cpp":"1259788de51caf0a47e1af49a2d00b5d197b06ffcf9ce6b6038373e04ff4c15b",
    "Game/Street.cpp":"d23a3e8de4e69ca9142eea9f0d8fc26564e01f92db74ba6cadcf216bff8ad08b",
    "Game/Slices.cpp":"45de9beb02db798057ee1afe3030419cfee0531f193975e07d8e5167bcb329d0",
    "Game/Hamper.cpp":"370fd7456f31dbea58bdcdb74b1bc36f6ce6361ba5ef374be422d11e5ab1f4a7",
    "Game/Draw.cpp":"e97661174aa5a8d4a94d062def5b285c78d01d1e192185108080e8a2bd46df66",
    "Game/Mesh.hpp":"dd35192aa968a9f4727038472f6edbf892abe674553c56bf55f4ab72d4fb47bf",
    "Game/World.hpp":"983f841a19e2d558332afbe55306a07264db81fe65296b94c57dc40564e09aaf",
    "Game/Math.hpp":"25034759998de5bd828a1c57f0deb035058df522f48edecd90d8eea71571eab6",
    "Game/Play.hpp":"aa888f52171e0f6e19b6e7e3f1d2d349133950b185945175d596724813835853",
    "Game/Models.hpp":"897a9bfccccdcf522d9b74d3c87a088c722d021b51f3db4c99b16329b4e007ff",
    "Game/Snapshot.hpp":"e6bb9fdd695b4b6ed7231793a14fb0e691f337a35c6532957a2428c81301c153",
}
links={
    "Hamper":"fbd2dd0c1230f7bd7a922beec1b3216cd41d48e179dc53e741a11eee9ada98b3",
    "Draw":"7cdb31e2d6c74a893edc6723de622ce751e51d738b61eff3104ec9695080aeda",
    "Play":"2d7452f84fdb875b9327c39c4277e216be418eb373b9456647b8c2c7e581987d",
    "Motion":"f9262115f22c03c359a9c2142a80310d8b7b668b7080a9da6832cbce6c741809",
    "Snapshot":"4f7c28880510f494f72b0ac709cf5ad0b3c44145e0cbf9720e5b8c43c2e10e05",
    "Objects":"b0517db074bcf71cdd97cf1159b69049ae4a8c1535968f57e66c1fa09d9a452d",
}
for f,h in files.items():assert digest(source(f))==h,f
units=["Hamper","Draw"]
with TemporaryDirectory(dir=here) as tmp:
    t=Path(tmp)
    env=dict(os.environ,TMPDIR=str(t),CLANG_MODULE_CACHE_PATH=str(t/'modules'))
    def call(*cmd,**kw):
        p=run(cmd,cwd=t,env=env,**kw)
        if p.returncode:sys.exit(p.returncode)
    game=t/'Game'
    game.mkdir()
    for f in units:
        (game/(f+'.cpp')).write_bytes(source('Game/'+f+'.cpp').read_bytes())
    def apply(path,reverse=False):
        call('patch','-p1','-f','-F0','-s',*(['-R'] if reverse else []),input=path.read_bytes())
    opts=['clang++','-std=c++20','-O3','-ffp-contract=fast','-fno-math-errno',
          '-mmacosx-version-min=13.0','-Wall','-Wextra','-Werror','-Wno-unused-parameter',
          '-I'+str(game),'-I'+str(pinned/'Game'),'-I'+str(fallback/'Game'),
          '-I'+str(pinned/'Tests'),'-I'+str(fallback/'Tests'),'-I'+str(collab/'第25轮/B')]
    if '--base' in sys.argv:
        units=[]
    else:
        patch=here/'改动.patch'
        apply(patch)
        if '--check' in sys.argv:
            for f in units:
                p=game/(f+'.cpp')
                call(*opts,'-fsyntax-only',str(p))
                print('patched',f,digest(p))
            apply(patch,True)
            for f in units:assert digest(game/(f+'.cpp'))==files['Game/'+f+'.cpp']
            print('zero-fuzz apply, syntax and exact reversal passed')
            sys.exit()
    for f,h in links.items():assert digest(objects/(f+'.o'))==h,f
    original=sorted(objects.glob('*.o'))
    assert len(original)==89
    for f in units:
        call(*opts,'-c',str(game/(f+'.cpp')),'-o',f+'.o')
    selected=[str(t/x.name if x.stem in units else x) for x in original]
    call(*opts,str(here/'Basket.cpp'),*selected,'-o','probe')
    call('./probe',*sys.argv[1:])
