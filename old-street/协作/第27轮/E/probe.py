"""Serial CPU checks for the fixed round-17 studio route. No graphics entry point."""
from pathlib import Path
import os,hashlib,subprocess,tempfile,argparse

root=Path(__file__).resolve().parents[3]
fixed=root/'.work/round17'
def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()
def run(unit,rate_patch=None):
    args=argparse.ArgumentParser()
    mode=args.add_mutually_exclusive_group()
    if rate_patch is None:
        mode.add_argument('--stock',action='store_true',help='use the original round-17 NewRigs.o')
    else:
        mode.add_argument('--rate',action='store_true',help='test the camera-only wheel gearing after 25/26')
    args.set_defaults(stock=False,rate=False)
    args.add_argument('--view',type=Path,default=fixed/'view-mgp9x1q5')
    args.add_argument('--objects',type=Path,default=fixed/'team/Objects')
    mode.add_argument('--current',action='store_true',help='use a later --view and its matching --objects without applying patches')
    args.add_argument('--detail',action='store_true')
    if unit.name=='Transition.cpp':
        args.add_argument('--single',action='store_true',help='require exactly one visible and nonintersecting player shell')
    a=args.parse_args()
    view=a.view.resolve()
    base=fixed/'initial'
    src=unit.resolve()
    orig=base/'Game/NewRigs.cpp'
    objs=sorted(a.objects.resolve().glob('*.o'))
    assert objs and (view/'Game/Play.hpp').is_file()
    assert not (a.stock and a.current)
    if not a.current:
        assert sha(view/'Game/Draw.cpp')=='0d41fb0e20415ec0bb33678302f4ff78e547493fb2c98519862b98294b061bed'
        assert sha(view/'Game/StudioDraw.cpp')=='c4272c48879c9128789f3343981d6538dc099fbf0976ca56107f6305e0cb2c60'
        assert sha(view/'Game/Curios.cpp')=='514e573b26cd19fd2abb9308f14086c30f2b13efa309f25e3284acb964505550'
        assert sha(orig)=='c61778a8e7cee5a22b8097f9b0632424c4a19e1b07bd4f5f8c0793dc21471cd4'
    with tempfile.TemporaryDirectory(dir=src.parent) as t:
        work=Path(t)
        env=dict(os.environ,TMPDIR=t,CLANG_MODULE_CACHE_PATH=str(work/'cache'))
        def call(*cmd):
            subprocess.run(cmd,env=env,check=True,cwd=work)
        flags=['clang++','-std=c++20','-O1','-g0','-I',view/'Game','-I',base/'Game',
               '-I',view/'Tests','-I',base/'Tests']
        def entry(name):
            return next(p for p in objs if p.stem==name)
        if not a.stock and not a.current:
            path=work/'Game/NewRigs.cpp'
            path.parent.mkdir()
            path.write_bytes(orig.read_bytes())
            if a.rate:call('patch','--dry-run','-p1','-F','0','-s','-i',rate_patch)
            for n in (25,26):
                call('patch','-p1','-F','0','-s','-i',root/f'协作/第{n}轮/E/改动.patch')
            assert sha(path)=='684b19c4c56075905355db43a3b662911fc58c019b8a1e6dc0a234792b9f35ad'
            if a.rate:call('patch','-p1','-F','0','-s','-i',rate_patch)
            obj=work/'NewRigs.o'
            call(*flags,'-c',path,'-o',obj)
            objs[objs.index(entry('NewRigs'))]=obj
        print('CPU',src.name,view.name,'current' if a.current else 'stock' if a.stock else 'E25+26+28' if a.rate else 'E25+26',
              ' '.join(f'{s}={sha(entry(s))[:12]}' for s in ('Draw','StudioDraw','Studio','Motion','NewRigs')),flush=True)
        call(*flags,'-Wall','-Wextra','-Werror','-Wno-unused-parameter','-c',src,'-o',work/'probe.o')
        call('clang++',work/'probe.o',*objs,'-o',work/'probe')
        runtime=['detail'] if a.detail else []
        if a.rate:runtime.append('rate')
        if a.current:runtime.append('current')
        if getattr(a,'single',False):runtime.append('single')
        status=subprocess.run([work/'probe',*runtime],cwd=work,env=env).returncode
        if status:raise SystemExit(status)
if __name__=='__main__':
    run(Path(__file__).with_name('Transition.cpp'))
