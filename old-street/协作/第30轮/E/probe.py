"""R30 uses the same temporary, single-core model harness as R29."""
from pathlib import Path
import runpy

if __name__=='__main__':
    source=Path(__file__).resolve().parents[2]/'第29轮/E/probe.py'
    runpy.run_path(str(source))['main'](30)
