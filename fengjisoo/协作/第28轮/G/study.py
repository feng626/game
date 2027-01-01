"""Isolated fixture. Uses the pinned source only, never links a project .o."""
from pathlib import Path
from hashlib import sha256
from tempfile import TemporaryDirectory
from subprocess import run
from csv import DictReader
import os,re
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
def sites():
    with (B/'base/ShapeMap.csv').open()as fd:
        return {int(s['lot']):s for s in DictReader(fd)}
def lots():
    rows=sites()
    return {i:r for i,r in rows.items() if r['kind']==rows[145]['kind'] and r['centres']==rows[145]['centres']}
def probe(patch=None,search=False,combo=False):
    with TemporaryDirectory(dir=HERE)as d:
        env=dict(os.environ,TMPDIR=d)
        def go(args,**kw):return run(args,cwd=d,env=env,check=True,**kw)
        w=Path(d);g=w/'Game';g.mkdir();fp=g/'CityArt.cpp'
        fixed=source('CityArt.cpp')
        fp.write_text(fixed)
        def change(p,reverse=False):go(['/usr/bin/patch','-s','-f','-F','0','-p1','-R'if reverse else'-N'],input=p)
        if patch:change(patch)
        cand=fp.read_text()
        print('baseline',digest(fixed.encode()))
        print('candidate',digest(cand.encode()))
        if patch:print('patch',digest(patch))
        (g/'closest.inc').write_text(part(source('Toothprints.cpp'),'V onTriangle(','\n}\n// A single closest-triangle query'))
        (g/'score.inc').write_text(part(source('Breakage.cpp'),'        V localPoint=pt(simd_inverse(base),target);','        detached&=state.removed;'))
        (g/'skin.inc').write_text(part(source('Toothprints.cpp'),'    auto surface=[&]','    if(town[j].removed'))
        (g/'slicer.inc').write_text(source('Breakage.cpp').split('void Scene::prepareBreakage()')[0]+'}\n')
        # Copy the private material constants of roof under different names
        # to avoid a collision between the original anonymous namespaces.
        roof=part(source('MobileShop.cpp'),'namespace{','void Scene::workshopRoof')
        (g/'roof.inc').write_text(re.sub(r'\b(iron|brick)\b',r'rf_\1',roof))
        sr=source('SmallRigs.cpp')
        (g/'lantern.inc').write_text(part(sr,'namespace {','void Models::wagonWheels')+part(sr,'void Models::lantern','void Models::buildCart'))
        # Isolate the rigid trunk and roots, plus the nearby market umbrellas.
        # Do not generate any foliage canopy or the town.
        (g/'trunk.inc').write_text(part(fixed,'    Random branch{','    const bool hasCrown'))
        goods=source('Merchandise.cpp')
        (g/'parasol.inc').write_text('[[maybe_unused]] '+part(goods,'const Mat tin=','\n}')+'\n'+
            part(goods,'    add(K::Parasol,','    add(K::Lamp,').split('bool detail){')[1].rsplit('    });',1)[0])
        (g/'palette.inc').write_text(part(fixed,'namespace {','void Models::foliage'))
        for k,s in [('original',fixed),('edited',cand)]:
            section=s.split('void Models::buildHouses(){')[1].rsplit('}',2)[0]
            section=section.replace("                        at(center,[&]{","                        if(style==4&&!floor&&((side==2&&j==2)||(side==3&&!j)))starts[side-2]=indices.size();\n                        at(center,[&]{").replace("                        });\n                    }\n                    if(balcony)","                        });\n                        if(style==4&&!floor&&((side==2&&j==2)||(side==3&&!j)))ends[side-2]=indices.size();\n                    }\n                    if(balcony)")
            section=section.replace("                    if(!detail){","                    if(!detail){\n                        if(style==4&&!floor&&side>=2)starts[side]=indices.size();").replace("                        for(int j=1;j<windows;j++)block","                        if(style==4&&!floor&&side>=2)ends[side]=indices.size();\n                        for(int j=1;j<windows;j++)block")
            (g/(k+'.inc')).write_text(section)
        r=sites()[145]
        assert r['slots']==r['fragments']=='18' and r['mask']=='0003ffff'
        (g/'centres.inc').write_text('"'+r["centres"]+'"')
        flags=['clang++','-std=c++20','-O3','-ffp-contract=fast','-fno-math-errno','-mmacosx-version-min=13.0','-I'+str(g),'-I'+str(G)]
        if patch:go(flags+['-fsyntax-only',str(fp)])
        if combo:
            p27=(HERE.parents[1]/'第27轮/G/改动.patch').read_bytes()
            wp=g/'Waterfront.cpp';wp.write_text(source('Waterfront.cpp'))
            change(p27);w27=wp.read_bytes()
            assert digest(w27)=='deab8d04d54f12c148ce0f40f48de39e534614382bccca210d6aad3cb6552af8'
            assert fp.read_text()==cand
            go(flags+['-fsyntax-only',str(wp)])
            change(p27,True);change(patch,True)
            assert wp.read_text()==source('Waterfront.cpp')and fp.read_text()==fixed
            change(p27);change(patch)
            assert wp.read_bytes()==w27 and fp.read_text()==cand
            change(p27,True)
            print('G27 + G28 independent and either order, identical hashes')
        go(flags+['-Wall','-Wextra','-Wno-unused-parameter','-Wno-unused-const-variable','-Wno-missing-field-initializers',str(HERE/'fixture.cpp'),'-o','fixture'])
        result=run(['./fixture']+(['search']if search else[]),cwd=d,env=env,capture_output=True)
        log=result.stderr.decode().rstrip()
        print(log)
        result.check_returncode()
        if patch:
            change(patch,True)
            assert fp.read_text()==fixed
        return result.stdout
if __name__=='__main__':
    audit(['CityArt','MobileShop','SmallRigs','Breakage'])
    print('same model',list(lots()))
    probe(search=True)
