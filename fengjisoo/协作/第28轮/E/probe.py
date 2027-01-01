"""Run only the lightweight round-28 CPU measurement, with round 25/26 attached."""
from pathlib import Path
import runpy
here=Path(__file__).resolve().parent
runpy.run_path(str(here.parents[1]/'第27轮/E/probe.py'))['run'](here/'Plate.cpp',here/'改动.patch')
