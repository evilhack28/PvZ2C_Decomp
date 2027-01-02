"""Compile a .cpp only when it or a header it includes changed; optionally through a per-file precompiled header."""

import glob
import hashlib
import json
import os
import random
import re
import shutil
import struct
import subprocess
import sys
import threading
import time

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

import config
from lib.pvzelf import Elf


def _flag_stamp():
    """A file whose mtime moves only when the compiler or its flags change, so another edit to config.py keeps every object."""
    path = os.path.join(config.BUILD, 'flags.stamp')
    want = hashlib.sha256(repr((config.GXX, config.CXXFLAGS, config.LIBRARY_FLAGS)).encode()).hexdigest()
    try:
        if open(path).read() == want:
            return path
        born = None
    except OSError:
        # first use: as old as the config files, which is what objects were compared with before
        born = max(os.path.getmtime(f) for f in (os.path.join(config.HERE, 'tools', n) for n in ('config.py', 'config_local.py'))
                   if os.path.exists(f))
    os.makedirs(config.BUILD, exist_ok=True)
    tmp = f'{path}.{os.getpid()}'
    open(tmp, 'w').write(want)
    if born:
        os.utime(tmp, (born, born))
    os.replace(tmp, path)
    return path


_FLAG_FILES = [_flag_stamp(), config.GXX]
PCH_DIR = os.path.join(config.BUILD, 'pch')
PCH_KEEP = 8

# NDK r10e's Windows cc1plus caps a PCH at 128 MB (host-mingw32.c pch_VA_max_size); ours are ~500 MB.
# A copy with those three immediates raised to 1 GB lives in build/pchcc; the NDK is never touched.
_CC1_SHA256 = '552daca2e6647cfb7ced0dc6872b8c9cf86fe1580c5230ebbfdf79e4102cb5f5'
_CC1_PATCHES = [(0x33f48b, '4881fa00000008'), (0x33f4a2, 'ba00000008'), (0x33f5b9, '4881fa00000008')]


def _group(source):
    """The files the game linked into one LTO unit with source, in link order (by name); [] for a file compared on its own."""
    if not config.LINK_FLAGS:
        return []
    source = os.path.abspath(source)
    flags = config.cxxflags(source)
    inside = os.path.normcase(source).startswith(os.path.normcase(os.path.abspath(config.SRC)) + os.sep)
    if not inside or [f for f in flags if f in ('-flto', '-fno-lto')][-1:] != ['-flto']:
        return []
    files = sorted(glob.glob(os.path.join(glob.escape(os.path.dirname(source)), '*.cpp')))
    return [f for f in files if config.cxxflags(f) == flags]


def object_path(source, ext=None):
    """The one .o per source that wd.py, progress.py and make check all share."""
    rel = 'src/' + os.path.relpath(os.path.abspath(source), config.SRC)
    ext = ext or ('.unit.o' if _group(source) else '.o')
    return os.path.join(config.BUILD, rel.replace(os.sep, '__').replace('/', '__').replace('.cpp', ext))


def _deps(dep):
    try:
        text = open(dep, encoding='utf-8', errors='replace').read()
    except OSError:
        return None
    body = text.replace('\\\n', ' ').split(':', 1)
    if len(body) != 2:
        return None
    return [p.replace('\\ ', ' ') for p in re.split(r'(?<!\\)\s+', body[1].strip()) if p]


_sha_memo = {}


def _sha(path):
    st = os.stat(path)
    key = (path, st.st_mtime_ns, st.st_size)
    if key not in _sha_memo:
        _sha_memo[key] = hashlib.sha1(open(path, 'rb').read()).hexdigest()
    return _sha_memo[key]


def _digest(files):
    """One hash over the content of every file, in order."""
    return hashlib.sha1(' '.join(_sha(f) for f in files).encode()).hexdigest()


def _stamp(target, files, since=None):
    """Record what `target` was built from in target + '.sum'; skipped if an input changed after `since`."""
    try:
        if since is None or all(os.path.getmtime(f) <= since for f in files):
            tmp = f'{target}.sum.{os.getpid()}_{threading.get_ident()}'
            open(tmp, 'w').write(_digest(files))
            os.replace(tmp, target + '.sum')
    except OSError:
        pass


