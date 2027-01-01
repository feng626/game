"""Standalone CPU regression. No game objects, Metal compiler, GPU or image output."""
from pathlib import Path
from tempfile import TemporaryDirectory
from hashlib import sha256
from subprocess import check_output,run,Popen,PIPE
from os import environ
import argparse,re
here=Path(__file__).resolve().parent
root=here.parents[2]
base=root/'.work/round21/initial'
shader='Assets/Street.metal'
def sha(s):return sha256(s.encode()).hexdigest()
def span(s,a,b,start=0):
    i=s.index(a,start)
    return s[i:s.index(b,i)]
def local_patch(patch):
    pos=patch.index('--- a/'+shader+'\n+++ b/'+shader+'\n')
    return patch[pos:].split('\n--- a/')[0].rstrip()+'\n'
def prepare(tmp,env,future):
    raw=(base/shader).read_text()
    delta=(here/'改动.patch').read_text()
    path=Path(tmp)/shader
    path.parent.mkdir()
    path.write_text(raw)
    def apply(delta,reverse=False):
        check_output(['patch','-s','-F','0','-p1','-R' if reverse else '-f'],input=delta.encode(),cwd=tmp,env=env)
    check_output(['git','apply','--no-index','--whitespace=error-all','--check','-'],input=delta.encode(),cwd=tmp,env=env)
    apply(delta)
    updated=path.read_text()
    apply(delta,True)
    assert path.read_text()==raw
    hashes=(sha(raw),sha(updated),sha(delta))
    print('SHA-256 original, candidate, patch:',*hashes,sep='\n')
    assert hashes[1:]==('ff83e7789199d34e31836e7c8e50a5c81b8280e557c3ca012ec082a1a800af5e','e8797e524bc6700803b04036af93b00100f0e0268fad3f2825a5f510fb472188')
    assert hashes[0]=='03379e6ceb0589341888115c471b8fc71e51ee2b256e8a6e39667bdbc979df54'
    for token in ('.sample(','.read(','.sample_compare(','dfdx(','dfdy(','noise(','sin(','cos(','pow(','discard_fragment('):
        assert raw.count(token)==updated.count(token),token
    print('PASS no extra samples, slope calls, noise, sin/cos, pow or discards. Textures, vertex and pass layout untouched.')
    peers=[]
    for n in (21,22,23,26,28,future):
        patch=root/f'协作/第{n}轮/F/改动.patch'
        if not patch.exists():continue
        data=local_patch(patch.read_text())
        if n==22:
            data=data.replace('     Pixel o;o.hdr=half4(half3(hdr),1);o.aux=half4(half3(n),half(z));return o;',
                              '     return {half4(half3(hdr),1),half4(half3(n),half(z)),mask};')
        peers.append((n,data))
    def stack(deltas):
        path.write_text(raw)
        for n,q in deltas:
            try: apply(q)
            except Exception:print('Failed at F',n);raise
        return path.read_text()
    own=[(0,delta)]
    assert stack(own+peers)==stack(peers+own)
    if peers and peers[-1][0]==future:
        assert stack(own+[peers[-1]])==stack([peers[-1]]+own)
    print('PASS patch round trip and both orders with F',*[n for n,q in peers])
    return raw,updated
def cpp(x):
    return x.replace('float3(','v(').replace('float2(','uv(').replace('float3 ','V ').replace('float2 ','V2 ').replace('dot(','simd_dot(').replace('c.b','c.z').replace('smoothstep(','smooth(').replace('saturate(','clamp(')
def program(raw,updated):
    assert span(raw,'vertex Out modelVertex','vertex Screen fullscreen')==span(updated,'vertex Out modelVertex','vertex Screen fullscreen')
    assert raw[:raw.index('        float4 marks=low.sample')]==updated[:updated.index('        // GroveArt')].replace('    bool mandarin=false;\n','')
    direct=span(updated,"    // Roll off only the peel's direct pigment response","    float3 ref=env")
    assert raw[raw.index('        grad=ln.sample(tri,t,5)'):]==updated[updated.index('        grad=ln.sample(tri,t,5)'):].replace(direct,'')
    for token in ['float4 marks=low.sample(tri,markUV,5);','float wear=dot(marks.rgb,float3(.3,.58,.12));',
                  'float arc=.32f*t.y;', 'c*=.84+wear*.69;']:
        assert token in updated
    g=(base/'Game/GroveArt.cpp').read_text()
    gr=(base/'Game/Grove.hpp').read_text()
    assert 'orange=Mat(0xff8515,Skin,.21)' in g
    assert 'at(scale(dim),[&]{\n            foundation(false);' in g
    assert 'beam*beam/(.42f+beam)' in direct
    assert 'float2 t=in.uv;' in raw
    s=(here/'peel.cpp').read_text()
    s=s.replace('/*BASE*/',span(g,'        ball(v(0,0,.433)','        rod(Z*.826'))
    s=s.replace('/*BRANCH*/',span(gr,'inline V tangerine','inline V carriage'))
    s=s.replace('/*TREE*/',span(g,'                ball(a,v(.066','                if(high)leaf(a+Z*.041'))
    select=span(updated,'        float arc=.32f*t.y;','        float4 marks=low.sample')
    s=s.replace('/*SELECT*/',cpp('bool mandarin=false;\n'+select))
    s=s.replace('/*DIRECT*/',cpp(direct))
    fn=span(updated,'        else if(mandarin){','}else c*=.84+wear*.69;')
    s=s.replace('/*MATERIAL*/',cpp(fn.replace('else if(mandarin){','',1)))
    sites={p.name for p in (base/'Game').iterdir() if p.suffix in ('.hpp','.cpp','.inc') and re.search(r'\bSkin\b',p.read_text())}
    assert sites=={'GroveLineArt.cpp','Relics.cpp','Slices.cpp','Merchandise.cpp','Sweets.cpp','GroveLand.cpp',
                   'CityArt.cpp','SmallRigs.cpp','Section.inc','Mesh.hpp','GroveArt.cpp','Objects.cpp','Remains.cpp'},sites
    return s
def check():
    with TemporaryDirectory(dir=here) as tmp:
        env=dict(environ,TMPDIR=tmp,LC_ALL='C',CLANG_MODULE_CACHE_PATH=tmp+'/cache')
        raw,updated=prepare(tmp,env,30)
        code=program(raw,updated)
        args=['clang++','-std=c++20','-O1','-Wall','-Wextra','-Werror','-Wno-unused-parameter','-isystem',
            str(base/'Game'),'-I',str(here),'-x','c++','-','-o','probe']
        run(args,input=code.encode(),check=True,cwd=tmp,env=env)
        with Popen([tmp+'/probe'],stdin=PIPE,cwd=tmp,env=env) as p:
            for name in ('08C','08N'):
                data=check_output(['ffmpeg','-nostdin','-hwaccel','none','-v','error','-threads','1','-filter_threads','1','-i',
                    str(base/('Assets/Textures/'+name+'.jpg')),'-frames:v','1','-pix_fmt','rgb24','-threads','1','-f','rawvideo','pipe:1'],env=env)
                assert len(data)==3*1024*1024
                p.stdin.write(data)
                del data
            p.stdin.close()
            assert p.wait()==0
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--photos',action='store_true')
    args=parser.parse_args()
    if args.photos:run(['python3','-B',str(here/'stills.py')],check=True)
    check()
