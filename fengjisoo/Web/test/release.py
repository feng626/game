"""Check the exact Pages payload, including generated and lazy-loaded files."""
from pathlib import Path
from zipfile import ZipFile
from struct import unpack_from
import gzip
import json
import re

root = Path(__file__).resolve().parents[2]
dist = root / "Web/dist"
website = root / ".work/weblab/old-street.zip"
assets = {"mark.svg", "wordmark.svg", "style.css", "index.html", "licenses.txt", "_headers",
          "speaker.wasm", "town.bin", "shade.bin", "gl.bin", "art/letters.bin", "art/light.bin",
          "art/River.webp", "art/Canopy.webp", "art/cover.webp"}
assets.update(f"art/{kind}{i}.webp" for kind in ("m", "f", "start") for i in range(12))
assets.update(f"art/body{i}.webp" for i in range(108))
assets.update(f"audio/{i}.bin" for i in range(6))
modules = {"app", "adaptive", "audio", "control", "gl", "gpu", "hud", "icons",
           "loader", "menu", "runtime", "speaker", "storage", "town"}

with ZipFile(website) as z:
    assert z.testzip() is None
    names = set(z.namelist())
    assert len(names) == len(z.infolist()) < 1000
    suffix = "mjs" if "app.mjs" in names else "js"
    assets.update(f"{name}.{suffix}" for name in modules)
    assert names == assets, sorted(names ^ assets)
    for item in z.infolist():
        name = item.filename
        assert 0 < item.file_size < 25 * (1 << 20), name
        data = z.read(item)
        assert b"/Users/" not in data and b"streetTest" not in data, name
        if name.endswith(".webp"):
            assert data[:4] == b"RIFF" and data[8:12] == b"WEBP", name
            assert unpack_from("<I", data, 4)[0] + 8 == len(data), name
        if name.endswith((".html", ".css", ".mjs", ".js")):
            for target in re.findall(r"""['"]\./([\w./-]+\.(?:js|mjs|css|svg|webp))['"]""", data.decode()):
                assert target in names, (name, target)
    assert b"activeTest" not in z.read(f"app.{suffix}")
    wasm = gzip.decompress(z.read("town.bin"))
    assert wasm == (dist / "town.wasm").read_bytes() and wasm[:4] == b"\0asm"
    assert z.read("speaker.wasm") == (dist / "speaker.wasm").read_bytes()
    assert b"/Users/" not in wasm
    wgsl = json.loads(gzip.decompress(z.read("shade.bin")))
    glsl = json.loads(gzip.decompress(z.read("gl.bin")))
    assert len(wgsl) == len(glsl) == 12
    assert {Path(p).stem for p in wgsl} == set(glsl.keys())
    light = gzip.decompress(z.read("art/light.bin"))
    version, vertices = unpack_from("<II", light)
    assert version == 0x31434F41 and len(light) == vertices + 32
    assert len(gzip.decompress(z.read("art/letters.bin"))) % 2048 == 0
    tracks = []
    for k in range(6):
        data = z.read(f"audio/{k}.bin")
        pos = 0
        while pos < len(data):
            track, frames, size = unpack_from("<III", data, pos)
            assert frames and size
            tracks.append(track)
            pos += 12 + size
        assert pos == len(data)
    assert sorted(tracks) == list(range(52))
    print(f"Verified {len(names)} files, {vertices:,} shaded vertices, 12 shader pairs, "
          f"{len(tracks)} tracks, 108 forms, 12 trials, base and full artwork.")