def _fresh(target, dep, extra=()):
    """Inputs older than target, or newer with the content target was built from (edit-and-revert, a sync rewriting files)."""
    if not (os.path.exists(target) and os.path.exists(dep)):
        return False
    files = _deps(dep)
    if not files:
        return False
    files, stamp = [*files, *extra], target + '.sum'
    try:
        t = os.path.getmtime(target)
        if any(os.path.getmtime(f) > t for f in _FLAG_FILES if os.path.exists(f)):
            return False
        # a stamp older than the target is from an earlier build of it
        seen = os.path.getmtime(stamp) if os.path.exists(stamp) else 0
        if all(os.path.getmtime(f) <= max(t, seen) for f in files):
            if seen < t:
                _stamp(target, files)
            return True
        if seen >= t and open(stamp).read() == _digest(files):
            os.utime(stamp)
            return True
        return False
    except OSError:
        return False


def up_to_date(source, obj):
    dep, files = obj[:-2] + '.d', _group(source)
    if not files and os.path.exists(obj) and not os.path.exists(dep):
        # an object from before depfiles: a preprocess-only pass (~0.3s) recovers its inputs
        subprocess.run([config.GXX, *config.cxxflags(source), '-MM', '-MT', 'o', '-MF', dep, source], capture_output=True)
    return _fresh(obj, dep, files or [source])


def _compilers(psutil):
    """Memory held by running compilers, in bytes."""
    held = 0
    for p in psutil.process_iter(['name']):
        if (p.info['name'] or '').startswith('cc1plus'):
            try:
                held += p.memory_info().rss
            except psutil.Error:
                pass
    return held


def _room():
    """Wait while free memory is short and other compiles hold enough to free it: a Board-level compile peaks at 1.3 GB and several tools compile in parallel."""
    try:
        import psutil
    except ImportError:
        return
    need = int(os.environ.get('PVZ2C_MIN_FREE_MB', '4096')) << 20
    end = time.time() + 300
    while time.time() < end:
        free = psutil.virtual_memory().available
        # memory other programs hold does not come back by waiting
        if free >= need or free >= (1024 << 20) and _compilers(psutil) < (1024 << 20):
            return
        time.sleep(1 + 2 * random.random())


def _try_lock(fd):
    if os.name == 'nt':
        import msvcrt
        msvcrt.locking(fd, msvcrt.LK_NBLCK, 1)
    else:
        import fcntl
        fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)


def run(cmd, **kw):
    """subprocess.run of a compiler inside one of the machine-wide slots every tool shares (a locked file, freed by the OS if the holder dies)."""
    total = int(os.environ.get('PVZ2C_SLOTS', '0')) or min(16, os.cpu_count() or 4)
    # night queues and the warm-up leave a quarter for the tool someone is waiting on
    usable = total - total // 4 if os.environ.get('PVZ2C_BACKGROUND') else total
    where = os.path.join(config.BUILD, 'slots')
    os.makedirs(where, exist_ok=True)
    held, end = None, time.time() + 600
    while held is None and time.time() < end:
        for k in random.sample(range(usable), usable):
            fd = os.open(os.path.join(where, str(k)), os.O_CREAT | os.O_RDWR)
            try:
                _try_lock(fd)
                held = fd
                break
            except OSError:
                os.close(fd)
        else:
            time.sleep(0.1 + 0.2 * random.random())
    try:
        _room()
        try:
            return subprocess.run(cmd, **kw)
        except FileNotFoundError:
            sys.exit(f'compiler not found: {cmd[0]}\n  set the NDK path in tools/config_local.py (python tools/setup.py) or PVZ2C_NDK')
    finally:
        if held is not None:
            os.close(held)


def _fail(obj, dep, err):
    for f in (obj, dep, obj + '.sum'):
        if os.path.exists(f):
            os.remove(f)
    return None, err


