"""CPU verification in an isolated subdirectory. No game, Metal or asset build."""
from pathlib import Path
from hashlib import sha256
from tempfile import TemporaryDirectory
from subprocess import run
from os import environ
import csv,sys
here=Path(__file__).resolve().parent
root=here.parents[2]
work=root/'.work/round25'
base=work/'initial'
view=work/'view-39rvdeyb'
files=['Game/Street.cpp','Assets/Street.metal']
expected=["db449e1fc0a1b06e120d105aa9e2278d50cb261c99161bb8c6d1d3eb6e33c910","f5d990adb23ecb30d7488ab309314f1bc8d289bb22e380f82909b89bbdc834c3","536e16f42b39e095e63a04f123ca6dd329699b9f401d6b6934b901031ced62ad","1bfb1fa4bd8220e63914fa7dedd2a1079ae1c191a36a31ae3ee4aba00696896f","46ce6d0153aa9adef8b6816bbe0128c8f3c32b397b6899809a1d560947d77d93"]
def span(text,start,end):
    a=text.index(start)
    return text[a:text.index(end,a)]
def read(n):
    return (base/'Game'/n).read_text()
def prepare():
    anchor={'burst4326':[(345.907,361.735),(441.922,361.049),(678.435,341.548),(736.306,341.274)],
            'burst4360':[(347.970,364.198),(443.154,363.774),(678.984,342.422),(736.567,341.550)],
            'burst4420':[(346.459,364.021),(441.922,363.049),(680.000,341.500),(738.500,340.598)]}
    if '--photos' in sys.argv:
        from stills import shop,read_lamps
        dest=work/'studyWindow/stills'
        shop(dest)
        assert read_lamps(dest)==anchor
    with (work/'studyWindow/index.csv').open() as src:
        frames={r['event']:r for r in csv.DictReader(src)}
    result=[]
    for name,points in anchor.items():
        row=frames[name]; assert row['route']=='29'
        def xyz(w):return 'v('+','.join(row[w+j] for j in 'XYZ')+')'
        marks=','.join('uv(%s,%s)'%(x,y) for x,y in points)
        result.append('{%s,%s,%sf,%s,%sf,{%s}}'%(row['tick'],xyz('eye'),row['heading'],xyz('pos'),row['length'],marks))
    return ',\n'.join(result)
def program(a,b,metal,views):
    heroes=read('Heroes.cpp')
    small=read('SmallRigs.cpp')
    rigs=read('Rigs.cpp')
    houses=lambda s:span(s,'void Scene::homes(','void Scene::street()')
    assert a.replace(houses(a),houses(b))==b
    street=span(a,'        float y=.053;\n        for(int j=0;j<4;j++){','    Models::leaves();')
    assert 'put(K::Post,-2.39,30.74,-.138)' in read('Districts.cpp')
    assert 'put(K::Ice,2.04,35.94,pi-.28)' in read('Districts.cpp')
    assert 'put(K::Car,-1.94,42.93,.24)' in read('Districts.cpp')
    assert 'edge(-4.f,25.f,4.f,60.72f,-.001f,asphalt)' in read('Land.cpp')
    assert 'rx(level?0.f:descent(a.pos.y))*rz(-a.yaw)*scale(lot.scale)' in read('Breakage.cpp')
    assert 'q=v(i*wide*.758,d*(half+.005),apron*1.098f)' in small
    assert 'wagonWheels(wide*.947f,l*.297f,l*.081f,tin,true)' in small
    assert 'l.uv=l.uv*(1-t)+r.uv*t;' in read('Breakage.cpp')
    assert 'else if(edge.material==Glass)face=Mat(0x598289,Glass,.46f);' in read('Section.inc')
    mats='Mat '+span(heroes,'ivory=lacquer',',\n')+';\nMat '+span(heroes,'chrome=steel','\n')
    code=(here/'street.cpp').read_text()
    with (work/'studyWindow/index.csv').open() as src:
        turn=next(r for r in csv.DictReader(src) if r['event']=='turn2857')
    src={
        'EYE':'v('+','.join(turn['eye'+z] for z in 'XYZ')+')',
        'YAW':turn['heading']+'f',
        'ORIGINAL':houses(a).replace('Scene::homes','Row::oldFront'),
        'CANDIDATE':houses(b).replace('Scene::homes','Row::newFront'),
        'ROW':'for(int s:{-1,1}){\n'+street,
        'OBS':views,
        'HERO_MATS':mats,
        'WHEEL':span(heroes,'wheel=model([&]{','    auto coach=[&]'),
        'WAVE':span(read('CityArt.cpp'),'wave=model([&]{ring(O,Z,','\n'),
        'AT':span(rigs,'auto wheelsAt=[&]','    auto lidAt='),
        'WHERES':span(rigs,'for(int d:{-1,1})wheelsAt(form==Body::Post','\n').replace('b.length','b.l'),
        'WAGON':span(small,'void Models::wagonWheels','void Models::lantern'),
        'ARCH':span(small,'V hub=v(d*wide,.297f*l*i,l*.081f);','                }'),
        'PULSE':span(read('CityDraw.cpp'),'for(int j=0;j<3;j++){\n            float t=1-echo/.74f','\n    }\n}\nvoid Game::drawLightShow'),
        'VISUAL':'Sash sash;',
    }
    for k,v in src.items():code=code.replace('/*'+k+'*/',v)
    assert '/*' not in code
    return code
def execute():
    views=prepare()
    for name in ['Game/Street.cpp','Game/World.hpp','Game/Mesh.hpp','Game/Math.hpp','Game/Town.hpp','Game/Models.hpp',
                 'Game/CityDraw.cpp','Game/Heroes.cpp','Game/CityArt.cpp','Game/Rigs.cpp','Game/SmallRigs.cpp','Game/Breakage.cpp']:
        if (view/name).exists():assert (view/name).read_bytes()==(base/name).read_bytes()
    patch=(here/'改动.patch').read_text()
    with TemporaryDirectory(dir=here) as tmp:
        env=dict(environ,TMPDIR=tmp,LC_ALL='C',CLANG_MODULE_CACHE_PATH=tmp+'/cache',GIT_CEILING_DIRECTORIES=str(here))
        def call(args,data=''):
            run(args,cwd=tmp,input=data.encode(),check=True,env=env)
        originals=[]
        paths=[Path(tmp)/f for f in files]
        for f,dst in zip(files,paths):
            src=(base/f).read_text()
            originals.append(src)
            dst.parent.mkdir(exist_ok=True);dst.write_text(src)
        ga=['git','apply','--no-index','--whitespace=error-all']
        call(ga+['--check','-'],patch);call(ga+['-'],patch)
        candidates=[p.read_text() for p in paths]
        digests=[sha256(s.encode()).hexdigest() for s in [originals[0],candidates[0],originals[1],candidates[1],patch]]
        assert digests==expected
        print("file pairs and patch SHA-256",*digests,sep='\n')
        cc=['clang++','-std=c++20','-O1','-isystem',str(base/'Game')]
        call(cc+['-fsyntax-only',files[0]])
        call(ga+['--reverse','-'],patch)
        assert [p.read_text() for p in paths]==originals
        if (view/files[1]).is_file():
            paths[1].write_text((view/files[1]).read_text())
            call(ga+['--check','-'],patch)
            print('PASS overlay view-39rvdeyb')
        code=program(originals[0],candidates[0],candidates[1],views)
        call(cc+['-Wall','-Wextra','-Werror','-Wno-unused-parameter','-x','c++','-','-o','probe'],code)
        call([tmp+'/probe'])
if __name__=='__main__':execute()
