"""Isolated fixture. Uses the pinned source only, never links a project .o."""
from pathlib import Path
from hashlib import sha256
from tempfile import TemporaryDirectory
from subprocess import run
from csv import DictReader
import os
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[2]
B=ROOT/'.work/round25'
G=B/'initial/Game'
MANIFEST=dict((k,h)for h,k in (q.split()for q in (B/'base/source.sha256').read_text().splitlines()))
def digest(v):return sha256(v).hexdigest()
def source(name):
    v=(G/name).read_bytes()
    assert digest(v)==MANIFEST['Game/'+name],name
    return v.decode()
def part(s,a,b):
    i=s.index(a);return s[i:s.index(b,i)]
def audit(names):
    for n in names:
        p=B.parent/'Game'/n
        if not p.with_suffix('.d').exists()or not p.with_suffix('.o').exists():continue
        files=p.with_suffix('.d').read_text().split('\n\n')[0].replace('\\','').split()[1:]
        tm=p.with_suffix('.o').stat().st_mtime
        ok=all(digest((B/'initial'/q).read_bytes())==MANIFEST[q] and (B/'initial'/q).stat().st_mtime<=tm for q in files)
        print('Local cache check',n,len(files),'pinned inputs, newer object' if ok else 'cache not ready', '(not linked)')
def probe(patch=None):
    with TemporaryDirectory(dir=HERE)as d:
        env=dict(os.environ,TMPDIR=d)
        def go(args,**kw):return run(args,cwd=d,env=env,check=True,**kw)
        w=Path(d);g=w/'Game';g.mkdir();fp=g/'Waterfront.cpp'
        fixed=source('Waterfront.cpp')
        fp.write_text(fixed)
        if patch:go(['/usr/bin/patch','-s','-f','-F','0','-p1','-N'],input=patch)
        cand=fp.read_text()
        print('baseline',digest(fixed.encode()))
        print('candidate',digest(cand.encode()))
        if patch:print('patch',digest(patch))
        (g/'closest.inc').write_text(part(source('Toothprints.cpp'),'V onTriangle(','\n}\n// A single closest-triangle query'))
        (g/'score.inc').write_text(part(source('Breakage.cpp'),'        V localPoint=pt(simd_inverse(base),target);','        detached&=state.removed;'))
        (g/'skin.inc').write_text(part(source('Toothprints.cpp'),'    auto surface=[&]','    if(town[j].removed'))
        (g/'slicer.inc').write_text(source('Breakage.cpp').split('void Scene::prepareBreakage()')[0]+'}\n')
        (g/'bolts.inc').write_text(part(source('Heroes.cpp'),'static const Mat red=','void Models::buildHeroes()'))
        for k,s in [('original',fixed),('edited',cand)]:
            section=s.split('void Scene::lowerStreet(){')[1].rsplit('}',2)[0]
            (g/(k+'.inc')).write_text(section)
        flags=['clang++','-std=c++20','-O3','-ffp-contract=fast','-fno-math-errno','-mmacosx-version-min=13.0','-I'+str(g),'-I'+str(G)]
        if patch:go(flags+['-fsyntax-only',str(fp)])
        go(flags+['-Wall','-Wextra','-Wno-unused-parameter','-Wno-unused-const-variable','-Wno-missing-field-initializers',str(HERE/'fixture.cpp'),'-o','fixture'])
        result=run(['./fixture'],cwd=d,env=env,capture_output=True)
        log=result.stderr.decode().rstrip()
        print(log)
        result.check_returncode()
        assert log.count("centres: "+lot()["centres"].strip())==2
        if patch:
            go(['/usr/bin/patch','-s','-f','-F','0','-p1','-R'],input=patch)
            assert fp.read_text()==fixed
        return result.stdout
def lot():
    with (B/'base/ShapeMap.csv').open()as fd:
        return next(s for s in DictReader(fd) if s['lot']=='51')
if __name__=='__main__':
    audit(['Waterfront','Breakage'])
    print(lot())
    probe((HERE/'改动.patch').read_bytes()if(HERE/'改动.patch').exists()else None)
