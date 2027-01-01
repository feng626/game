"""Read the public game like a fresh client. No cookies or account API access."""
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
from pathlib import Path
from subprocess import run
from time import monotonic, sleep
from urllib.parse import quote
import json

host = 'https://dongbei-liaoning.pages.dev'
dist = Path(__file__).resolve().parents[1] / 'dist'
files = json.loads((dist / 'pages-files.json').read_text())
items = {'/' if name == 'index.html' else '/' + name: val for name, val in files.items()
         if name not in ('_headers', '404.html')}

def verify(item):
    path, expected = item
    start = monotonic()
    for attempt in range(3):
        if attempt:
            sleep(attempt)
        res = run(['curl', '-q', '--silent', '--show-error', '--fail', '--compressed',
                   '--max-time', '70', '--connect-timeout', '10', host + quote(path)],
                   capture_output=True)
        if not res.returncode and sha256(res.stdout).hexdigest() == expected['sha256']:
            print(path, len(res.stdout), 'bytes verified', round(monotonic()-start, 2),
                  's', 'retry', attempt, flush=True)
            return len(res.stdout)
        reason = res.stderr.decode(errors="replace").strip()[:140] if res.returncode else 'content mismatch'
        print(path, reason, flush=True)
    return 0

started = monotonic()
with ThreadPoolExecutor(max_workers=4) as pool:
    checks = list(pool.map(verify, items.items()))
print(f'{sum(1 for x in checks if x)}/{len(checks)} files OK, {sum(checks)} bytes, {monotonic()-started:.1f}s')
if not all(checks):
    raise SystemExit(1)
