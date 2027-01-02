"""Paths and build flags. Per-machine paths come from config_local.py
(written by configure.py) or the PVZ2C_NDK / PVZ2C_TARGET_LIB env vars.
Flag rationale: docs/ea-build-config.md and docs/guide/toolchain.md.
"""

import atexit
import glob
import os
import re
import sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# piped output: no CR, no crash on a character the console codepage lacks, no colour codes
for _stream in (sys.stdout, sys.stderr):
    try:
        _stream.reconfigure(errors='replace', newline='\n')
    except (AttributeError, ValueError):
        pass


def _exit(status=None, _real=sys.exit):
    """sys.exit('message') prints to stdout, exit code 1: PowerShell 5.1 wraps any stderr line in NativeCommandError noise."""
    if isinstance(status, str):
        print(status, flush=True)
        status = 1
    _real(status)


sys.exit = _exit


@atexit.register
def _closed_pipe():
    """`tool | head` closes stdout early: drop the rest instead of printing an error at exit."""
    try:
        sys.stdout.flush()
    except (OSError, ValueError):
        try:
            os.dup2(os.open(os.devnull, os.O_WRONLY), sys.stdout.fileno())
        except (OSError, ValueError):
            pass


COLOR = sys.stdout.isatty() and not os.environ.get('NO_COLOR')


def colors(*codes):
    """ANSI escapes for a terminal, empty strings when piped."""
    return tuple(f'\033[{c}m' if COLOR else '' for c in codes)


# =============================================================================
#  The libraries of the decomp: Decomp/<name>/ rebuilds <name>.so
# =============================================================================

LIBS = ('libSrc', 'libxyTvControl64')


def _pick_lib(argv):
    """--target NAME, else the library folder an argument points into, else PVZ2C_LIB, else libSrc."""
    for i, a in enumerate(argv):
        if a == '--target' or a.startswith('--target='):
            name = a[9:] if '=' in a else ''.join(argv[i + 1:i + 2])
            del argv[i:i + (1 if '=' in a else 2)]
            if name not in LIBS:
                sys.exit(f'--target {name}: not one of ' + ', '.join(LIBS))
            return name
    for a in argv[1:]:
        m = re.search(r'(?:^|[\\/])Decomp[\\/](\w+)(?:[\\/]|$)', a)
        if m and m.group(1) in LIBS:
            return m.group(1)
        if a.endswith('.cpp') and not re.search(r'[\\/]', a):
            found = [n for n in LIBS[1:] if glob.glob(f'{HERE}/Decomp/{n}/**/{a}', recursive=True)]
            if found and glob.glob(f'{HERE}/Decomp/{LIBS[0]}/**/{a}', recursive=True):
                sys.exit(f'{a}: in {LIBS[0]} and {found[0]}, give the path')
            if found:
                return found[0]
    return os.environ.get('PVZ2C_LIB') or LIBS[0]


LIB = _pick_lib(sys.argv)
os.environ['PVZ2C_LIB'] = LIB     # the tools this one starts work on the same library
SRC_REL = f'Decomp/{LIB}'         # how units.json and report.json name the folder
REPORT = f'{HERE}/report.json'    # one report for every library

try:
    from config_local import NDK, TARGET_LIB
except ImportError:
    NDK = os.environ.get('PVZ2C_NDK')
    TARGET_LIB = os.environ.get('PVZ2C_TARGET_LIB')
    if not (NDK and TARGET_LIB):
        raise SystemExit('not configured -- run: py -3 tools/setup.py configure  (see INSTALL.md)')

# Optional Ghidra oracle (used by tools/ghidra.py, tools/gen.py reflect). Set in
# config_local.py or the PVZ2C_GHIDRA_* env vars; tools that need it say so.
try:
    from config_local import GHIDRA_HEADLESS, GHIDRA_PROJECT_DIR, GHIDRA_PROJECT, \
        GHIDRA_PROGRAM, GHIDRA_SCRIPTS, GHIDRA_ADDR_BIAS