def _link(source, objs, out):
    """Link LTO objects with the flags of source, unnamed statics as in the shipped file. -> error text or None."""
    r = run([config.GXX, *config.cxxflags(source), '-x', 'none', *objs, *config.LINK_FLAGS, '-o', out],
            capture_output=True, text=True, encoding='utf-8', errors='replace')
    if r.returncode != 0:
        return r.stderr or 'link failed'
    # local data loses its name (the shipped file has none); functions keep theirs, so calls are still checked
    gone = {n for n, _v, _s, shndx, typ, bind in Elf(out).symbols_full() if shndx and typ == 1 and bind == 0}
    if gone:
        names = out + '.names'
        open(names, 'w', encoding='utf-8', newline='\n').write('\n'.join(sorted(gone)) + '\n')
        r = run([config.OBJDUMP.replace('objdump', 'objcopy'), f'--strip-symbols={names}', out],
                capture_output=True, text=True, encoding='utf-8', errors='replace')
        os.remove(names)
        if r.returncode != 0:
            return r.stderr or 'strip failed'
    return None


def _linked(source, done):
    """For a lib built with LTO: replace the fresh object by its linked form."""
    obj, err = done
    if not (obj and config.LINK_FLAGS):
        return done
    tmp = obj + '.so'
    try:
        failed = _link(source, [obj], tmp)
        if failed:
            return _fail(obj, obj[:-2] + '.d', failed)
        stamped = os.path.exists(obj + '.sum')
        os.replace(tmp, obj)
        if stamped:
            os.utime(obj + '.sum')
        return obj, err
    finally:
        if os.path.exists(tmp):
            os.remove(tmp)


def _defines(obj):
    """Public symbols an LTO object defines, from its .gnu.lto_.symtab (name, comdat, kind, visibility, size, slot)."""
    elf, out = Elf(obj), set()
    for name in elf.sections:
        if name.startswith('.gnu.lto_.symtab'):
            data, at = elf.section_bytes(name), 0
            while at < len(data):
                end = data.index(b'\0', at)
                kind = data.index(b'\0', end + 1) + 1
                if data[kind] in (0, 1):        # a definition, strong or weak
                    out.add(data[at:end].decode())
                at = kind + 14
    return out


def _own_view(linked, objs, own, out):
    """Write `linked` to out with size 0 on the functions of other files: still named for call checks, scored in their own file."""
    mine = _defines(own)
    others = set().union(*(_defines(o) for o in objs)) - mine
    elf = Elf(linked)
    data = bytearray(elf.data)
    sec, names = elf._symtab()
    for at in range(sec[3], sec[3] + sec[4], 24):
        name, info = struct.unpack_from('<IB', data, at)
        # a clone (foo.isra.0) goes with its function
        if info & 0xF == 2 and names[name:names.index(b'\0', name)].decode().split('.')[0] in others:
            struct.pack_into('<Q', data, at + 16, 0)
    open(out, 'wb').write(data)


def _member(source, pch, force=False):
    """(LTO object of source before any link, stderr), compiled only when its inputs changed."""
    obj = object_path(source, '.lto.o')
    return _cached(source, obj, force, lambda: _raw(source, obj, pch), [source])


def _whole(files, objs):
    """(the linked unit of these up-to-date objects, error), one link shared by every file that asks for it."""
    # a .sum older than its object is from an earlier build of it
    known = lambda o: os.path.exists(o + '.sum') and os.path.getmtime(o + '.sum') >= os.path.getmtime(o)
    sums = [open(o + '.sum').read() if known(o) else os.stat(o).st_mtime_ns for o in objs]
    key = hashlib.sha1(repr((config.GXX, config.cxxflags(files[0]), config.LINK_FLAGS, files, sums)).encode()).hexdigest()[:16]
    where = os.path.join(config.BUILD, 'unit')
    out = os.path.join(where, key + '.so')
    if os.path.exists(out):
        os.utime(out)       # the four used last are kept
        return out, None
    os.makedirs(where, exist_ok=True)
    _lock(out)
    try:
        if os.path.exists(out):
            return out, None
        tmp = f'{out}.{os.getpid()}'
        failed = _link(files[0], objs, tmp)
        if failed:
            return None, failed
        os.replace(tmp, out)
        for old in sorted(glob.glob(os.path.join(where, '*.so')), key=os.path.getmtime)[:-4]:
            try:
                os.remove(old)
            except OSError:
                pass    # in use by another tool
        return out, None
    finally:
        try:
            os.remove(out + '.lock')
        except OSError:
            pass


