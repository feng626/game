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

    view=r23/'view-m2po50ko'/'Game'
    art=view/'OrangeCrown.hpp'
    assert digest(art)=='50e6291e62d114e9ea1d3a7f451b93a47d8b33cbac8fd07cebacef756f104773'
    (game/'OrangeCrown.hpp').write_bytes(art.read_bytes())
    src=game/'Breakage.cpp'
    src.write_bytes((view/'Breakage.cpp').read_bytes())
    assert digest(src)=='ac87e34e97eaf9229eff30ec36d63404fa1d2029605fd92a73a185341d3d8750'
    def reviewed():
        # Separate compatibility fixture, reconstructed only from the archived
        # D23 patch. The specified view remains the default.
        delta=collab/'第23轮/D/改动.patch'
        assert digest(delta)=='655a078e58495f5f0d08ae10def1341c53c68edef98284e28f5d9fd4b6514c3b'
        data=delta.read_text()
        planes=data.split('@@ -297,6 +303,9 @@',1)[0]
        call('patch','-f','-F0','-p1','-s',input=planes.encode())
        raw=data.split('+++ b/Game/OrangeCrown.hpp\n',1)[1].split('\n--- ',1)[0]
        a=game/'OrangeCrown.hpp'
        a.write_text(''.join(x[1:]+'\n' for x in raw.splitlines() if x.startswith('+')))
        assert digest(a)=='0d6d6a2a294c90b5cf9cb06e848afe1e268c43ee1f883a4c21011e482976c995'
    if '--reviewed' in sys.argv:
        reviewed()
        assert digest(src)=='439f7ac2475e410c91f4cf4589e1c0486c3f6919101ff5bf85f8d722aeb4efc3'
    original=src.read_bytes()
    if '--before' not in sys.argv:
        apply(here/'改动.patch')
    # Feed only the prescribed crown to the pinned build. No other changes to art.
    code=(base/'Game/GroveArt.cpp').read_text()
    a=code.index('        case Body::OrangeTree:{')
    b=code.index('        case Body::Harvester:{',a)
    code='#include "OrangeCrown.hpp"\n'+code[:a]+'        case Body::OrangeTree:{ grove::citrusCrown(*this,high); break; }\n'+code[b:]
    (game/'GroveArt.cpp').write_text(code)
    def draw():
        (game/'Draw.cpp').write_bytes((base/'Game/Draw.cpp').read_bytes())
        for n in (23,29):apply(collab/f'第{n}轮/B/改动.patch')
        assert digest(game/'Draw.cpp')=='c9d9f3220ff7e367d117733a59aded80d3495f2cd21104f38fde8117175de3c7'
    if '--check' in sys.argv:
        call(*flags,'-fsyntax-only',str(src))
        print('candidate',digest(src))
        apply(here/'改动.patch',True)
        assert src.read_bytes()==original
        if '--reviewed' not in sys.argv:
            reviewed()
            assert digest(src)=='439f7ac2475e410c91f4cf4589e1c0486c3f6919101ff5bf85f8d722aeb4efc3'
            apply(here/'改动.patch')
            expected=digest(src)
            src.write_bytes(original)
            apply(here/'改动.patch')
            reviewed()
            assert digest(src)==expected
            print('archived D23 in either order',expected)
        draw()
        print('B29 applied alongside successfully')
        print('zero-fuzz apply & reversal, C++20 syntax passed')
        sys.exit()
    keep=[o for o in objs if o.stem not in ['GroveArt','Breakage']]
    assert len(keep)==len(objs)-2
    if '--joint' in sys.argv:
        draw()
        call(*flags,'-c',str(game/'Draw.cpp'),'-o','Draw.o')
        keep=[o for o in keep if o.stem!='Draw']+[t/'Draw.o']
        assert len(keep)==len(objs)-2
    probe=here/'Cut.cpp'
    if '--slots' in sys.argv:
        probe=collab/'第23轮/D/CitrusSlots.cpp'
        assert digest(probe)=='3b1e4b90a47ff62eba1c385a41ac56453f76cbbaada966303ea9fabfda08f342'
    call(*flags,'-c',str(game/'GroveArt.cpp'),'-o','Crown.o')
    call(*flags,'-c',str(probe),'-o','Probe.o')
    def run(before=False):
        call(*flags,str(src),'Crown.o','Probe.o',*map(str,keep),'-o','probe')
        v=subprocess.run(['./probe']+(['--before'] if before else [])+(['--reviewed'] if '--reviewed' in sys.argv else []),cwd=t,env=env,stdout=subprocess.PIPE,text=True)
        print(v.stdout,end='',flush=True)
        if v.returncode:raise SystemExit(v.returncode)
        return [x for x in v.stdout.splitlines() if x.startswith('proof ')]
    if '--before' in sys.argv or '--slots' in sys.argv:
        run('--before' in sys.argv)
    else:
        print('reference')
        apply(here/'改动.patch',True)
        assert src.read_bytes()==original
        old=run(True)
        print('candidate')
        apply(here/'改动.patch')
        new=run()
        assert len(new)==2 and old==new
        print('A/B identical scene, slots, canonical draw poses, save bytes & skin contacts')
