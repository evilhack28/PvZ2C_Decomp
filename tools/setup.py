"""Machine setup: setup.py configure|extract|scaffold [options] -- configure: find the NDK and libSrc.so, extract: pull libSrc.so from the APK, scaffold: regenerate Decomp/libSrc/ stubs + units.json (--target NAME: another library)."""

import os
import runpy
import sys

LIB = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'lib')
PARTS = {'configure': 'setup_configure.py', 'extract': 'setup_extract.py', 'scaffold': 'setup_scaffold.py'}


def main():
    if len(sys.argv) < 2 or sys.argv[1] not in PARTS:
        sys.exit(__doc__)
    path = os.path.join(LIB, PARTS[sys.argv.pop(1)])
    if not os.path.isfile(path):
        sys.exit(f'{os.path.basename(path)} is not part of the public repo')
    sys.argv[0] = path
    runpy.run_path(path, run_name='__main__')


if __name__ == '__main__':
    main()
