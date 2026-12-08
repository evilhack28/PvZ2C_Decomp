"""Pull libSrc.so (arm64-v8a) out of the 3.5.7 APK into reference/libSrc.so.

    py -3 tools/setup.py extract [apk / .so, path or http(s) url]

With no argument it downloads the game APK from archive.org (~1.3 GB), unless
reference/libSrc.so is already the right file. Takes
the game APK or a libSrc.so. The 32-bit (armeabi-v7a) library is refused.
Verifies the SHA256 before writing.
"""

import hashlib
import os
import shutil
import sys
import tempfile
import urllib.request
import zipfile

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from lib.setup_configure import TARGET_SHA256  # noqa: E402

HERE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(HERE, 'reference', 'libSrc.so')
WANT = 'lib/arm64-v8a/libSrc.so'
# armeabi-v7a libSrc.so of the same APK.
ARM32_SHA256 = '23c4e2fb54f4d774838eeb3289fa46b70908ff07561525bccc209fd1a00dec26'
DEFAULT_URL = 'https://archive.org/download/pvz2c-all-tv-apk/pvz2c_TV_3.5.7_1612.apk'


def sha256_of(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest()


def download(url, tmpdir):
    path = os.path.join(tmpdir, 'download')
    print(f'downloading {url}')
    with urllib.request.urlopen(url) as r, open(path, 'wb') as f:
        total = int(r.headers.get('Content-Length') or 0)
        done = 0
        while True:
            chunk = r.read(1 << 20)
            if not chunk:
                break
            f.write(chunk)
            done += len(chunk)
            if total:
                print(f'\r  {done >> 20} / {total >> 20} MB', end='', flush=True)
    print()
    return path


def find_lib(apk_path, tmpdir):
    """Extract the arm64 libSrc.so to tmpdir; return its path, or None."""
    with zipfile.ZipFile(apk_path) as zf:
        if WANT not in zf.namelist():
            return None
        return zf.extract(WANT, tmpdir)


def main():
    if len(sys.argv) > 2:
        print(__doc__)
        return 2
    # a pasted path can carry quotes or a CR, which Windows rejects as "Invalid argument"
    src = sys.argv[1].strip().strip('\'"') if len(sys.argv) == 2 else DEFAULT_URL
    if src == DEFAULT_URL and os.path.isfile(OUT) and sha256_of(OUT) == TARGET_SHA256:
        print(f'{os.path.relpath(OUT, HERE)} already present (sha256 ok)')
        return 0
    tmpdir = tempfile.mkdtemp(prefix='pvz2c_extract_')
    try:
        path = download(src, tmpdir) if src.startswith(('http://', 'https://')) else src
        if not os.path.isfile(path):
            print(f'{src}: no such file')
            return 2
        if zipfile.is_zipfile(path):
            lib = find_lib(path, tmpdir)
            if not lib:
                print(f'{WANT} not found in {src}.\n'
                      f'  Run this with no argument to download the right APK.')
                return 1
        else:
            lib = path
        h = sha256_of(lib)
        if h == ARM32_SHA256:
            print('that is the 32-bit (armeabi-v7a) libSrc.so; the repo needs the arm64-v8a one.\n'
                  '  The APK has it at lib/arm64-v8a/libSrc.so.')
            return 1
        if h != TARGET_SHA256:
            print(f'sha256 {h} != expected {TARGET_SHA256} -- wrong build, not writing')
            return 1
        if os.path.isfile(OUT) and sha256_of(OUT) == h:
            print(f'{os.path.relpath(OUT, HERE)} is already this file (sha256 ok)')
            return 0
        os.makedirs(os.path.dirname(OUT), exist_ok=True)
        shutil.copyfile(lib, OUT)
        print(f'wrote {os.path.relpath(OUT, HERE)}  ({os.path.getsize(OUT)} bytes, sha256 ok)')
        return 0
    except OSError as e:
        print(f'{src}: {e.strerror or e} -- give the APK or libSrc.so path as C:/... with forward slashes')
        return 2
    finally:
        shutil.rmtree(tmpdir, ignore_errors=True)


if __name__ == '__main__':
    raise SystemExit(main())
