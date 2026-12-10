"""Paths and build flags. Per-machine paths come from config_local.py
(written by configure.py) or the PVZ2C_NDK / PVZ2C_TARGET_LIB env vars.
Flag rationale: docs/guide/toolchain.md.
"""

import atexit
import glob
import os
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

# Name written into new .cpp headers: config_local AUTHOR, PVZ2C_AUTHOR, else git user.name.
try:
    from config_local import AUTHOR
except ImportError:
    AUTHOR = os.environ.get('PVZ2C_AUTHOR')
if not AUTHOR:
    import subprocess
    AUTHOR = subprocess.run(['git', '-C', HERE, 'config', 'user.name'], capture_output=True,
                            text=True).stdout.strip() or 'unknown'

_hosts = glob.glob(f'{NDK}/toolchains/aarch64-linux-android-4.9/prebuilt/*')
TOOLCHAIN = _hosts[0] if _hosts else (
    f'{NDK}/toolchains/aarch64-linux-android-4.9/prebuilt/windows-x86_64')
_exe = '.exe' if os.path.exists(f'{TOOLCHAIN}/bin/aarch64-linux-android-g++.exe') else ''
GXX = f'{TOOLCHAIN}/bin/aarch64-linux-android-g++{_exe}'
OBJDUMP = f'{TOOLCHAIN}/bin/aarch64-linux-android-objdump{_exe}'
SYSROOT = f'{NDK}/platforms/android-21/arch-arm64'
STL = f'{NDK}/sources/cxx-stl/gnu-libstdc++/4.9'

HEADERS = f'{HERE}/include'
SRC = f'{HERE}/src'
BUILD = f'{HERE}/build'

CXXFLAGS = [
    '-std=gnu++11', '-O2', '-funswitch-loops', '-fno-inline', '-fno-exceptions', '-fPIC',
    # The shipped lib addresses every TU-local static as adrp+:lo12:sym,
    # never through a shared anchor base: LostCityStage::renderForeground
    # uses three adrp/add pairs for three statics one block apart.
    '-fno-section-anchors',
    '-funwind-tables', '-fstack-protector-strong', '-fno-math-errno',
    '-DANDROID', '-DNDEBUG', '-DRELEASEFINAL', '-DOPTIMIZE_ANIM_DRAW',
    # the game ships with cheats compiled out: Board has no m_forceCannonLevelDone, no debug-draw overrides
    '-DWANTS_CHEATS_DISABLED',
    '-DPRIME_FOR_PVZ2', '-DWANTS_PRIMETEXT', '-DWIDGETS_USE_PRIMETEXT',
    '-DSUPPORT_WWISE', '-DWANTS_WWISE_ENABLED',
    '-D_USE_WIDE_STRING',
    '--sysroot', SYSROOT,
    '-isystem', f'{STL}/include',
    '-isystem', f'{STL}/libs/arm64-v8a/include',
    '-isystem', f'{SYSROOT}/usr/include',
    '-I', f'{HERE}/include',
    '-I', f'{HEADERS}',
    '-I', f'{HEADERS}/PvZ',
    '-I', f'{HEADERS}/SexyAppFramework',
]

# EA middleware, versioned in its own tree
EATECH = f'{HEADERS}/SexyAppFramework/EATech'
for _pkg in ('coreallocator/1.03.11', 'EABase/2.06.01', 'EAIO/2.17.03',
             'EAMGraphicsDriver/1.00.04', 'EAStdC/1.10.02', 'EASTL/1.17.00',
             'EAText/1.09.07', 'EAThread/1.22.05', 'EATrace/2.09.07',
             'PPMalloc/1.20.03'):
    CXXFLAGS += ['-I', f'{EATECH}/{_pkg}/include', '-I', f'{EATECH}/{_pkg}/include/Common']
CXXFLAGS += ['-I', f'{EATECH}/FontFusion/4.5a.06/core']

# headers include each other by bare filename, so every PvZ subdir is on -I
for _root, _dirs, _files in os.walk(f'{HEADERS}/PvZ'):
    if any(f.endswith('.h') for f in _files):
        CXXFLAGS += ['-I', _root.replace(os.sep, '/')]