def _grouped(source, files, obj, pch, force=False, text=None):
    """obj = source's view of the whole linked unit; with `text`, that text takes the place of source in it."""
    began = time.time()
    objs, notes = [], ''
    # its own file first: several workers then compile different files instead of waiting on the same one
    for f in sorted(files, key=lambda f: f != source):
        if f == source and text is not None:
            continue
        o, err = _member(f, pch, force and f == source)
        if o is None:
            why = '' if f == source else f'{os.path.basename(source)} is linked with {os.path.basename(f)}, which does not compile:\n'
            return _fail(obj, obj[:-2] + '.d', why + err)
        notes = err if f == source else notes
    objs = [object_path(f, '.lto.o') if f != source or text is None else obj for f in files]
    tmp = f'{obj}.{os.getpid()}_{threading.get_ident()}.so'
    try:
        if text is None:
            linked, failed = _whole(files, objs)
        else:
            linked, failed = tmp, _link(source, objs, tmp)
        if failed:
            return _fail(obj, obj[:-2] + '.d', failed)
        _own_view(linked, objs, objs[files.index(source)], tmp + '.view')
        os.replace(tmp + '.view', obj)
    finally:
        for f in (tmp, tmp + '.view'):
            if os.path.exists(f):
                os.remove(f)
    if text is None:
        inputs = list(dict.fromkeys([*files, *(d for o in objs for d in _deps(o[:-2] + '.d') or [])]))
        open(obj[:-2] + '.d', 'w', encoding='utf-8').write('o: ' + ' \\\n '.join(f.replace(' ', '\\ ') for f in inputs) + '\n')
        _stamp(obj, inputs, began)
    return obj, notes


def _plain(source, obj):
    done = _with_tier(source, obj)
    if done is not None:
        return done
    dep = obj[:-2] + '.d'
    began = time.time()
    r = run([config.GXX, *config.cxxflags(source), '-MMD', '-MT', 'o', '-MF', dep, '-c', source, '-o', obj],
                       capture_output=True, text=True, encoding='utf-8', errors='replace')
    if r.returncode != 0:
        return _fail(obj, dep, r.stderr)
    _stamp(obj, [*(_deps(dep) or []), source], began)
    return obj, r.stderr


def _pch_compiler():
    """-B directory holding the patched cc1plus, or None when this NDK is not the one the patch fits."""
    out = os.path.join(config.BUILD, 'pchcc')
    exe = os.path.join(out, 'cc1plus.exe')
    if os.path.exists(exe):
        return out.replace(os.sep, '/') + '/'
    src = glob.glob(os.path.join(config.TOOLCHAIN, 'libexec', 'gcc', '*', '*', 'cc1plus.exe'))
    if not src:
        return None
    data = bytearray(open(src[0], 'rb').read())
    if hashlib.sha256(data).hexdigest() != _CC1_SHA256:
        return None
    for off, old in _CC1_PATCHES:
        old = bytes.fromhex(old)
        if data[off:off + len(old)] != old:
            return None
        data[off + len(old) - 4:off + len(old)] = (0x40000000).to_bytes(4, 'little')
    os.makedirs(out, exist_ok=True)
    open(exe, 'wb').write(data)
    return out.replace(os.sep, '/') + '/'


def split_prefix(lines):
    """Index after the last top-level #include of the leading preprocessor block (0 if none)."""
    last, depth, in_block = 0, 0, False
    for i, ln in enumerate(lines):
        s = ln.strip()
        if in_block:
            in_block = '*/' not in s
            continue
        if not s or s.startswith('//'):
            continue
        if s.startswith('/*'):
            in_block = '*/' not in s
            continue
        if not s.startswith('#'):
            break
        d = re.match(r'#\s*(\w+)', s)
        d = d.group(1) if d else ''
        if d in ('if', 'ifdef', 'ifndef'):
            depth += 1
        elif d == 'endif':
            depth -= 1
        elif d == 'include' and depth == 0:
            last = i + 1
    return last if depth == 0 else 0


