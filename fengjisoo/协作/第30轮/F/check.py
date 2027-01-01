"""Standalone CPU regression. No game objects, Metal compiler, GPU or image output."""
from pathlib import Path
from tempfile import TemporaryDirectory
from hashlib import sha256
from subprocess import check_output,run
from os import environ
import argparse,re,csv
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
    assert hashes[1:]==('6d4fd0c78965737ee0f992af6d2118ba6318edfa5939650754711d944e6ab415','83ec3a7649397bd476a09a2c96e033104f0cb1110411cfedd5f151748c47580a')
    assert hashes[0]=='03379e6ceb0589341888115c471b8fc71e51ee2b256e8a6e39667bdbc979df54'
    for token in ('if(','for(','while(','fract(','.sample(','.read(','.sample_compare(','dfdx(','dfdy(','noise(','sin(','cos(','pow(','discard_fragment('):
        assert raw.count(token)==updated.count(token),token
    print('PASS same sample, gradient, hash, fract, trigonometric, pow, discard and branch call counts.')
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
        together=stack(own+[peers[-1]])
        assert together==stack([peers[-1]]+own)
        print('F29+30 combined SHA-256:',sha(together))
    print('PASS patch round trip and both orders with F',*[n for n,q in peers])
    return raw,updated
def cpp(x):
    return x.replace('float3(','v(').replace('float2(','uv(').replace('float3 ','V ').replace('float2 ','V2 ').replace('dot(','simd_dot(').replace('c.b','c.z').replace('smoothstep(','smooth(').replace('saturate(','clamp(')
def msl(src):
    return re.sub(r'(?<![\w.])(\d+\.\d*|\.\d+)(?![\w.])',r'\1f',cpp(src)).replace(
        'floor(st)','simd_floor(st)').replace('v(1.f)','white')
def blocks(x):
    return (span(x,'inline float teaSprig','// V = normalize(f.eyeTan'),
            span(x,'    if(kind==17u&&in.local.w>.001f){','    float3 albedo=pow(clamp(c'),
            span(x,'    if(kind==17){\n        float mid=', '    if(kind==18)hdr+=albedo'))
def program(raw,updated):
    before,after=blocks(raw),blocks(updated)
    u=updated
    for a,b in zip(before,after):
        assert b in u
        u=u.replace(b,a)
    assert u[u.index('inline float teaSprig'):]==raw[raw.index('inline float teaSprig'):]
    assert u[:u.index('// A clipped tea hedge')]==raw[:raw.index('// Two layers of tapered shoots.')]
    g=(base/'Game/GroveArt.cpp').read_text()
    assert 'at(scale(dim),[&]{\n            foundation(false);' in g
    br=(base/'Game/Breakage.cpp').read_text()
    assert 'const Mat core=wood(0xc99559,.43f).rotUV(),rind=wood(0x899c38,.32f);' in br
    sites=[]
    for f in (base/'Game').iterdir():
        if f.suffix not in ('.inc','.cpp','.hpp','.def'):continue
        for line in f.read_text().splitlines():
            if 'Leaf' in line and ('.edge(' in line or 'shell(' in line):sites.append((f.name,line.strip()))
            assert not re.search(r'\.abrasion\s*=',line) or f.name=='Mesh.hpp'
    assert len(sites)==2 and all(n=='GroveArt.cpp' for n,l in sites),sites
    assert 'o.local=float4(float3(v.p),float(v.params>>24)/255.f);' in raw
    code=(here/'sprigs.cpp').read_text()
    code=code.replace('/*LEAF*/',span(g,'    auto leaf=[&]', '    auto fruit=[&]'))
    code=code.replace('/*GROVE*/',span(g,'        case Body::TeaRow:{','        case Body::Mandarin:fruit'))
    code=code.replace('/*NOISE*/',msl(span(raw,'float noise(float2 p)','float3 shadowUv')))
    for tag,body in zip(('OLD','NEW'),(before,after)):
        rate=body[1].split('>.001f){',1)[1].split('        float cover=',1)[0]
        if 'float narrow=' in body[1]:
            rate+=span(body[1],'            float area=','            float blur=')+'        texel=max(texel,narrow);'
        code=code.replace('/*'+tag+'_RATE*/',msl(rate))
        for slot,part in zip(('FIELD','STAIN','LIGHT'),body):
            code=code.replace('/*'+tag+'_'+slot+'*/',msl(part).replace('teaSprig','tea'+tag))
    sec=(base/'Game/Grove.cpp').read_text()
    assert 'Random seed{927341};' in sec and 'row(pt(3.7,20.1),pt(17.21,20.1),9);' in sec
    assert 'M local=trans(a.pos)*rx(level?0.f:descent(a.pos.y))*rz(-a.yaw)*scale(lot.scale);' in br
    assert 'TeaRow,"方糖茶篱","把树篱咬出一个豁口",1.05,.029,3,Foliage' in (base/'Game/Collectibles.def').read_text()
    assert 'M matrix=trans(point)*rotation*scale(shrink)*trans(-c.origin)*c.initial;' in br
    code=code.replace('/*RELEASE*/',span(br,'        float shrink=1-smooth(.136f,.994f,t);','        bool wood=looseTimber'))
    hub=span((base/'Game/Grove.hpp').read_text(),'inline constexpr V hub=',';').split('=')[1]
    code=code.replace('/*HUB*/',hub)
    with (root/'.work/round21/oldGrove/index.csv').open() as f:
        rows={r[0]:r for r in csv.reader(f) if r}
    views=[]
    for name,x,y in [('grove-cut2',1056,390),('angle3517',515,445),('grove-pieces',1053,402)]:
        eye=rows[name][7:10]
        fade=1-.33*(((x/1152-.5)*1.1)**2+((y/648-.5)*.96)**2)
        views.append('View{"'+name+'",v('+','.join(eye)+'),'+str(fade)+'f}')
    code=code.replace('/*VIEWS*/',','.join(views))
    assert '/*' not in code
    return code
def check():
    with TemporaryDirectory(dir=here) as tmp:
        env=dict(environ,TMPDIR=tmp,LC_ALL='C',CLANG_MODULE_CACHE_PATH=tmp+'/cache')
        raw,updated=prepare(tmp,env,29)
        code=program(raw,updated)
        args=['clang++','-std=c++20','-O1','-Wall','-Wextra','-Werror','-Wno-unused-parameter','-isystem',
            str(base/'Game'),'-I',str(here),'-x','c++','-','-o','probe']
        run(args,input=code.encode(),check=True,cwd=tmp,env=env)
        run([tmp+'/probe'],check=True,cwd=tmp,env=env)
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--photos',action='store_true')
    args=parser.parse_args()
    if args.photos:run(['python3','-B',str(here/'stills.py')],check=True)
    check()
