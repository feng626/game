"""Bundle the offline entry points and UTF-8 instructions, then verify."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
from tempfile import NamedTemporaryFile
import re
import sys

root = Path(__file__).resolve().parents[1]
county = "--county" in sys.argv
name, mode = ("辽宁全境", "county") if county else ("河西老宅", "hexi")
dest = root / f"东北人家-{name}-离线版.zip"
files = (f"{name}.html", "dongbei.html", f"{name}-玩法.txt")
if county:
    files += ("桂枝姐的锅台.html",)
    if "./dongbei.html?try=county&amp;spot=guizhi" not in (root / files[-1]).read_text(encoding="utf-8"):
        raise RuntimeError("锅台入口链接有误")
intro = (root / files[0]).read_text(encoding="utf-8")
if f"./dongbei.html?try={mode}" not in intro:
    raise RuntimeError("试玩入口链接有误")

# The standalone file carries the licence text of bundled code. Include
# recording and terrain credits separately so they remain human-readable.
credits = (root / "dongbei/assets/README.md").read_text(encoding="utf-8")
credits = re.sub(r"\[([^\]]+)\]\((?!https?://)[^)]+\)", r"\1", credits)
with NamedTemporaryFile(dir=root, suffix=".zip.part", delete=False) as work:
    temporary = Path(work.name)
try:
    with ZipFile(temporary, "w", ZIP_DEFLATED, compresslevel=6) as z:
        for name in files:
            z.write(root / name, name)
        z.writestr("素材与录音来源.txt", credits)
    with ZipFile(temporary) as z:
        if z.testzip() is not None:
            raise ValueError("压缩包校验失败")
        for name in files:
            if z.read(name) != (root / name).read_bytes():
                raise ValueError(name)
    temporary.replace(dest)
finally:
    temporary.unlink(missing_ok=True)
print(dest.name, round(dest.stat().st_size / 1048576, 1), "MiB")