def _prune():
    """Keep the PCH_KEEP newest precompiled headers plus any used in the last 10 minutes."""
    dirs = sorted((d for d in glob.glob(os.path.join(PCH_DIR, '*')) if os.path.isdir(d)),
                  key=os.path.getmtime, reverse=True)
    for d in dirs[PCH_KEEP:]:
        if time.time() - os.path.getmtime(d) > 600:
            shutil.rmtree(d, ignore_errors=True)


_gch_lock = threading.Lock()


def _gch_for(source, prefix, bdir):
    """Path of an up-to-date .gch of `prefix` for `source`, building it if needed; None if it cannot be built."""
    # keyed by prefix too: another process rebuilding a different prefix must not replace a .gch in use
    work = os.path.join(PCH_DIR, hashlib.md5((source + '\0' + prefix).encode()).hexdigest()[:10])
    hdr = os.path.join(work, 'prefix.h')
    gch, hdep = hdr + '.gch', hdr + '.d'
    with _gch_lock:
        os.makedirs(work, exist_ok=True)
        os.utime(work)
        old = open(hdr, encoding='utf-8').read() if os.path.exists(hdr) else None
        if old == prefix and _fresh(gch, hdep):
            return hdr
        open(hdr, 'w', encoding='utf-8', newline='').write(prefix)
        tmp = f'{gch}.{os.getpid()}'
        began = time.time()
        r = run([config.GXX, *config.cxxflags(source), '-B', bdir, '-iquote', os.path.dirname(source),
                            '-x', 'c++-header', hdr, '-o', tmp, '-MMD', '-MT', 'o', '-MF', hdep],
                           capture_output=True, text=True, encoding='utf-8', errors='replace')
        if r.returncode != 0:
            _fail(tmp, hdep, '')
            return None
        os.replace(tmp, gch)
        _stamp(gch, _deps(hdep) or [], began)
        _prune()
        return hdr


def _with_pch(source, text, obj):
    """Compile `text` as if it were `source`, its leading #include block read from a .gch. None = could not."""
    bdir = _pch_compiler()
    if bdir is None:
        return None
    lines = text.replace('\r\n', '\n').split('\n')
    n = split_prefix(lines)
    if n == 0:
        return None
    hdr = _gch_for(source, '\n'.join(lines[:n]) + '\n', bdir)
    if hdr is None:
        return None
    # same basename as the source, so _GLOBAL__sub_I_<file> keeps its name
    jobdir = os.path.join(os.path.dirname(hdr), f'j{os.getpid()}_{threading.get_ident()}')
    os.makedirs(jobdir, exist_ok=True)
    body = os.path.join(jobdir, os.path.basename(source))
    open(body, 'w', encoding='utf-8', newline='').write(
        f'#include "{hdr.replace(os.sep, "/")}"\n#line {n + 1} "{source.replace(os.sep, "/")}"\n' + '\n'.join(lines[n:]))
    dep, bdep = obj[:-2] + '.d', os.path.join(jobdir, 'body.d')
    began = time.time()
    r = run([config.GXX, *config.cxxflags(source), '-B', bdir, '-iquote', os.path.dirname(source),
                        '-MMD', '-MT', 'o', '-MF', bdep, '-c', body, '-o', obj], capture_output=True, text=True, encoding='utf-8', errors='replace')
    if r.returncode != 0:
        if 'error' not in r.stderr:
            return None             # cc1plus could not map the .gch; a plain compile still can
        return _fail(obj, dep, r.stderr)
    skip = {os.path.normcase(os.path.abspath(f)) for f in (hdr, hdr + '.gch', body)}
    files = [source] + [f for f in (_deps(hdr + '.d') or []) + (_deps(bdep) or [])
                        if os.path.normcase(os.path.abspath(f)) not in skip]
    open(dep, 'w', encoding='utf-8').write('o: ' + ' \\\n '.join(f.replace(' ', '\\ ') for f in files) + '\n')
    if os.path.exists(source) and open(source, encoding='utf-8', errors='replace').read() == text:
        _stamp(obj, [*files, source], began)
    return obj, r.stderr


