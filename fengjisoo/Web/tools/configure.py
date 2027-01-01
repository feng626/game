"""Point at a local Emscripten SDK without changing any system profile."""
from pathlib import Path
import shutil
work=Path(__file__).resolve().parents[2]/'.work/weblab'
tool=work/'toolchain'
assert (tool/'bin/clang').exists()
assert (tool/'emscripten/em++').exists()
values={'LLVM_ROOT':str(tool/'bin'),'BINARYEN_ROOT':str(tool),'NODE_JS':[shutil.which('node')]}
(work/'emscripten.cfg').write_text('\n'.join(f'{k} = {v!r}' for k,v in values.items())+'\n')
(work/'tmp').mkdir(exist_ok=True)

