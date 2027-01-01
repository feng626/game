from pathlib import Path
import json,re,zipfile,shutil,sys
base=Path('release/Windmere')
base.mkdir(exist_ok=True,parents=True)
keep=[*sorted(Path().glob("*.js")),Path("README.md"),Path("THREE-LICENSE.txt"),Path("package-lock.json"),Path("package.json"),Path("index.html"),Path("build.mjs"),Path("test.mjs"),Path("tests/flight.js")]
used=set()
for src in keep:
 for match in re.findall(r"""['"]\./(assets/[^'"]+)['"]""",src.read_text()):
  used.add(Path(match))
assert len(used)==10,used
keep+=sorted(used)
with zipfile.ZipFile('release/source.zip','w',compression=zipfile.ZIP_DEFLATED,compresslevel=8) as z:
 for item in keep:
  target=base/item
  target.parent.mkdir(exist_ok=True,parents=True)
  shutil.copyfile(item,target)
  z.write(target,Path('Windmere')/item)
with zipfile.ZipFile('release/source.zip') as z:
 assert z.testzip()==None
 print('source',len(keep),'files,',sum(i.file_size for i in z.infolist()),'bytes')
html=Path('dist/风栖学院·逐风之境.html').read_text()
assert 'window.flying=' not in html and '/*GAME*/' not in html
print('inlined files',html.count('data:image/jpeg;base64,'),html.count('data:audio/mpeg;base64,'))
print('build',len(html.encode('utf8')))
