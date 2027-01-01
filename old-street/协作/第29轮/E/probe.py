"""Single CPU unit. Link only a model builder and the checks, never a game."""
import argparse
import csv
import hashlib
import os
from pathlib import Path
import subprocess
import tempfile

here = Path(__file__).resolve().parent
root = here.parents[2]
source = root / '.work/round23/initial/Game'
shots = root / '.work/round21/verifyGrove/index.csv'

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def piece(text, first, end):
    k = text.index(first)
    return text[k:text.index(end,k+1)]

def model(text, namespace):
    impl = text.replace('namespace alley {','namespace '+namespace+''' {
struct Actor:Scene{
    void drawProduce(Draws&,Body,M,float,float,float,float,bool)const;
    void buildProduce(Body);
};''',1)
    return impl.replace('Models::','Actor::')

def main(n):
    flags = argparse.ArgumentParser()
    flags.add_argument('--stack',action='store_true',help='also check 23D, 23E and 24E + 29E (+30E for the tea check)')
    flags.add_argument('--syntax',action='store_true',help='stop after checking the patched source')
    a=flags.parse_args()
    dst=root/f'协作/第{n}轮/E'
    assert digest(source/'GroveArt.cpp')=='3a5c6a1cbbd42ff9d3d2b1be31b7dfd0f6f007d5a932824cb0dbb0f53de92d06'
    def change(q):
        return root/f'协作/第{q[:2]}轮/{q[2]}/改动.patch'
    extra=['23D','23E','24E']+(['29E'] if n==30 else []) if a.stack else []
    with tempfile.TemporaryDirectory(dir=dst) as tmp:
        w=Path(tmp)
        env=dict(os.environ,TMPDIR=tmp,CLANG_MODULE_CACHE_PATH=str(w/'cache'))
        def run(*args,at=w):
            subprocess.run(args,cwd=at,env=env,check=True)
        def make(name,seq):
            g=w/name/'Game'
            g.mkdir(parents=True)
            for file in ['GroveArt.cpp','Rigs.cpp','Breakage.cpp','GroveLand.cpp']:
                (g/file).write_bytes((source/file).read_bytes())
            for edit in seq:
                run('patch','-s','-f','-F','0','-p1','-i',change(edit),at=g.parent)
            return g
        edit=f'{n}E'
        base=make('prior',extra)
        trial=make('candidate',extra+[edit])
        if a.stack:
            rev=make('reverse',[edit]+extra[::-1])
            for file in ['GroveArt.cpp','Rigs.cpp','Breakage.cpp','GroveLand.cpp','OrangeCrown.hpp']:
                assert digest(trial/file)==digest(rev/file),file
        print('CPU',extra+[edit], 'zero fuzz, reverse='+str(a.stack),'new',digest(trial/'GroveArt.cpp'),flush=True)
        common=['clang++','-std=c++20','-Wall','-Wextra','-Werror','-Wno-unused-parameter','-g0','-O1',
                '-I',trial,'-I',source,'-I',source.parent/'Tests','-I',here,'-I',dst]
        if a.syntax:
            run(*common,'-fsyntax-only',trial/'GroveArt.cpp')
            return
        text=(source/'Street.cpp').read_text()
        unit='#include "OrchardCheck.hpp"\nnamespace alley {\n'
        unit+=piece(text,'void Models::blade(','void Models::leaves(')+'}\n'
        unit+=model((base/'GroveArt.cpp').read_text(),'original')
        unit+=model((trial/'GroveArt.cpp').read_text(),'test')
        unit+='\n#include "'+('GateCheck.hpp' if n==29 else 'HedgeCheck.hpp')+'"\n'
        (w/'check.cpp').write_text(unit)
        run(*common,w/'check.cpp','-o',w/'unit')
        keys=['wheel50','wheel100','orchard4620'] if n==29 else ['grove-pieces','grove-leave','grove-exit','grove-inside','small3844']
        with shots.open() as f:
            rows={r['event']:r for r in csv.DictReader(f)}
        with (w/'eyes.txt').open('w') as f:
            for label in keys:
                row=rows[label]
                values=[row[k] for k in ('posX','posY','posZ','eyeX','eyeY','eyeZ','length','seconds')]
                print(label,*values,file=f)
        run(w/'unit')

if __name__=='__main__':
    main(29)
