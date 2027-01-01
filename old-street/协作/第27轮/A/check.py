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
name='ReceiverArt.cpp'
adjacent='26'
manifest=(base.parent/'base/source.sha256').read_bytes()
def digest(data):
    return sha256(data).hexdigest()
assert digest(manifest)=='c19de2b84a4b6037168d7fa929d7a0b9b77e6f06ebd36974470ce484cb5c19a6'
hashes={k:v for v,k in map(str.split,manifest.decode().splitlines())}
for key in ('Game/'+name,'Game/Play.hpp','Game/Play.cpp','Game/Math.hpp','Game/Mesh.hpp','Game/World.hpp',
            'Game/Models.hpp','Game/Objects.cpp','Game/Receiver.cpp','Assets/Street.metal'):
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
    def art(text):
        body=text.split('void Scene::receiverArt(){',1)[1].rsplit('\n}\n}',1)[0]
        head,right=body.split('            }else if(i==1){',1)
        coil,tail=right.split('                for(float z:{.064f,.27f})',1)
        return head+'            }else if(i==1){\n i0=indices.size();v0=vertices.size();\n'+coil+\
            ' i1=indices.size();v1=vertices.size();\n                for(float z:{.064f,.27f})'+tail
    src=before.decode()
    inject('CLIP',src[src.index('namespace {'):src.index('void Scene::receiverArt(){')])
    inject('BEFORE',art(src))
    inject('AFTER',art(after.decode()))
    assert all(r21[k]['heading']=='0.0300' for k in ['radio','mouth','glimpse','tear'])
    assert eye(r21['radio'])==eye(r23['radio'])
    for k in ['radio','mouth','glimpse','tear']: inject(k,eye(r21[k]))
    shell([*cc,'-O0','-x','c++','-','-o','probe'],probe.encode())
    shell(['./probe'])
    apply(patch,True)
    assert file.read_bytes()==before
    print('PASS strict apply and byte-exact revert',flush=True)
    if '--pair' in sys.argv:
        other=(here.parents[1]/f'第{adjacent}轮/F/改动.patch').read_bytes()
        assert digest(other)=='2abe66c32b882c5b5f0b09aa6d15c20a761664dccc4a973243fd5a5907a40767'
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
