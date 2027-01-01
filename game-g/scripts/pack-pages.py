"""Only publish the current esbuild outputs and explicit public support files."""
from hashlib import sha256
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED, ZipInfo
import json
import re

out = Path(__file__).resolve().parents[1] / "dist"
items = json.loads((out / "pages-files.json").read_text())
if not {"index.html", "_headers", "404.html", "credits.txt"} <= items.keys() or len(items) > 1000:
    raise RuntimeError("Incomplete website")
dest = out / "dongbei-liaoning.zip"
temp = dest.with_suffix(".part")
with ZipFile(temp, "w") as zipout:
    for key, info in sorted(items.items()):
        if not re.fullmatch(r"(?:index|404)\.html|credits\.txt|_headers|assets/[\w.-]+\.(?:webp|png|jpg|js)", key):
            raise ValueError(key)
        data = (out / "pages" / key).read_bytes()
        if len(data) != info["bytes"] or sha256(data).hexdigest() != info["sha256"]:
            raise ValueError(key)
        zipout.writestr(ZipInfo(key), data, compress_type=ZIP_DEFLATED, compresslevel=6)
with ZipFile(temp) as site:
    if site.testzip() is not None or set(site.namelist()) != set(items):
        raise RuntimeError("Broken archive")
temp.replace(dest)
print(dest, round(dest.stat().st_size / 1048576, 2), "MiB")