# Extra flags per source folder (relative to the repo root). EA's middleware was built
# with its own float flags: EAIO MemoryStream::SetOption clamps compile to fmaxnm only
# under -ffinite-math-only, which regresses game code (SkyCityStage, PopAnim) tree-wide.
DIR_FLAGS = {
    'src/SexyAppFramework/EATech/': ['-ffinite-math-only'],
    'src/SexyAppFramework/Widgets/ButtonWidget.cpp': ['-ffast-math'],
    'src/SexyAppFramework/Widgets/DialogButton.cpp': ['-ffast-math'],
    'src/SexyAppFramework/Font/Font.cpp': ['-ffast-math'],
    'src/SexyAppFramework/Graphics/Color.cpp': ['-ffast-math'],
    'src/SexyAppFramework/Math/CurvedVal.cpp': ['-ffast-math'],
    'src/SexyAppFramework/Font/ImageFont.cpp': ['-ffast-math'],
    'src/SexyAppFramework/App/SexyAppBase.cpp': ['-ffast-math'],
    'src/SexyAppFramework/Graphics/MemoryImage.cpp': ['-ffast-math', '-ftree-vectorize', '-ffunction-sections'],
    'src/SexyAppFramework/Graphics/DeviceImage.cpp': ['-ffast-math'],
    'src/SexyAppFramework/PI/PIEffect/PIEffect.cpp': ['-ffast-math'],
    # libsupc++ (NDK prebuilt, its own build): inline helpers are inlined
    # (exception_ptr::__cxa_exception_type inlines __get_exception_header_from_obj)
    'src/ThirdParty/std/exception/': ['-finline', '-fno-stack-protector'],
    'src/ThirdParty/cxxabi/': ['-finline', '-fno-stack-protector', '-fexceptions', '-fno-unswitch-loops', '-I', f'{HEADERS}/libsupc++'],
    'src/ThirdParty/std/stdFunctions.cpp': ['-finline', '-fno-stack-protector', '-fexceptions'],
    'src/ThirdParty/gnu_cxx/gnu_cxxFunctions.cpp': ['-finline', '-fno-stack-protector', '-fexceptions'],
    'src/ThirdParty/eastl/': ['-fsection-anchors'],
    # C libraries (libpng 1.0.5, IJG libjpeg 6b) from the ImageLib tree, compiled as C (-x c)
    'src/ThirdParty/CLibraries/png/': ['-x', 'c', '-std=gnu99', '-ffast-math', '-I', f'{HEADERS}/libpng-1.0.5'],
    'src/ThirdParty/CLibraries/jpeg/': ['-x', 'c', '-std=gnu99', '-ffast-math', '-DNO_GETENV', '-I', f'{HEADERS}/SexyAppFramework/ImageLib/jpeg'],
    'src/ThirdParty/CLibraries/lua/': ['-x', 'c', '-std=gnu99', '-I', f'{HEADERS}/lua-5.1.4'],
    # tolua++ (cocos2d-x), lua-cjson 2.1.0
    'src/ThirdParty/CLibraries/tolua/': ['-x', 'c', '-std=gnu99', '-fsection-anchors', '-I', f'{HEADERS}/tolua', '-I', f'{HEADERS}/lua-5.1.4'],
    # Bitstream FontFusion 4.5a.06 (EATech copy), C files built against its ff_user.h options
    'src/ThirdParty/CLibraries/fontfusion/': ['-x', 'c', '-std=gnu99', '-I', f'{HEADERS}/SexyAppFramework/EATech/FontFusion/4.5a.06/core'],
    'src/ThirdParty/CLibraries/cjson/':['-x', 'c', '-std=gnu99', '-I', f'{HEADERS}/lua-cjson', '-I', f'{HEADERS}/lua-5.1.4'],
    # libgcc (GCC 4.9, NDK builds it -Os): -DIN_LIBGCC2 -fbuilding-libgcc -fno-stack-protector, C89 default
    'src/ThirdParty/CLibraries/libgcc/': ['-x', 'c', '-std=gnu89', '-finline', '-fno-stack-protector', '-DIN_LIBGCC2', '-fbuilding-libgcc', '-Os', '-I', f'{HEADERS}/libgcc-4.9'],
    # libgcc LIB2ADDEH (NDK libgcc.a producer string): -fexceptions, default section anchors
    'src/ThirdParty/CLibraries/libgcc/unwind-dw2.cpp': ['-fexceptions', '-fsection-anchors'],
    'src/ThirdParty/CLibraries/libgcc/unwind-dw2-fde-dip.cpp': ['-fexceptions', '-fsection-anchors'],
    # EAText EATextSquish.cpp (EA source verbatim): EAText's float flags
    'src/SexyAppFramework/EATech/EAText/1.09.07/include/EAText/internal/EATextSquish.cpp': ['-ffast-math'],
    # EAText Layout / LineLayout: JustifyGlyphs folds 0*x-0 and does not fuse; RTL `1 - a/b` becomes `a/-b + 1`
    'src/SexyAppFramework/EATech/Text/Layout/Layout.cpp': ['-ffast-math'],
    'src/SexyAppFramework/EATech/Text/LineLayout.cpp': ['-ffast-math'],    # EAStdC StdC: FtoaEnglish x3 OK only under -ffast-math (fabs hoisted, no fused multiply-add)
    'src/SexyAppFramework/EATech/EAStdC/StdC.cpp': ['-ffast-math'],
    # EAStdC ScanfLocal: ReadDouble8/16/32 362->433, 346->408, 370->429 with -fno-signed-zeros (-ffast-math same)
    'src/SexyAppFramework/EATech/EAStdC/ScanfLocal.cpp': ['-ffast-math'],
    # libsupc++ default dialect is gnu++98 (throw() specs call __cxa_call_unexpected)
    # libiberty cp-demangle.c, built into libsupc++ as C with -DIN_GLIBCPP_V3
    'src/ThirdParty/cxxabi/cp-demangle.cpp': ['-x', 'c', '-std=gnu89', '-DIN_GLIBCPP_V3', '-I', f'{HEADERS}/libiberty'],
    'src/ThirdParty/cxxabi/new_opv.cpp': ['-std=gnu++98'],
    'src/ThirdParty/cxxabi/eh_personality.cpp': ['-std=gnu++98'],
    'src/ThirdParty/cxxabi/eh_globals.cpp': ['-std=gnu++98'],
    # eh_alloc.cc: emergency pool statics are addressed off a section anchor
    'src/ThirdParty/cxxabi/eh_alloc.cpp': ['-std=gnu++98', '-fdata-sections', '-fsection-anchors'],
    # libsupc++ builds bad_array_length.cc as C++14 (the class is only declared there)
    'src/ThirdParty/std/exception/bad_array_length.cpp': ['-std=gnu++1y'],
}


def cxxflags(source):
    """CXXFLAGS plus the DIR_FLAGS of the folder that holds `source`."""
    rel = os.path.relpath(os.path.abspath(source), HERE).replace(os.sep, '/')
    extra = [f for d, fl in DIR_FLAGS.items() if rel.startswith(d) for f in fl]
    return CXXFLAGS + extra if extra else CXXFLAGS
