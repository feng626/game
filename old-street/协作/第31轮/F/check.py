"""Extract the actual generated meshes from the frozen source. No runtime or renderer."""
from pathlib import Path
from tempfile import TemporaryDirectory
from hashlib import sha256
from subprocess import run
from os import environ
import csv,sys
here=Path(__file__).resolve().parent
root=here.parents[2]
work=root/'.work/round25'
base=work/'initial'
view=work/'view-39rvdeyb'
file='Game/Land.cpp'
def span(text,start,end):
    a=text.index(start)
    return text[a:text.index(end,a)]
def make_rigs():
    with (work/'studyWindow/index.csv').open() as f:
        rows={r['event']:r for r in csv.DictReader(f)}
    # Stem outlines, root/road contact line and independent soil check.
    # All in original 1152 x 648 screen coordinates. Image y increases down.
    marks={
      'slide2807':(-1,[(862,506),(873,509),(884,512),(895,514),(906,515),(917,516)],
                   [(859,64),(853,94),(848,119),(834,193),(829,219),(825,237)],(917,476)),
      'slide2823':(1,[(848,448),(859,451),(870,455),(892,458),(903,459),(914,460),(925,460),(936,458)],
                   [(1031,28),(1020,80),(1000,167),(994,193),(988,219),(984,237)],(886,407)),
      'slide2824':(1,[(848,450),(859,453),(870,456),(881,457),(892,458),(903,459),(914,460),(925,459),(936,457)],
                   [(1025,28),(1014,80),(988,193),(982,219),(978,237)],(886,407)),
      'slide2896':(1,[(290,453),(301,455),(312,457),(323,457),(334,455),(345,454),(356,453),(367,451)],
                   [(530,50),(529,64),(528,76),(527,86),(526,94),(526,102)],(299,404))}
    rigs=[]
    for name,(side,foot,body,goal) in marks.items():
        row=rows[name]
        assert int(row['route'])==25
        xyz=','.join(row['eye'+k] for k in 'XYZ')
        pts=lambda a:'{'+','.join(f'uv({x},{y})' for x,y in a)+'}'
        rigs.append('{"%s",v(%s),%sf,%d,%s,%s,uv(%d,%d)}'%(name,xyz,row['heading'],side,pts(foot),pts(body),*goal))
    return ',\n'.join(rigs)
def program(original,candidate):
    st=(base/'Game/Street.cpp').read_text()
    tree=span(st,'void Scene::tree(','void Scene::homes(').replace('Scene::tree','Fixture::tree')
    trunks=span(st,'    V trunks[]={road','    for(int j=0;j<5;j++)')
    earth=span(original,'earth(0x877353,',',\n turf(')
    road=span(st,'        float split[]={-.023f,','        for(int s:{-1,1}){')
    edge=span(original,'    auto edge=[&](float x0,', '    part([&]{')
    both=lambda x:span(x,'        for(auto& s:sites)if(s.kind==K::Tree','        edge(-14,-5.89')
    assert original.replace(both(original),both(candidate))==candidate
    code=(here/'soil.cpp').read_text()
    for k,v in [('TREE',tree),('TRUNKS',trunks),('EARTH','Mat '+earth+';'),('EDGE',edge),
                ('BEFORE',both(original)),('AFTER',both(candidate)),('ROAD', 'Mat groundMat,asphalt;\n'+road),('VIEWS',make_rigs())]:
        code=code.replace('/*'+k+'*/',v)
    workshop=(base/'Game/Workshop.cpp').read_text()
    post=span(workshop,'block(v(s*(shopHalf+.15),.028,1.56)','\n')
    with (work/'studyWindow/index.csv').open() as src:
        blocked=next(r for r in csv.DictReader(src) if r['event']=='slide2835')
    eye='v('+','.join(blocked['eye'+k] for k in 'XYZ')+')'
    code=code.replace('/*POST*/','post.'+post).replace('/*BLOCKED*/',eye).replace('/*BEARING*/',blocked['heading']+'f')
    assert '/*' not in code
    return code
def execute():
    for name in ('Game/Workshop.cpp','Game/Math.hpp','Game/Mesh.hpp','Game/World.hpp','Game/Street.cpp',file):
        if (view/name).exists():
            assert (view/name).read_bytes()==(base/name).read_bytes()
    raw=(base/file).read_text()
    patch=(here/'改动.patch').read_text()
    with TemporaryDirectory(dir=here) as tmp:
        path=Path(tmp)/file
        path.parent.mkdir()
        path.write_text(raw)
        env=dict(environ,TMPDIR=tmp,LC_ALL='C',CLANG_MODULE_CACHE_PATH=tmp+'/cache',GIT_CEILING_DIRECTORIES=str(here))
        def call(args,data='',**kw):
            run(args,input=data.encode(),cwd=tmp,env=env,check=True,**kw)
        ga=['git','apply','--no-index','--whitespace=error-all']
        call(ga+['--check','-'],patch)
        call(ga+['-'],patch)
        candidate=path.read_text()
        digests=tuple(sha256(s.encode()).hexdigest() for s in (raw,candidate,patch))
        assert digests==('804a4658b77531babdef1497b266e550d82bd6b9eeec3008c1edabbef950a18b','dfcf20ac4d9c2c747935b17b0e3fc40595baae1e544ee4d943c184f98c3c9731','5cb97b2806337103d66539f5e31ffc557bee1a58a289b4f279abdf939195f5e9')
        print('SHA-256 original, candidate, patch:',*digests,sep='\n')
        cc=['clang++','-std=c++20','-O1','-isystem',str(base/'Game')]
        call(cc+['-fsyntax-only',file])
        call(ga+['--reverse','-'],patch)
        assert path.read_text()==raw
        call(cc+['-Wall','-Wextra','-Werror','-Wno-unused-parameter','-x','c++','-','-o','probe'],program(raw,candidate))
        call([tmp+'/probe'])
if __name__=='__main__':
    if '--photos' in sys.argv:run([sys.executable,'-B',str(here/'stills.py')],check=True)
    execute()
