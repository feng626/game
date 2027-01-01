"""Build a camera, two jaws and one shared wheel in isolation. No game objects or caches from the live build."""
from pathlib import Path
import os, subprocess, argparse, hashlib, csv, tempfile

here=Path(__file__).resolve().parent
root=here.parents[2]
base=root/'.work/round26/initial/Game'
refs=root/'协作/第25轮/D/数据/studyWindow.csv'
loop=root/'.work/round26/oldLoop/index.csv'
sha={
    'NewRigs.cpp':'5cbb971cac52c21205925b22d0a952ba38418f2f85119456f5b145c3aad333e1',
    'Curios.cpp':'514e573b26cd19fd2abb9308f14086c30f2b13efa309f25e3284acb964505550',
    'Coach.cpp':'8bca9fda29c91e72e195a639bbfdaa1ec09feea0172194d7200de0d972704ebe',
    'Heroes.cpp':'4900f104922834a83a57a23fee04d0728bca954f77c7db6e54c7aac928212a2d',
    'Play.hpp':'aa888f52171e0f6e19b6e7e3f1d2d349133950b185945175d596724813835853',
    'Mesh.hpp':'dd35192aa968a9f4727038472f6edbf892abe674553c56bf55f4ab72d4fb47bf',
}
def digest(file):
    return hashlib.sha256(file.read_bytes()).hexdigest()
def code(file):
    return (base/file).read_text()
def part(text,first,last):
    k=text.index(first)
    return text[k:text.index(last,k+1)]
def body(headers):
    assert 'Body::CameraBox' not in code('Movement.cpp') and 'default:break;' in code('Movement.cpp')
    case=part(code('Curios.cpp'),'        case Body::CameraBox:{','        case Body::Sewing:{')
    jaw=part(code('Coach.cpp'),'void Models::jaw(','void Models::buildCoach(')
    wheel=part(code('Heroes.cpp'),'    wheel=model(','    auto coach=')
    return '''#include "Craft.hpp"
#include "Muzzles.hpp"
#include "OrchardCheck.hpp"
'''+headers+'''
namespace alley{
'''+jaw+'''
constexpr Body cameraForm=Body::CameraBox;
void Craft::body(){switch(b){
'''+case+'''
    default:assert(false);
}}
void Craft::movement(){assert(b==cameraForm);}
struct CameraModel:Scene{
    const Rig& mount()const{return rig[int(cameraForm)];}
    void tireOnly(){
        const Mat rubber=tire(0x211d1c),chrome=steel(0xd8d0bb,.24f),ivory=lacquer(0xeed4a0,.44f),dark=steel(0x47403c,.39f);
'''+wheel+'''
    }
};
}
using namespace yardtest;
'''
def actor(src,name):
    assembly=part(src,'    auto& rig=this->rig[int(form)];','void Models::drawCollectible(')
    draw=src[src.index('    auto& r=rig[int(b)];'):].strip()[:-1]
    return 'struct '+name+''':CameraModel{
    void make(){
        tireOnly();
        Body form=cameraForm;
'''+assembly+'''
    void poseAt(Draws& list,M root,float bite,float turn,float spin,float clock,bool alive)const{
        Body b=cameraForm;
'''+draw+'''
};
'''
def main(n):
    parser=argparse.ArgumentParser()
    parser.add_argument('--stack',action='store_true',help='check both orders, isolate just this change')
    parser.add_argument('--syntax',action='store_true')
    a=parser.parse_args()
    def path(round):
        return root/f'协作/第{round}轮/E'
    for name,s in sha.items(): assert digest(base/name)==s,name
    with tempfile.TemporaryDirectory(dir=path(n)) as tmp:
        w=Path(tmp)
        env=dict(os.environ,TMPDIR=tmp,CLANG_MODULE_CACHE_PATH=str(w/'cache'),GIT_CEILING_DIRECTORIES=tmp)
        def run(*args,cwd=w):
            subprocess.run(args,env=env,cwd=cwd,check=True)
        def apply(which,sequence,git=False):
            target=w/which/'Game'
            target.mkdir(parents=True)
            (target/'NewRigs.cpp').write_bytes((base/'NewRigs.cpp').read_bytes())
            for j in sequence:
                p=path(j)/'改动.patch'
                if git:run('git','apply','--no-index','--whitespace=error-all','-p1',p,cwd=target.parent)
                else:run('patch','-s','-f','-F','0','-p1','-i',p,cwd=target.parent)
            return target
        before=[63-n] if a.stack else []
        old=apply('prior',before)
        trial=apply('trial',before+[n])
        reverse=apply('git',[n]+before,True)
        files={p.name:digest(p) for p in trial.iterdir()}
        assert files=={p.name:digest(p) for p in reverse.iterdir()}
        print('local CPU, zero fuzz',before+[n], 'git reverse', [n]+before,files,flush=True)
        common=['clang++','-std=c++20','-Wall','-Wextra','-Werror','-Wno-unused-parameter','-g0','-O1',
                '-I',trial,'-I',base,'-I',base.parent/'Tests','-I',path(29),'-I',here,'-I',path(n)]
        if a.syntax:
            run(*common,'-fsyntax-only',trial/'NewRigs.cpp')
            return
        headers=''.join(f'#include "{h}"\n' for h in files if h.endswith('.hpp'))
        out=body(headers)+actor((old/'NewRigs.cpp').read_text(),'Baseline')+actor((trial/'NewRigs.cpp').read_text(),'Reworked')
        out+='#include "CameraCheck.hpp"\n#include "'+('SideTest.hpp' if n==31 else 'FaceTest.hpp')+'"\n'
        (w/'unit.cpp').write_text(out)
        run(*common,w/'unit.cpp','-o',w/'unit')
        records={}
        for f in (refs,loop):
            with f.open() as h:records.update({q['event']:q for q in csv.DictReader(h)})
        with (w/'views.txt').open('w') as h:
            for label in ['slide2835','turn2799','face77','mouseFold26','five5922']:
                r=records[label]
                print(label,*(r[i] for i in ['posX','posY','posZ','eyeX','eyeY','eyeZ','length','seconds']),file=h)
        run(w/'unit')
if __name__=='__main__':
    main(31)