except ImportError:
    GHIDRA_HEADLESS = os.environ.get('PVZ2C_GHIDRA_HEADLESS')
    GHIDRA_PROJECT_DIR = os.environ.get('PVZ2C_GHIDRA_PROJECT_DIR')
    GHIDRA_PROJECT = os.environ.get('PVZ2C_GHIDRA_PROJECT')
    GHIDRA_PROGRAM = os.environ.get('PVZ2C_GHIDRA_PROGRAM', 'libSrc.so')
    GHIDRA_SCRIPTS = os.environ.get('PVZ2C_GHIDRA_SCRIPTS')
    # Ghidra loads the .so at a nonzero base: ghidra_addr = ref_addr + BIAS.
    GHIDRA_ADDR_BIAS = int(os.environ.get('PVZ2C_GHIDRA_ADDR_BIAS', '0x100000'), 0)

# Optional IDA 9.x oracle instead of Ghidra: IDA_DB (.i64), IDA_PYTHON (python with idapro), IDA_ADDR_BIAS.
try:
    from config_local import IDA_DB
except ImportError:
    IDA_DB = os.environ.get('PVZ2C_IDA_DB')
try:
    from config_local import IDA_PYTHON
except ImportError:
    IDA_PYTHON = os.environ.get('PVZ2C_IDA_PYTHON')
if IDA_DB and not GHIDRA_HEADLESS:
    try:
        from config_local import IDA_ADDR_BIAS as GHIDRA_ADDR_BIAS
    except ImportError:
        GHIDRA_ADDR_BIAS = int(os.environ.get('PVZ2C_IDA_ADDR_BIAS', '0'), 0)

if LIB != LIBS[0]:
    TARGET_LIB, GHIDRA_PROGRAM, IDA_DB = f'{HERE}/reference/{LIB}.so', f'{LIB}.so', None
    if not os.path.exists(TARGET_LIB):
        raise SystemExit(f'reference/{LIB}.so not found (see INSTALL.md)')

# Name written into new .cpp headers: config_local AUTHOR, PVZ2C_AUTHOR, else git user.name.
try:
    from config_local import AUTHOR
except ImportError:
    AUTHOR = os.environ.get('PVZ2C_AUTHOR')
if not AUTHOR:
    import subprocess
    AUTHOR = subprocess.run(['git', '-C', HERE, 'config', 'user.name'], capture_output=True,
                            text=True).stdout.strip() or 'unknown'


# =============================================================================
#  Toolchain: Android NDK r10e, GCC 4.9 for arm64 (the compiler EA used)
# =============================================================================

_hosts = glob.glob(f'{NDK}/toolchains/aarch64-linux-android-4.9/prebuilt/*')
TOOLCHAIN = _hosts[0] if _hosts else (
    f'{NDK}/toolchains/aarch64-linux-android-4.9/prebuilt/windows-x86_64')
_exe = '.exe' if os.path.exists(f'{TOOLCHAIN}/bin/aarch64-linux-android-g++.exe') else ''
GXX = f'{TOOLCHAIN}/bin/aarch64-linux-android-g++{_exe}'
OBJDUMP = f'{TOOLCHAIN}/bin/aarch64-linux-android-objdump{_exe}'
SYSROOT = f'{NDK}/platforms/android-21/arch-arm64'
STL = f'{NDK}/sources/cxx-stl/gnu-libstdc++/4.9'

HEADERS = f'{HERE}/include'
SRC = f'{HERE}/{SRC_REL}'
BUILD = f'{HERE}/build' if LIB == LIBS[0] else f'{HERE}/build/{LIB}'
UNITS = f'{HERE}/units.json' if LIB == LIBS[0] else f'{HERE}/units.{LIB}.json'


# =============================================================================
#  Compiler flags: exactly how libSrc.so was built
# =============================================================================

# NDK r10e defaults (arm64 release)
NDK_FLAGS = [
    '-fpic', '-ffunction-sections', '-funwind-tables', '-fstack-protector-strong',
    '-O2', '-DNDEBUG', '-fomit-frame-pointer', '-fstrict-aliasing',
    '-funswitch-loops', '-finline-limit=300',
    '-DANDROID',
]

# EA's Android.mk, word for word (minus -flto)
EA_FLAGS = [
    '-DANDROID', '-D__STDC_CONSTANT_MACROS', '-D__STDC_LIMIT_MACROS',
    '-DWANTS_RENDER_TARGET_ALPHA_DISABLED', '-ffast-math', '-DOPTIMIZE_ANIM_DRAW',
    '-DNDEBUG', '-DRELEASEFINAL', '-DRELEASE_FINAL', '-DWANTS_CHEATS_DISABLED',
    '-O2', '-fPIC', '-fno-inline', '-fno-omit-frame-pointer', '-fmove-loop-invariants',
    '-freg-struct-return', '-fno-rtti', '-fno-exceptions',
    '-DWANTS_USE_HIGH_RESOURCE', '-DLUA_COMPILE', '-D_USE_WIDE_STRING=1',
    '-DGL_GLEXT_PROTOTYPES', '-D_STLP_HAS_WCHAR_T', '-ffunction-sections', '-fdata-sections',
    '-std=gnu++11', '-Wno-invalid-offsetof', '-DWANTS_PRIMETEXT', '-DWIDGETS_USE_PRIMETEXT',
    '-DPRIME_FOR_PVZ2', '-DWANTS_WWISE_ENABLED',
]