# Shared precompiled headers for the heavy header sets: a unit that already includes every header of a
# tier is compiled with that tier's .gch read first (-include). ~90% of a compile is these headers'
# template instantiation (Board.h 20 s, LawnApp.h 9 s, Zombie.h 3 s). Only the order those headers are
# read in changes: progress.py rows were identical on every unit checked (2026-12-08); file-local
# functions may sit at other .text offsets. PVZ2C_TIER_PCH=0 turns it off. Heaviest tier first.
TIERS = [
    ('board', ['SexyAppFramework/Common.h', 'PvZ/Board.h']),
    ('lawnapp', ['SexyAppFramework/Common.h', 'PvZ/LawnApp.h']),
    ('playerinfo', ['SexyAppFramework/Common.h', 'PvZ/PlayerInfo.h']),
    ('zombie', ['SexyAppFramework/Common.h', 'PvZ/Zombie.h']),
    ('plant', ['SexyAppFramework/Common.h', 'PvZ/Plant.h']),
    ('griditem', ['SexyAppFramework/Common.h', 'PvZ/GridItem.h']),
    ('projectile', ['SexyAppFramework/Common.h', 'PvZ/Projectile.h']),
]
TIER_DIR = os.path.join(config.BUILD, 'tierpch')
_tier_files = {}


def _norm(f):
    return os.path.normcase(os.path.abspath(f))


def _tier_gch(name, headers, flags, bdir):
    """tier.h path with an up-to-date .gch for these flags, building it (once across processes); None if it cannot be built."""
    work = os.path.join(TIER_DIR, name + '_' + hashlib.md5(repr(flags).encode()).hexdigest()[:8])
    hdr = os.path.join(work, 'tier.h')
    gch, hdep = hdr + '.gch', hdr + '.d'
    text = ''.join(f'#include "{h}"\n' for h in headers)
    ok = lambda: os.path.exists(hdr) and open(hdr, encoding='utf-8').read() == text and _fresh(gch, hdep)
    if ok():
        return hdr
    os.makedirs(work, exist_ok=True)
    _lock(gch)
    try:
        if ok():
            return hdr
        open(hdr, 'w', encoding='utf-8', newline='').write(text)
        tmp = f'{gch}.{os.getpid()}'
        began = time.time()
        r = run([config.GXX, *flags, '-B', bdir, '-x', 'c++-header', hdr, '-o', tmp, '-MMD', '-MT', 'o', '-MF', hdep],
                capture_output=True, text=True, encoding='utf-8', errors='replace')
        if r.returncode != 0:
            _fail(tmp, hdep, '')
            return None
        os.replace(tmp, gch)
        _stamp(gch, _deps(hdep) or [], began)
        return hdr
    finally:
        try:
            os.remove(gch + '.lock')
        except OSError:
            pass


def _tier_for(source, obj, flags):
    """(name, headers) of the heaviest tier whose headers this unit already includes, or None."""
    if os.environ.get('PVZ2C_TIER_PCH', '1') == '0' or not source.endswith('.cpp'):
        return None
    dep = obj[:-2] + '.d'
    # the unit's last depfile says what it includes; an edited source compiles plain once to refresh it
    if not (os.path.exists(dep) and os.path.getmtime(source) <= os.path.getmtime(dep)):
        return None
    lines = open(source, encoding='utf-8', errors='replace').read().replace('\r\n', '\n').split('\n')
    n = split_prefix(lines)
    block = [l.strip() for l in lines[:n] if l.strip().startswith('#')]
    # only #include lines, Common.h first: no macro set before a tier header could change it
    if not block or block[0] != '#include "SexyAppFramework/Common.h"' or any(not re.match(r'#\s*include\b', l) for l in block):
        return None
    have = {_norm(f) for f in _deps(dep) or []}
    for name, headers in TIERS:
        key = (name, repr(flags))
        files = _tier_files.get(key)
        if files is None:
            hdrs = [os.path.join(config.HEADERS, h) for h in headers]
            if not all(os.path.exists(h) for h in hdrs):
                continue
            files = {_norm(h) for h in hdrs}
            _tier_files[key] = files
        if files <= have:
            return name, headers
    return None


