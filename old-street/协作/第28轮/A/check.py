"""Build one CPU probe against the frozen snapshot. Pass --pair to test the adjacent art edits."""
from pathlib import Path
from hashlib import sha256
from tempfile import TemporaryDirectory
from subprocess import run
import os,re,sys,csv

here=Path(__file__).resolve().parent
root=here.parents[2]
base=root/'.work/round25/initial'
game=base/'Game'
name='Workshop.cpp'
adjacent='28'
manifest=(base.parent/'base/source.sha256').read_bytes()
def digest(data):
    return sha256(data).hexdigest()
assert digest(manifest)=='c19de2b84a4b6037168d7fa929d7a0b9b77e6f06ebd36974470ce484cb5c19a6'
hashes={k:v for v,k in map(str.split,manifest.decode().splitlines())}
for key in ('Game/'+name,'Game/Play.hpp','Game/Play.cpp','Game/Math.hpp','Game/Mesh.hpp','Game/World.hpp',
            'Game/Models.hpp','Game/Objects.cpp','Game/Heroes.cpp','Game/Motion.cpp','Game/Draw.cpp',
            'Game/Joinery.cpp','Game/ReceiverArt.cpp','Assets/Street.metal'):
    assert digest((base/key).read_bytes())==hashes[key],key
def frames(rd,h):
    data=(root/f'.work/round{rd}/verify/index.csv').read_bytes()
    assert digest(data)==h
    return {line['event']:line for line in csv.DictReader(data.decode().splitlines())}
r21=frames(21,'bada259f828ecb9a93f919e9cc2b837e7e718e506502073453a1cba5c176d92c')
r23=frames(23,'e3251c2140463909beaacf85cf2b2253ee04c6351d39f05fa0b278b4ed66f05a')
def eye(row):
    return 'v('+','.join(row['eye'+c] for c in 'XYZ')+')'
def check_patch(data,target):
    assert re.findall(rb'^(?:---|\+\+\+) (.*)$',data,re.M)==[(s+'/Game/'+target).encode() for s in 'ab']
    assert not re.search(rb'^\+.*[ \t]+$',data,re.M)
    return data
patch=check_patch((here/'改动.patch').read_bytes(),name)
before=(game/name).read_bytes()
print('base',name,digest(before),'\npatch',digest(patch),flush=True)
with TemporaryDirectory(dir=here) as tmp:
    path=Path(tmp)/'Game'
    path.mkdir()
    file=path/name
    env={**os.environ,'TMPDIR':tmp,'CLANG_MODULE_CACHE_PATH':tmp+'/cache','LC_ALL':'C'}
    cc=['/usr/bin/clang++','-std=c++20','-mmacosx-version-min=13.0','-ffp-contract=fast',
        '-fno-math-errno','-I'+str(path),'-I'+str(game),'-Wall','-Wextra','-Werror','-Wno-unused-parameter']
    def shell(cmd,data=None):
        run(cmd,cwd=tmp,input=data,env=env,check=True)
    def apply(data,reverse=False):
        shell(['/usr/bin/patch','-p1','-f','-s','-F','0',*(['-R'] if reverse else [])],data)
    def check_syntax():
        shell([*cc,'-O3','-fsyntax-only',str(file)])
    file.write_bytes(before)
    apply(patch)
    after=file.read_bytes()
    check_syntax()
    print('applied',digest(after),'PASS C++20 syntax',flush=True)
    probe=(here/'probe.cpp').read_text()
    def inject(key,val):
        global probe
        token='/*'+key+'*/'
        assert probe.count(token)==1,key
        probe=probe.replace(token,val)
    def doors(src):
        data=src.split('    // The last panels actually swing',1)[1]
        body=data[data.index('    for(int side:{-1,1})shutter'):data.index('    int a=mark(),w=(int)walls.size();')]
        assert body.count('rod(v(0,0,z-.074)')==1
        body=body.replace('        for(float z:{.229f', '        int level=0;\n        for(float z:{.229f')
        body=body.replace('raw,12,-1,true);','raw,12,-1,true);\n            start(edit[side>0][level]);')
        body=body.replace('        }\n        // Bridge','            stop(edit[side>0][level++]);\n        }\n        // Bridge')
        body=body.replace('        for(int k=0;k<4;k++){','        start(edit[side>0][3]);\n        for(int k=0;k<4;k++){')
        body=body.replace('        Random flecks','        stop(edit[side>0][3]);\n        Random flecks')
        return body.rstrip()[:-3]+'    scuff[side>0]=flecks.state;\n    });'
    heroes=(game/'Heroes.cpp').read_text()
    inject('BOLTS',heroes[heroes.index('void Models::bolts('):heroes.index('void Models::buildHeroes()')])
    inject('RAW',before.decode().split(',raw=',1)[1].split(';',1)[0])
    inject('DARK',heroes.split(',dark=',1)[1].split(',rubber=',1)[0])
    inject('BEFORE',doors(before.decode()))
    inject('AFTER',doors(after.decode()))
    for k in ['toy','speed','door','jump']:
        inject(k,eye(r21[k])+','+r21[k]['posY']+'f')
    assert eye(r21['door'])==eye(r23['door'])
    shell([*cc,'-O0','-x','c++','-','-o','probe'],probe.encode())
    shell(['./probe'])
    apply(patch,True)
    assert file.read_bytes()==before
    print('PASS strict apply and byte-exact revert',flush=True)
    if '--pair' in sys.argv:
        other=(here.parents[1]/f'第{adjacent}轮/F/改动.patch').read_bytes()
        assert digest(other)=='b249d98a6ffec3c3ca51413a12199ebc26518f476d336e2c064c17b12ad30852'
        part=check_patch(other.split(b'--- a/Assets/Street.metal')[0],name)
        def roundtrip(seq):
            assert file.read_bytes()==before
            for p in seq: apply(p)
            out=file.read_bytes()
            for p in reversed(seq): apply(p,True)
            assert file.read_bytes()==before
            return out
        merged=roundtrip((part,patch))
        assert merged==roundtrip((patch,part))
        file.write_bytes(merged)
        check_syntax()
        file.write_bytes(before)
        print(f'PASS A + F{adjacent} (C++ only), identical both ways, -F 0, syntax, reverse',digest(merged))
        a27=(here.parents[1]/'第27轮/A/改动.patch').read_bytes()
        assert digest(a27)=='36d50800d435c4f79c0552478528dab0b9b86addc85624c53ecb4255a81c74b8'
        target='ReceiverArt.cpp'
        check_patch(a27,target)
        second=path/target
        otherbase=(game/target).read_bytes()
        second.write_bytes(otherbase)
        for first,last in [(a27,patch),(patch,a27)]:
            apply(first);apply(last)
            assert file.read_bytes()==after
            assert digest(second.read_bytes())=='9a28f9afe16a8909a61f1434b2997b6d2de27a137fcfd949a2078f77b6cfd937'
            apply(last,True);apply(first,True)
            assert file.read_bytes()==before and second.read_bytes()==otherbase
        print('PASS A27 + A28 identical to single results in either order and byte-exact reverse')
