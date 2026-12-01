"""Pull libSrc.so (arm64-v8a) out of the 3.5.7 APK into reference/libSrc.so.

    py -3 tools/setup.py extract [apk / zip / .so, path or http(s) url]

With no argument it downloads the game APK from archive.org (~1.3 GB), unless
reference/libSrc.so is already the right file. Takes
a plain APK, the archive.org zip (game APK at files/dex_native_game.apk), or
a libSrc.so. Its app_ndk/libSrc.so is the 32-bit build and is refused.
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
# armeabi-v7a libSrc.so of the same APK (also app_ndk/libSrc.so in the archive.org zip).
ARM32_SHA256 = '23c4e2fb54f4d774838eeb3289fa46b70908ff07561525bccc209fd1a00dec26'
DEFAULT_URL = ('https://archive.org/download/com.popcap.pvz2cthdxy51/'
               'com.popcap.pvz2cthdxy51.zip/'
               'com.popcap.pvz2cthdxy51%2Ffiles%2Fdex_native_game.apk')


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


def find_lib(zip_path, tmpdir, depth=0):
    """Extract the arm64 libSrc.so to tmpdir; return its path, or None."""
    with zipfile.ZipFile(zip_path) as zf:
        names = zf.namelist()
        for name in names:
            if name.endswith(WANT):
                print(f'  found {name}')
                return zf.extract(name, os.path.join(tmpdir, f'out{depth}'))
        if depth:
            return None
        # The game APK first: the archive.org zip holds other, smaller APKs.
        apks = sorted((n for n in names if n.lower().endswith('.apk')),
                      key=lambda n: ('native_game' not in n, n))
        for name in apks:
            print(f'  looking inside {name}')
            inner = zf.extract(name, os.path.join(tmpdir, 'apk'))
            try:
                found = find_lib(inner, tmpdir, depth + 1)
            except zipfile.BadZipFile:
                found = None
            if found:
                return found
            os.unlink(inner)
    return None


def main():
    if len(sys.argv) > 2:
        print(__doc__)
        return 2
    src = sys.argv[1] if len(sys.argv) == 2 else DEFAULT_URL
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
                      f'  The archive.org zip has it inside files/dex_native_game.apk;'
                      f' run this with no argument to download that APK alone.')
                return 1
        else:
            lib = path
        h = sha256_of(lib)
        if h == ARM32_SHA256:
            print('that is the 32-bit (armeabi-v7a) libSrc.so; the repo needs the arm64-v8a one.\n'
                  '  In the archive.org zip it is inside files/dex_native_game.apk, not app_ndk/.')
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
    finally:
        shutil.rmtree(tmpdir, ignore_errors=True)


if __name__ == '__main__':
    raise SystemExit(main())