# include paths
INCLUDES = [
    '--sysroot', SYSROOT,
    '-isystem', f'{STL}/include',
    '-isystem', f'{STL}/libs/arm64-v8a/include',
    '-isystem', f'{SYSROOT}/usr/include',
    '-I', HEADERS,
    '-I', f'{HEADERS}/ThirdParty',
    '-I', f'{HEADERS}/ThirdParty/Wwise',
    '-I', f'{HEADERS}/ThirdParty/GCC',
    '-I', f'{HEADERS}/PvZ',
    '-I', f'{HEADERS}/SexyAppFramework',
]
EATECH = f'{HEADERS}/SexyAppFramework/EATech'
for _pkg in ('coreallocator/1.03.11', 'EABase/2.06.01', 'EAIO/2.17.03',
             'EAMGraphicsDriver/1.00.04', 'EAStdC/1.10.02', 'EASTL/1.17.00',
             'EAText/1.09.07', 'EAThread/1.22.05', 'EATrace/2.09.07',
             'PPMalloc/1.20.03'):
    INCLUDES += ['-I', f'{EATECH}/{_pkg}/include', '-I', f'{EATECH}/{_pkg}/include/Common']
INCLUDES += ['-I', f'{EATECH}/FontFusion/4.5a.06/core']
for _root, _dirs, _files in os.walk(f'{HEADERS}/PvZ'):
    if any(f.endswith('.h') for f in _files):
        INCLUDES += ['-I', _root.replace(os.sep, '/')]

CXXFLAGS = NDK_FLAGS + EA_FLAGS + INCLUDES


# =============================================================================
#  Libraries EA did not build, each with its own flags
# =============================================================================

AS_C = ['-x', 'c', '-std=gnu99']
LIBSUPCXX = ['-frtti', '-finline', '-fno-stack-protector']

LIBRARY_FLAGS = {
    # libsupc++
    'Decomp/libSrc/ThirdParty/std/exception/': LIBSUPCXX,
    'Decomp/libSrc/ThirdParty/cxxabi/': LIBSUPCXX + ['-fexceptions', '-fno-unswitch-loops', '-I', f'{HEADERS}/ThirdParty/GCC/libsupc++'],
    'Decomp/libSrc/ThirdParty/std/stdFunctions.cpp': LIBSUPCXX + ['-fexceptions'],
    'Decomp/libSrc/ThirdParty/gnu_cxx/gnu_cxxFunctions.cpp': LIBSUPCXX + ['-fexceptions'],
    'Decomp/libSrc/ThirdParty/cxxabi/new_opv.cpp': ['-std=gnu++98'],
    'Decomp/libSrc/ThirdParty/cxxabi/eh_personality.cpp': ['-std=gnu++98'],
    'Decomp/libSrc/ThirdParty/cxxabi/eh_globals.cpp': ['-std=gnu++98'],
    'Decomp/libSrc/ThirdParty/cxxabi/eh_alloc.cpp': ['-std=gnu++98', '-fdata-sections', '-fsection-anchors'],
    'Decomp/libSrc/ThirdParty/std/exception/bad_array_length.cpp': ['-std=gnu++1y'],
    'Decomp/libSrc/ThirdParty/cxxabi/cp-demangle.cpp': ['-x', 'c', '-std=gnu89', '-DIN_GLIBCPP_V3', '-I', f'{HEADERS}/ThirdParty/GCC/libiberty'],

    # libgcc
    'Decomp/libSrc/ThirdParty/CLibraries/libgcc/': ['-x', 'c', '-std=gnu89', '-finline', '-fno-stack-protector',
                                          '-DIN_LIBGCC2', '-fbuilding-libgcc', '-Os', '-fno-data-sections', '-I', f'{HEADERS}/ThirdParty/GCC/libgcc-4.9'],
    'Decomp/libSrc/ThirdParty/CLibraries/libgcc/unwind-dw2.cpp': ['-fexceptions', '-fsection-anchors'],
    'Decomp/libSrc/ThirdParty/CLibraries/libgcc/unwind-dw2-fde-dip.cpp': ['-fexceptions', '-fsection-anchors'],

    # EASTL
    'Decomp/libSrc/ThirdParty/eastl/': ['-fsection-anchors'],

    # C libraries
    'Decomp/libSrc/ThirdParty/CLibraries/png/': AS_C + ['-I', f'{HEADERS}/ThirdParty/libpng-1.0.5'],
    'Decomp/libSrc/ThirdParty/CLibraries/jpeg/': AS_C + ['-DNO_GETENV', '-I', f'{HEADERS}/SexyAppFramework/ImageLib/jpeg'],
    'Decomp/libSrc/ThirdParty/CLibraries/lua/': AS_C + ['-I', f'{HEADERS}/ThirdParty/Lua/lua-5.1.4'],
    'Decomp/libSrc/ThirdParty/CLibraries/tolua/': AS_C + ['-fsection-anchors', '-I', f'{HEADERS}/ThirdParty/Lua/tolua', '-I', f'{HEADERS}/ThirdParty/Lua/lua-5.1.4'],
    'Decomp/libSrc/ThirdParty/CLibraries/cjson/': AS_C + ['-I', f'{HEADERS}/ThirdParty/Lua/lua-cjson', '-I', f'{HEADERS}/ThirdParty/Lua/lua-5.1.4'],
    'Decomp/libSrc/ThirdParty/CLibraries/fontfusion/': AS_C + ['-I', f'{EATECH}/FontFusion/4.5a.06/core'],
}