def _with_tier(source, obj):
    """Compile source with a shared tier .gch; None = no tier applies or it failed (the caller compiles plain)."""
    flags = config.cxxflags(source)
    tier = _tier_for(source, obj, flags)
    bdir = tier and _pch_compiler()
    if not bdir:
        return None
    hdr = _tier_gch(tier[0], tier[1], flags, bdir)
    if hdr is None:
        return None
    # the tier's full header list must still be a subset of what the unit includes
    tfiles = {_norm(f) for f in _deps(hdr + '.d') or []} - {_norm(hdr)}
    if not tfiles <= {_norm(f) for f in _deps(obj[:-2] + '.d') or []}:
        return None
    dep, udep = obj[:-2] + '.d', obj[:-2] + '.tier.d'
    began = time.time()
    r = run([config.GXX, *flags, '-B', bdir, '-include', hdr, '-MMD', '-MT', 'o', '-MF', udep, '-c', source, '-o', obj],
            capture_output=True, text=True, encoding='utf-8', errors='replace')
    if r.returncode != 0:
        for f in (obj, udep):
            if os.path.exists(f):
                os.remove(f)
        return None
    skip = {_norm(hdr), _norm(hdr + '.gch')}
    files = list(dict.fromkeys([source] + [f for f in (_deps(hdr + '.d') or []) + (_deps(udep) or []) if _norm(f) not in skip]))
    open(dep, 'w', encoding='utf-8').write('o: ' + ' \\\n '.join(f.replace(' ', '\\ ') for f in files) + '\n')
    os.remove(udep)
    _stamp(obj, files, began)
    return obj, r.stderr


def _alive(pid):
    if os.name != 'nt':
        try:
            os.kill(pid, 0)
            return True
        except OSError:
            return False
    import ctypes
    k = ctypes.windll.kernel32
    h = k.OpenProcess(0x100000, False, pid)     # SYNCHRONIZE
    if not h:
        return False
    try:
        return k.WaitForSingleObject(h, 0) == 0x102   # WAIT_TIMEOUT: still running
    finally:
        k.CloseHandle(h)


def _lock(obj):
    """Hold obj + '.lock' so two processes (warm-up, wd.py, make check) never write one .o at once. -> True if another holder finished first."""
    lock, waited = obj + '.lock', False
    while True:
        try:
            fd = os.open(lock, os.O_CREAT | os.O_EXCL | os.O_WRONLY)
            os.write(fd, str(os.getpid()).encode())
            os.close(fd)
            return waited
        except FileExistsError:
            try:
                pid = int(open(lock).read() or 0)
                if (pid and not _alive(pid)) or time.time() - os.path.getmtime(lock) > 900:
                    os.remove(lock)     # left by a killed process
                    continue
            except (OSError, ValueError):
                continue
            waited = True
            time.sleep(0.5)


def _raw(source, obj, pch):
    """Compile source to obj, no link."""
    if pch and os.name == 'nt':
        done = _with_pch(source, open(source, encoding='utf-8', errors='replace').read(), obj)
        if done is not None:
            return done
    return _plain(source, obj)


def _cached(source, obj, force, build, inputs):
    """obj if nothing it depends on changed, else build() under its lock."""
    fresh = lambda: up_to_date(source, obj) if inputs is None else _fresh(obj, obj[:-2] + '.d', inputs)
    if not force and fresh():
        return obj, ''
    os.makedirs(os.path.dirname(os.path.abspath(obj)), exist_ok=True)
    waited = _lock(obj)
    try:
        if waited and not force and fresh():
            return obj, ''
        return build()
    finally:
        try:
            os.remove(obj + '.lock')
        except OSError:
            pass


def compile_file(source, obj=None, force=False, pch=False):
    """-> (obj or None, stderr). Skips the compiler when nothing obj depends on changed."""
    source = os.path.abspath(source)
    obj = obj or object_path(source)
    files = _group(source)
    if files:
        return _cached(source, obj, force, lambda: _grouped(source, files, obj, pch, force), None)
    return _cached(source, obj, force, lambda: _linked(source, _raw(source, obj, pch)), None)


