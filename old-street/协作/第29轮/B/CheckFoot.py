"""Small serial CPU checks. Use only the pinned snapshot and matching object set."""
import hashlib,os,subprocess,sys
from pathlib import Path
from tempfile import TemporaryDirectory

here=Path(__file__).resolve().parent
collab=here.parents[1]
r23=collab.parent/'.work/round23'
base=r23/'initial'
objects=r23/'team/Objects'
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
manifest=r23/'base/source.sha256'
assert digest(manifest)=='79f1b156ebd0bf733cec6e08fd03317bbcda809f0aa5fcbd2003d37f2978cc9d'
hashes={s.split(None,1)[1]:s.split()[0] for s in manifest.read_text().splitlines() if s.strip()}
for f,h in hashes.items():
    if f.startswith(('Game/','Tests/')) and f.endswith(('.hpp','.cpp','.inc','.def')):
        assert digest(base/f)==h,f
objs=sorted(objects.glob('*.o'))
assert len(objs)==89
assert hashlib.sha256(''.join(x.name+':'+digest(x) for x in objs).encode()).hexdigest()=='f8536d3bab545336e3cd7c91b06f290df6fac8eeb8b615b4eb51cbae04878671'
with TemporaryDirectory(dir=here) as tmp:
    t=Path(tmp)
    env=dict(os.environ,TMPDIR=tmp,CLANG_MODULE_CACHE_PATH=str(t/'modules'))
    def call(*args,**kw):
        v=subprocess.run(args,cwd=t,env=env,**kw)
        if v.returncode:raise SystemExit(v.returncode)
    def apply(p,reverse=False):
        call('patch','-f','-F0','-p1','-s',*(['-R'] if reverse else []),input=p.read_bytes())
    game=t/'Game'
    game.mkdir()
    flags=['clang++','-std=c++20','-O3','-ffp-contract=fast','-fno-math-errno',
           '-mmacosx-version-min=13.0','-Wall','-Wextra','-Werror','-Wno-unused-parameter',
           '-I'+str(game),'-I'+str(base/'Game'),'-I'+str(base/'Tests'),'-I'+str(here)]

    assert digest(collab/'第25轮/B/Geometry.hpp')=='b6b623785d81173d5699044e4648ee833d80c87adfb29a9422041cf8a49f35cb'
    tour=collab/'第21轮/C/GroveTour.hpp'
    assert digest(tour)=='0fec30904e5b63243513e8233ab1510cffd0b526b80e2a2f35f4b49d432087cc'
    flags.append('-I'+str(tour.parent))
    src=game/'Draw.cpp'
    basecode=(base/'Game/Draw.cpp').read_bytes()
    src.write_bytes(basecode)
    apply(collab/'第23轮/B/改动.patch')
    assert digest(src)=='3eb47668260b00bc889016cdc73cea0e7cb4e9966d2006fb3e02a700879c65e5'
    before=src.read_text()
    apply(here/'改动.patch')
    after=src.read_text()
    if '--check' in sys.argv:
        call(*flags,'-fsyntax-only',str(src))
        print('B23 -> B29',digest(src))
        apply(here/'改动.patch',True)
        assert src.read_text()==before
        src.write_bytes(basecode)
        apply(here/'从原稿.patch')
        assert src.read_text()==after
        apply(here/'从原稿.patch',True)
        assert src.read_bytes()==basecode
        # Nearby B27/B28 changes must also be composable with our incremental patch.
        merged=None
        for order in ((23,27,28,29),(23,29,28,27)):
            src.write_bytes(basecode)
            hamper=game/'Hamper.cpp'
            hamper.write_bytes((base/'Game/Hamper.cpp').read_bytes())
            for n in order:apply(collab/f'第{n}轮/B/改动.patch')
            value=(digest(src),digest(hamper))
            print('combined',order,value)
            if merged:assert merged==value
            else:
                merged=value
                call(*flags,'-fsyntax-only',str(src))
        print('zero-fuzz apply, identical candidates, syntax, reversal passed')
        sys.exit()
    def compose(code):
        return code[code.index('void Game::compose('):code.index('void Game::drawActor(')]
    unit=after[:after.index('void Game::drawCopper(')]
    unit+='struct Probe:Game{using Game::Game; void before(Shot&)const; void after(Shot&)const;};\n'
    for code,name in [(before,'before'),(after,'after')]:
        unit+=compose(code).replace('void Game::compose(',f'void Probe::{name}(')
    unit+='}\nusing namespace alley; struct Frame {M camera;V4 blob[32];};\n'
    for f in ['MacPlayer/Renderer.mm','Assets/Street.metal']:assert digest(base/f)==hashes[f]
    mm=(base/'MacPlayer/Renderer.mm').read_text()
    unit+=mm[mm.index('static int visibleContacts('):mm.index('void Renderer::render(')]
    unit+='#include "Foot.cpp"\n'
    (t/'Unit.cpp').write_text(unit)
    call(*flags,'Unit.cpp',*map(str,objs),'-o','probe')
    call('./probe',*sys.argv[1:])