LINK_FLAGS = []       # a lib that sets these is compared after a link, see fastcc._grouped

if LIB == 'libxyTvControl64':
    # the game's flags; no stack protector in the code that works on the game, on in the JNI, log and cJSON code
    STATIC_LIB = ['-finline', '-fomit-frame-pointer', '-fno-lto', '-fno-fast-math', '-fno-data-sections', '-fsection-anchors']
    LIBRARY_FLAGS = {
        'Decomp/libxyTvControl64/xyGameTvControl/': ['-fno-stack-protector', '-fno-fast-math', '-fsigned-char', '-fno-data-sections', '-fsection-anchors'],
        'Decomp/libxyTvControl64/xyGameTvControl/ActivityThread.cpp': STATIC_LIB + ['-std=c++11', '-fsigned-char', '-fstack-protector-strong'],
        'Decomp/libxyTvControl64/xyGameTvControl/YTS.cpp': STATIC_LIB + ['-std=c++11', '-fsigned-char', '-fstack-protector-strong'],
        # static libraries built apart, with the NDK defaults and no LTO
        'Decomp/libxyTvControl64/ThirdParty/': STATIC_LIB,
        'Decomp/libxyTvControl64/ThirdParty/cJSON/': AS_C,
        'Decomp/libxyTvControl64/ThirdParty/JniHelpers/': ['-std=c++11', '-fsigned-char'],
    }
    # the original was link-time optimized: the -flto files of a folder are linked together the same way, then compared
    CXXFLAGS = CXXFLAGS + ['-flto']
    LINK_FLAGS = ['-shared', '-nostdlib', '-Wl,-Bsymbolic', '-Wl,-z,now', '-Wl,-z,notext', '-Wl,--unresolved-symbols=ignore-all',
                  '-Wl,--defsym=__dso_handle=0', f'{HERE}/reference/libSrc.so']


def library_flags(source):
    """Extra flags for `source` if it belongs to a library."""
    rel = os.path.relpath(os.path.abspath(source), HERE).replace(os.sep, '/')
    return [f for key, flags in LIBRARY_FLAGS.items() if rel.startswith(key) for f in flags]


def cxxflags(source):
    """Every flag used to compile `source`."""
    return CXXFLAGS + library_flags(source)


if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit('usage: python tools/config.py <file.cpp>')
    src = sys.argv[1]
    print('NDK defaults :', ' '.join(NDK_FLAGS))
    print('EA Android.mk:', ' '.join(EA_FLAGS))
    print('library      :', ' '.join(library_flags(src)) or '(none, game code)')
    print()
    print(' '.join([GXX, *cxxflags(src), '-c', src, '-o', 'out.o']))