def warm_pch(source):
    """Build source's precompiled #include block now, so its next edit compiles in seconds. -> True if one exists."""
    bdir = _pch_compiler()
    source = os.path.abspath(source)
    lines = open(source, encoding='utf-8', errors='replace').read().replace('\r\n', '\n').split('\n')
    n = split_prefix(lines)
    return bool(bdir and n and _gch_for(source, '\n'.join(lines[:n]) + '\n', bdir))


def compile_text(source, text, obj, pch=True):
    """-> (obj or None, stderr) for `text` compiled in place of `source` (a variant of it); uses source's PCH.
    pch=False for a one-off probe: a new ~500 MB PCH costs 7.4 s against 4.4 s plain, and is rarely hit again."""
    source = os.path.abspath(source)
    os.makedirs(os.path.dirname(os.path.abspath(obj)), exist_ok=True)
    files = _group(source)
    link = (lambda done: _grouped(source, files, obj, pch, text=text) if done[0] else done) if files else (lambda done: _linked(source, done))
    if os.name == 'nt' and pch:
        done = _with_pch(source, text, obj)
        if done is not None:
            return link(done)
    jobdir = os.path.join(PCH_DIR, 'plain', f'j{os.getpid()}_{threading.get_ident()}')
    os.makedirs(jobdir, exist_ok=True)
    path = os.path.join(jobdir, os.path.basename(source))
    open(path, 'w', encoding='utf-8', newline='').write(f'#line 1 "{source.replace(os.sep, "/")}"\n' + text)
    # -MMD: memo() keys a probe's cached answer on the headers listed in this depfile
    r = run([config.GXX, *config.cxxflags(source), '-iquote', os.path.dirname(source),
             '-MMD', '-MT', 'o', '-MF', obj[:-2] + '.d', '-c', path, '-o', obj],
                       capture_output=True, text=True, encoding='utf-8', errors='replace')
    return link((obj, r.stderr)) if r.returncode == 0 else _fail(obj, obj[:-2] + '.d', r.stderr)



def header_deps(source, text):
    """Files the precompiled #include block of `text` (compiled as `source`) was built from, or None."""
    lines = text.replace('\r\n', '\n').split('\n')
    n = split_prefix(lines)
    prefix = '\n'.join(lines[:n]) + '\n'
    work = os.path.join(PCH_DIR, hashlib.md5((os.path.abspath(source) + '\0' + prefix).encode()).hexdigest()[:10])
    deps = _deps(os.path.join(work, 'prefix.h.d')) if n else None
    return [os.path.abspath(f) for f in deps] if deps else None


def memo(key, run):
    """run() -> (value, obj or [dep files]); value is reused until one of those headers changes. JSON values only."""
    # the calling tool's mtime is in the key: a fixed probe never returns the old answer
    caller = sys._getframe(1).f_code.co_filename
    stamp = os.path.getmtime(caller) if os.path.exists(caller) else 0
    path = os.path.join(config.BUILD, 'probe-cache', hashlib.md5(repr((key, config.CXXFLAGS, stamp)).encode()).hexdigest() + '.json')
    try:
        saved = json.load(open(path, encoding='utf-8'))
        t = os.path.getmtime(path)
        if all(os.path.getmtime(f) <= t for f in _FLAG_FILES if os.path.exists(f)):
            if all(os.path.getmtime(f) <= t for f in saved['deps']):
                return saved['value']
            if saved.get('sum') == _digest(saved['deps']):
                os.utime(path)
                return saved['value']
    except (OSError, ValueError, KeyError):
        pass
    value, obj = run()
    deps = obj if isinstance(obj, list) else obj and _deps(obj[:-2] + '.d')
    if deps:
        # the probe's own .cpp is rewritten each run; only what it includes decides the answer
        deps = [os.path.abspath(f) for f in (deps if isinstance(obj, list) else deps[1:])]
        os.makedirs(os.path.dirname(path), exist_ok=True)
        try:
            digest = _digest(deps)
        except OSError:
            digest = None
        json.dump({'deps': deps, 'sum': digest, 'value': value}, open(path, 'w', encoding='utf-8'))
    return value


if __name__ == '__main__':
    o, err = compile_file(sys.argv[1], force='--force' in sys.argv, pch='--pch' in sys.argv)
    print(o or '\n'.join(l for l in err.splitlines() if 'error' in l)[:2000])
