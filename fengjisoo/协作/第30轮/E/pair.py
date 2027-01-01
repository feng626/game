"""Apply the bare 29E and 30E changes in both orders; CPU-only geometry smoke test."""
import csv
import os
from pathlib import Path
import runpy
import subprocess
import tempfile

here=Path(__file__).resolve().parent
wind=here.parents[1]/'第29轮/E'
harness=runpy.run_path(str(wind/'probe.py'))
source=harness['source']
digest=harness['digest']
piece=harness['piece']
model=harness['model']

def check():
    original=source/'GroveArt.cpp'
    assert digest(original)=='3a5c6a1cbbd42ff9d3d2b1be31b7dfd0f6f007d5a932824cb0dbb0f53de92d06'
    with tempfile.TemporaryDirectory(dir=here) as tmp:
        work=Path(tmp)
        env=dict(os.environ,TMPDIR=tmp,CLANG_MODULE_CACHE_PATH=str(work/'cache'),GIT_CEILING_DIRECTORIES=tmp)
        def run(*args,at=work):
            subprocess.run(args,cwd=at,env=env,check=True)
        def apply(label,pieces):
            g=work/label/'Game'
            g.mkdir(parents=True)
            file=g/'GroveArt.cpp'
            file.write_bytes(original.read_bytes())
            for folder in pieces:
                run('git','apply','--no-index','--whitespace=error-all','-p1',folder/'改动.patch',at=g.parent)
            print(label,digest(file),flush=True)
            return file
        trial=apply('wind_tea',[wind,here])
        rev=apply('tea_wind',[here,wind])
        assert digest(trial)==digest(rev)
        common=['clang++','-std=c++20','-Wall','-Wextra','-Werror','-Wno-unused-parameter','-g0','-O1',
                '-I',source,'-I',source.parent/'Tests','-I',wind,'-I',here]
        unit='#include "OrchardCheck.hpp"\nnamespace alley {\n'
        unit+=piece((source/'Street.cpp').read_text(),'void Models::blade(','void Models::leaves(')+'}\n'
        unit+=model(original.read_text(),'original')
        unit+=model(trial.read_text(),'test')
        unit+='\nusing namespace yardtest;\n'
        unit+=piece((here/'HedgeCheck.hpp').read_text(),'double coverage(','// Measure the old')
        unit+="""
int main(){
    original::Actor a{};test::Actor b{};
    for(int j=int(Body::Honeybee);j<bodyCount;j++){a.buildProduce(Body(j));b.buildProduce(Body(j));}
    assert(a.meshes.size()==b.meshes.size()&&a.r.state==b.r.state);
    std::set<int> expected;
    for(Body body:{Body::Pinwheel,Body::TeaRow}){
        const auto& r=b.rig[int(body)];
        expected.insert(r.chin);expected.insert(r.lid);
        if(body==Body::TeaRow)expected.insert(r.extra);
    }
    for(unsigned i=0;i<a.meshes.size();i++)assert(same(a,b,i)==!expected.count(i));
    printf("Pair: %zu of %zu meshes changed. Unchanged static geometry. Model bytes %+d\\n",
           expected.size(),a.meshes.size(),40*(int(b.vertices.size())-int(a.vertices.size()))+
           4*(int(b.indices.size())-int(a.indices.size())));
    Geometry old(a),now(b);
    std::ifstream in("eyes.txt");Follow f;int n=0;
    while(f.read(in)){
        Body form=f.name.starts_with("wheel")||f.name=="orchard4620"?Body::Pinwheel:Body::TeaRow;
        float az=f.name=="wheel100"?-48:f.name=="orchard4620"?-25:f.name=="grove-leave"?39:0;
        M root=f.root(az);auto c=f.camera(form,az);
        Span ratio;
        for(int j=0;j<17;j++)for(float jaw:{0.f,.5f,1.f}){
            auto was=poseOf(a,form,jaw,j*.82f,f.time+j*.17f,true,root);
            auto trial=poseOf(b,form,jaw,j*.82f,f.time+j*.17f,true,root);
            ratio.add(coverage(now,trial,c)/coverage(old,was,c));
        }
        assert(ratio.hi<1.f);
        printf("%s az%+.0f 51 poses projected triangle area ratio %.3f..%.3f\\n",f.name.c_str(),az,ratio.lo,ratio.hi);n++;
    }
    assert(n==8);
}
"""
        (work/'pair.cpp').write_text(unit)
        run(*common,work/'pair.cpp','-o',work/'pair')
        with harness['shots'].open() as f:
            rows={r['event']:r for r in csv.DictReader(f)}
        with (work/'eyes.txt').open('w') as f:
            for label in ['wheel50','wheel100','orchard4620','grove-pieces','grove-leave','grove-exit','grove-inside','small3844']:
                row=rows[label]
                print(label,*(row[k] for k in ('posX','posY','posZ','eyeX','eyeY','eyeZ','length','seconds')),file=f)
        run(work/'pair')

if __name__=='__main__':
    check()
