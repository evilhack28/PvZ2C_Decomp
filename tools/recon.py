"""recon.py <mangled-sym | 0xADDR> [--hdr path] [--this Class] [--vt _ZTV..] -- one-call function recon: Ghidra + annotated asm + resolved calls/vslots/members."""

import argparse
import bisect
import functools
import json
import os
import re
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from capstone import CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN, Cs

import config
from lib import fastcc, qname
from lib.pvzelf import Elf
import ghidra as ghidramod

MD = Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)
GREY, CYAN, YEL, OFF = config.colors(90, 36, 33, 0)

_DEMANGLE = os.path.join(os.path.dirname(config.GXX), 'aarch64-linux-android-c++filt' +
                         ('.exe' if config.GXX.endswith('.exe') else ''))


def demangle(sym):
    try:
        r = subprocess.run([_DEMANGLE], input=sym, capture_output=True, text=True, encoding='utf-8', errors='replace')
        return r.stdout.strip() or sym
    except OSError:
        return sym


def owner_path(sym):
    """`EA::IO::File` for a method of EA::IO::File, or None."""
    if not re.match(r'^_ZN?K?((?:\d+\w+)+?)(\d+)([A-Za-z_]\w*)E', sym):
        return None
    # the class is everything the demangler says before ::method
    mm = re.match(r'^(?:[\w:]+\s+)?((?:\w+::)*\w+)::~?\w+\(', demangle(sym))
    return mm.group(1) if mm else None


def owner_class(sym):
    path = owner_path(sym)
    return path.split('::')[-1] if path else None


def function_at(elf, va):
    """(name or None, address, size, bytes) of the function holding va; an unnamed one runs to the next symbol (<= 8 KB)."""
    starts = sorted((v, s, n) for n, v, s, sh, t in elf.symbols() if sh and t == 2 and v)
    i = bisect.bisect_right([x[0] for x in starts], va) - 1
    if i >= 0 and starts[i][0] <= va < starts[i][0] + starts[i][1]:
        f = elf.function(starts[i][2])
        return (starts[i][2],) + f if f else None
    end = starts[i + 1][0] if i + 1 < len(starts) else va + 0x2000
    size = min(end - va, 0x2000)
    code = elf.read_at(va, size)
    return (None, va, size, bytes(code)) if code else None


@functools.lru_cache(None)
def find_header(cls):
    from lib import hdrindex
    rel = hdrindex.header_of(cls)  # cached index; the walk below only for what it misses
    if rel:
        return re.sub(r'^include/', '', rel)
    # the TV library keeps its headers next to its .cpp files: a few files, so look there before the 15,000 of include/
    roots = [config.SRC] if config.TARGET_LIB.endswith('libxyTvControl64.so') else [config.HEADERS]
    for root, _, files in (w for r in roots for w in os.walk(r)):
        for f in files:
            if not f.endswith('.h'):
                continue
            p = os.path.join(root, f)
            try:
                txt = open(p, encoding='utf-8', errors='ignore').read()
            except OSError:
                continue
            if re.search(rf'\b(class|struct)\s+{re.escape(cls)}\b\s*[:{{]', txt):
                return os.path.relpath(p, config.HEADERS).replace(os.sep, '/')
    return None


def member_decls(cls, hdr):
    """[(name, declared type)] of the data members declared inside `class/struct <cls> { ... }` (brace-tracked)."""
    txt = open(os.path.join(config.HEADERS, hdr), encoding='utf-8', errors='ignore').read()
    m = re.search(rf'\b(?:class|struct)\s+{cls}\b[^{{;]*{{', txt)
    if not m:
        return []
    i, depth, body = m.end(), 1, []
    while i < len(txt) and depth:
        c = txt[i]
        if c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
        if depth == 1:
            body.append(c)
        i += 1
    body = ''.join(body)
    body = re.sub(r'//.*', '', body)
    body = re.sub(r'/\*.*?\*/', '', body, flags=re.S)
    # drop nested {...} (method bodies, nested types)
    body = re.sub(r'\{[^{}]*\}', ';', body)
    decls = []
    for stmt in body.split(';'):
        stmt = re.sub(r'^\s*(?:public|private|protected)\s*:\s*', '', stmt.strip())
        stmt = stmt.strip()
        if '=' in stmt and '(' not in stmt.split('=')[0]:
            stmt = stmt.split('=')[0].strip()            # `bool m_x = false` -> `bool m_x`
        if not stmt or '(' in stmt or '=' in stmt:      # methods / initialisers: skip
            continue
        if re.match(r'^(typedef|using|friend|enum|virtual|struct|class|template)\b', stmt):
            continue
        stmt = re.sub(r'^\s*(?:mutable|static)\s+', '', stmt)
        mm = re.search(r'\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*$', stmt)
        if mm and mm.group(1) not in [d[0] for d in decls]:
            decls.append((mm.group(1), stmt[:mm.start()].strip()))
    return decls


def member_names(cls, hdr):
    return [n for n, _ in member_decls(cls, hdr)]


def all_member_types(cls, hdr, _seen=None):
    """{member name: declared type} of cls plus every visible base."""
    _seen = _seen or set()
    if cls in _seen or not hdr:
        return {}
    _seen.add(cls)
    out = {}
    for b in base_classes(cls, hdr):
        out.update(all_member_types(b, find_header(b), _seen))
    out.update(member_decls(cls, hdr))
    return out


def pointee(type_str):
    """`Plant` for `Plant*` / `class Plant *`, else None."""
    mm = re.match(r'^(?:const\s+)?(?:class\s+|struct\s+)?([\w:]+)\s*\*$', type_str or '')
    return mm.group(1).split('::')[-1] if mm else None


def base_classes(cls, hdr):
    txt = open(os.path.join(config.HEADERS, hdr), encoding='utf-8', errors='ignore').read()
    m = re.search(rf'\b(?:class|struct)\s+{cls}\b\s*:\s*([^{{]+)\{{', txt)
    if not m:
        return []
    return [b.split('::')[-1].strip()
            for b in re.findall(r'(?:public|protected|private|virtual)\s+([\w:]+)', m.group(1))]


def all_member_names(cls, hdr, _seen=None):
    """Member identifiers of cls plus every visible base, in base-first order."""
    _seen = _seen or set()
    if cls in _seen or not hdr:
        return []
    _seen.add(cls)
    out = []
    for b in base_classes(cls, hdr):
        out += all_member_names(b, find_header(b), _seen)
    for n in member_names(cls, hdr):
        if n not in out:
            out.append(n)
    return out


def offset_map(cls, hdr):
    """{offset: member_name} for cls and its visible bases, probed against cls."""
    if not hdr:
        hdr = find_header(cls)
    if not hdr:
        return {}, None
    found = fastcc.memo(('recon.offset_map', cls, hdr), lambda: _offset_map(cls, hdr))
    return {int(k): v for k, v in found.items()}, hdr


def _offset_map(cls, hdr):
    """(offset_map without the cache, the headers its probe read)."""
    merged = {}
    names = all_member_names(cls, hdr)
    src = os.path.join(config.BUILD, 'recon_off.cpp')
    os.makedirs(config.BUILD, exist_ok=True)
    for _ in range(4):
        if not names:
            return {}, None
        lines = ['#define private public', '#define protected public',
                 '#include "SexyAppFramework/Common.h"', f'#include "{hdr}"', '#include <cstddef>',
                 'using namespace Sexy;', 'namespace { }',
                 'template<unsigned long N> struct P_;']
        base = cls.split('::')[-1]
        for i, n in enumerate(names):
            lines.append(f'P_<offsetof({base}, {n})> p_{i};')
        text = '\n'.join(lines) + '\n'
        _ok, stderr = fastcc.compile_text(src, text, src[:-4] + '.o')
        deps = fastcc.header_deps(src, text)
        out, ok_idx, err_idx = {}, set(), set()
        for l in stderr.splitlines():
            m = re.search(r'P_<(\d+)(?:ul|UL)?>[^\n]*?\bp_(\d+)\b', l)
            if m:
                off, idx = int(m.group(1)), int(m.group(2))
                if idx < len(names):
                    out.setdefault(off, names[idx])
                    ok_idx.add(idx)
                continue
            m = re.search(r'\bp_(\d+)\b', l)
            if m and 'error:' in l:
                err_idx.add(int(m.group(1)))
        real_bad = err_idx - ok_idx
        if not real_bad:
            merged.update(out)
            return merged, deps
        names = [n for i, n in enumerate(names) if i not in real_bad]
    merged.update(out)
    return merged, deps


def load_names(elf):
    names = {}
    for n, v, s, sh, t in elf.symbols():
        if sh and t in (1, 2):
            names.setdefault(v, n)
    return names


def vtable_rows(elf, table, names):
    for n, v, s, sh, t in elf.symbols():
        if n == table and sh:
            rows = {}
            for off in range(16, s, 8):
                raw = elf.read_at(v + off, 8)
                if not raw:
                    break
                p = int.from_bytes(raw, 'little')
                rows[off - 16] = names.get(p, hex(p))   # call offset -> name
            return rows
    return {}


FULL = False


def clone_body(elf, addr, names, got=None):
    raw = elf.read_at(addr, 40)
    if not raw:
        return None
    parts, pages = [], {}
    for ins in MD.disasm(raw, addr):
        m, o = ins.mnemonic, ins.op_str
        if m == 'adrp':
            r, v = [x.strip() for x in o.split(',')]
            pages[r] = int(v.lstrip('#'), 0)
        if m in ('b', 'bl'):
            t = int(o.lstrip('#'), 0)
            parts.append(f'-> {names.get(t, hex(t))}')
            break
        if m == 'ldr' and got and '[' in o:
            inner = o[o.index('[') + 1:o.rindex(']')]
            p = [x.strip() for x in inner.split(',')]
            if p[0] in pages and len(p) > 1 and p[1].startswith('#'):
                tgt = pages[p[0]] + int(p[1][1:], 0)
                if tgt in got:
                    parts.append(f'{m} [GOT {got[tgt]}]')
                    continue
        parts.append(f'{m} {o}')
        if m in ('ret', 'br') or len(parts) >= 5:
            break
    text = '; '.join(parts)
    return text if FULL or len(text) <= 90 else text[:87] + '...'

NOWRITE = ('str', 'strb', 'strh', 'stur', 'sturb', 'sturh', 'stp', 'cmp', 'cmn', 'tst', 'ret', 'cbz', 'cbnz', 'tbz', 'tbnz',
           'fcmp', 'fcmpe', 'ccmp', 'b', 'bl', 'br', 'blr', 'nop', 'prfm')
_dem_cache, _static_cache = {}, {}


def _reg(tok):
    """Register number of x5 / w5 (not sp, xzr, v/s/d regs), else None."""
    mm = re.fullmatch(r'[xw](\d+)', tok.strip())
    return int(mm.group(1)) if mm else None


def callee_params(sym):
    """(param type strings, is_instance_method) of a game function, from its demangled name; None if no parameter list."""
    if sym not in _dem_cache:
        d = demangle(sym)
        mm = re.match(r'^(.*?[\w>~\]])\((.*)\)\s*(?:const)?$', d)
        if not mm:
            _dem_cache[sym] = None
        else:
            params, depth, cur = [], 0, ''
            for c in mm.group(2):
                depth += {'<': 1, '(': 1, '>': -1, ')': -1}.get(c, 0)
                if c == ',' and depth == 0:
                    params.append(cur.strip())
                    cur = ''
                else:
                    cur += c
            if cur.strip():
                params.append(cur.strip())
            qual = mm.group(1).split('::')
            inst = len(qual) > 1 and not is_static(qual[-2], qual[-1].lstrip('~'))
            _dem_cache[sym] = ([p for p in params if p != 'void'], inst)
    return _dem_cache[sym]


def is_static(cls, method):
    key = (cls, method)
    if key not in _static_cache:
        hdr = find_header(cls)
        txt = ''
        if hdr:
            txt = open(os.path.join(config.HEADERS, hdr), encoding='utf-8', errors='ignore').read()
        _static_cache[key] = bool(re.search(r'\bstatic\b[^;{}()]*\b' + re.escape(method) + r'\s*\(', txt)) or not hdr and False
    return _static_cache[key]


def member_enum(cls, name, type_str):
    """enum_type of a member; an int-typed `m_state` falls back to `<Class>State` (the game keeps states as uint)."""
    return enum_type(type_str) or (enum_type(f'{cls}State') if name == 'm_state' and cls else None)


def enum_type(type_str):
    """The enum/flag type name a parameter or member type means, or None."""
    from lib import enumnames
    t = re.sub(r'\b(const|class|struct|enum)\b|[&\s]', '', type_str or '')
    return t.split('::')[-1] if t and enumnames.known(t) else None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('symbol', nargs='+', help='symbols, or a .cpp: every function of it that is not matched yet, smallest first')
    ap.add_argument('--max', type=int, default=0, help='with a .cpp: only functions up to this many bytes')
    ap.add_argument('--hdr', help='header (under include/) for member naming')
    ap.add_argument('--this', help='class for member naming (default: inferred)')
    ap.add_argument('--vt', action='append', default=[],
                    help='_ZTV.. table(s) to resolve virtual-call slots against')
    ap.add_argument('--no-ghidra', action='store_true')
    ap.add_argument('--asm-only', action='store_true')
    ap.add_argument('--full', action='store_true', help='long Ghidra body (6000 chars) and untruncated call names')
    args = ap.parse_args()
    global FULL
    FULL = args.full

    elf = Elf(config.TARGET_LIB)
    names = load_names(elf)
    try:
        got = {a: r[0] for a, r in elf.relocations('.plt').items()}
    except Exception:
        got = {}

    symbols = []
    for sym in map(qname.clean, args.symbol):
        symbols += unmatched(sym, args.max) if sym.endswith('.cpp') else [resolve(sym, elf)]
    if len(symbols) > 1:
        args.asm_only = True
    for sym in symbols:
        show(sym, args, elf, names, got)
        print()


def resolve(sym, elf):
    """A typed Class::method or bare name with exactly one game match becomes that mangled name."""
    if re.fullmatch(r'0x[0-9a-fA-F]+', sym) or elf.function(sym):
        return sym
    hits = qname.near((n for n, v, s, sh, t in elf.symbols() if t == 2 and sh), sym)
    if len(hits) == 1:
        print(f'({sym} -> {hits[0]})')
        return hits[0]
    return sym


def unmatched(source, limit):
    """Game symbols of a .cpp (units.json) that report.json does not have as matched, smallest first."""
    rel = os.path.relpath(os.path.abspath(source), config.HERE).replace(os.sep, '/')
    load = lambda path: json.load(open(path, encoding='utf-8'))
    funcs = sorted(load(config.UNITS)['units'].get(rel, {}).get('funcs', []), key=lambda f: f[1])
    done = {f['name'] for u in load(config.REPORT)['units'] if u['name'] == rel for f in u.get('functions', []) if f['matched']}
    plain = demangle('\n'.join(f[0] for f in funcs)).split('\n')
    return [f[0] for f, name in zip(funcs, plain) if name.split('(')[0] not in done and (not limit or f[1] <= limit)]


def show(symbol, args, elf, names, got):
    raw = None
    if re.fullmatch(r'0x[0-9a-fA-F]+', symbol):
        raw = function_at(elf, int(symbol, 16))
        if raw is None:
            print(f'{symbol}: not in the game image'); return
        if raw[0]:
            print(f'{symbol} is inside {raw[0]} (+{int(symbol, 16) - raw[1]:#x})')
            symbol, raw = raw[0], None
    cls = args.this or (owner_class(symbol) if not raw else None)
    members, hdr = ({}, args.hdr)
    if cls:
        members, hdr = offset_map(cls, args.hdr)

    # vtables: explicit --vt, plus the owner class's own _ZTV if present
    vts = list(args.vt)
    if cls:
        path = (not args.this and owner_path(symbol)) or cls
        for cand in dict.fromkeys((qname.vtable(path), f'_ZTVN4Sexy{len(cls)}{cls}E', f'_ZTV{len(cls)}{cls}')):
            if cand not in vts and any(n == cand for n, *_ in elf.symbols()):
                vts.append(cand)
    vrows = {}
    for t in vts:
        vrows[t] = vtable_rows(elf, t, names)

    found = raw[1:] if raw else elf.function(symbol)
    if found is None:
        # suggest game functions whose mangled name holds every identifier typed (Class::method, a bare name, ...)
        near = qname.near((n for n, v, s, sh, t in elf.symbols() if t == 2 and sh), symbol)
        print(f'{symbol}: not found (a mangled name, or a 0x address in the game)')
        for n in near:
            print(f'    did you mean {n}')
        return
    addr, size, code = found

    print(f'=== {symbol}')
    if raw:
        print(f'    unnamed function: no symbol, size runs to the next symbol')
    else:
        print('    ' + demangle(symbol).replace('std::basic_string<char, std::char_traits<char>, std::allocator<char> >', 'std::string'))
    print(f'    {size} B @ {addr:#x}   class={cls}  hdr={hdr}  vt={",".join(vts) or "-"}')

    if not args.no_ghidra and not args.asm_only:
        try:
            import oracle
            print(f'\n--- {oracle.backend().upper()} ---')
            dump = ghidramod.decompile(f'{addr:x}')
            body = re.sub(r'^.*?// =====', '// =====', dump, count=1, flags=re.S)
            body = re.split(r'\n// ===== ', body)[0]
            limit = 6000 if args.full else 3000
            text = body.strip()
            if text:
                print(text[:limit])
                if len(text) > limit:
                    print('(ghidra truncated, --full for more)')
            else:
                print(dump.strip()[-4000:])
        except SystemExit as e:
            print(f'(ghidra: {e})')

    print('\n--- ASM ---')
    pages, vptr_regs = {}, {}
    calls, vslots, memoff = {}, {}, {}
    from lib import enumnames
    types = all_member_types(cls, hdr) if cls and hdr else {}
    cmaps = {}                                            # class -> (offset map, member types)

    def cmap(c):
        if c not in cmaps:
            h = find_header(c)
            cmaps[c] = (offset_map(c, h)[0], all_member_types(c, h)) if h else ({}, {})
        return cmaps[c]

    regcls = {0: cls} if cls and not raw else {}          # register number -> class it points to
    regimm, regmem = {}, {}                               # reg -> (value, row index) / member enum type
    inss = list(MD.disasm(code, addr))
    targets = {int(i.op_str.split(',')[-1].strip().lstrip('#'), 0) for i in inss
               if (i.mnemonic in ('b', 'cbz', 'cbnz', 'tbz', 'tbnz') or i.mnemonic.startswith('b.')) and '#' in i.op_str}
    rows, rowof = [], {}

    def addnote(a, text):
        rows[rowof[a]][1] += f'   {CYAN}{text}{OFF}'

    for ins in inss:
        m, ops, note = ins.mnemonic, ins.op_str, ''
        first = ops.split(',')[0].strip() if ops else ''
        dst = _reg(first)
        if ins.address in targets:
            regimm.clear()
            regmem.clear()
        before = dict(regcls)                              # a load may overwrite its own base register
        if dst is not None and m not in NOWRITE:
            regcls.pop(dst, None)
            regimm.pop(dst, None)
            regmem.pop(dst, None)

        if m == 'adrp':
            r, v = [x.strip() for x in ops.split(',')]
            pages[r] = int(v.lstrip('#'), 0)
        elif m == 'add':
            p = [x.strip() for x in ops.split(',')]
            if len(p) == 3 and p[1] in pages and p[2].startswith('#'):
                tgt = pages[p[1]] + int(p[2][1:], 0)
                txt = elf.cstr(tgt)
                if txt and txt.isprintable() and 0 < len(txt) < 70:
                    note = f'   "{txt}"'
                elif tgt in names:
                    note = f'   {names[tgt]}'
        elif m in ('ldr', 'ldrb', 'ldrh', 'ldrsw', 'str', 'strb', 'strh', 'stur', 'ldur') and '[' in ops:
            inner = ops[ops.index('[') + 1:ops.rindex(']')]
            parts = [x.strip() for x in inner.split(',')]
            base = parts[0]
            off = int(parts[1][1:], 0) if len(parts) > 1 and parts[1].startswith('#') else 0
            if len(parts) == 1 and m == 'ldr':
                vptr_regs[first] = ('vptr', base)      # xD = *xBase  -> maybe a vtable ptr
            elif base in vptr_regs and m == 'ldr':
                vptr_regs[first] = ('slot', off)
                for t, rws in vrows.items():
                    if off in rws:
                        note = f'   {YEL}vslot {off:#x} = {rws[off]}{OFF} ({t})'
                        vslots[off] = rws[off]
                        break
                else:
                    note = f'   {YEL}vslot {off:#x}{OFF}'
                    vslots.setdefault(off, '?')
            elif base != 'sp' and base != 'x29' and off:
                breg = _reg(base)
                bcls = before.get(breg)
                mp, mt = cmap(bcls) if bcls else (members, types)
                label = None
                if off in mp:
                    label = mp[off]
                else:
                    below = [k for k in mp if k < off and off - k <= 0x10]
                    if below and bcls:
                        label = f'{mp[max(below)]}+{off - max(below):#x}?'
                where = f'{bcls}::' if bcls and bcls != cls else ''
                if label:
                    note = f'   {where}{label}'
                    memoff[(bcls, off) if bcls and bcls != cls else off] = f'{where}{label}'
                elif off >= 0x10:
                    note = f'   {where}+{off:#x}'
                    memoff.setdefault((bcls, off) if bcls and bcls != cls else off, '?')
                mtype = mt.get(mp.get(off, ''), '')
                if m.startswith('ldr') and dst is not None:
                    pc = pointee(mtype)
                    if pc and m == 'ldr':
                        regcls[dst] = pc
                    et = member_enum(bcls or cls, mp.get(off), mtype)
                    if et:
                        regmem[dst] = (et, mp.get(off))
                elif m.startswith('st') and dst is not None and dst in regimm:
                    et = member_enum(bcls or cls, mp.get(off), mtype)
                    nm = enumnames.name_of(et, regimm[dst][0]) if et else None
                    if nm:
                        rows[regimm[dst][1]][1] += f'   {CYAN}{et}: {nm}{OFF}'
        elif m == 'ldr' and '#0x' in ops and '[' not in ops:
            reg, imm = [x.strip() for x in ops.split(',', 1)]
            tgt = int(imm.lstrip('#'), 0)
            rawv = elf.read_at(tgt, 8)
            if rawv:
                if reg[0] == 's':
                    note = f'   = {struct.unpack("<f", rawv[:4])[0]}f'
                elif reg[0] == 'd':
                    note = f'   = {struct.unpack("<d", rawv)[0]}'
                else:
                    note = f'   = {int.from_bytes(rawv, "little"):#x}'
        elif m in ('b', 'bl') and ops.startswith('#'):
            t = int(ops.lstrip('#'), 0)
            if addr <= t < addr + size:
                pass                                  # local branch
            elif t in names:
                note = f'   {names[t]}'
                if m == 'bl':
                    calls[names[t]] = calls.get(names[t], 0) + 1
                cp = callee_params(names[t])
                if cp:
                    shift = 1 if cp[1] else 0
                    for k, ptype in enumerate(cp[0]):
                        et = enum_type(ptype)
                        if et and (k + shift) in regimm:
                            nm = enumnames.name_of(et, regimm[k + shift][0])
                            if nm:
                                rows[regimm[k + shift][1]][1] += f'   {CYAN}{et}: {nm}{OFF}'
            else:
                body = clone_body(elf, t, names, got)
                note = f'   {CYAN}[clone]{OFF} {body}' if body else f'   {t:#x}'
                calls[f'{t:#x} [clone] {body}'] = calls.get(f'{t:#x} [clone] {body}', 0) + 1
            regimm.clear()
            regmem.clear()
        elif m in ('mov', 'movz', 'movn') and '#' in ops:
            try:
                v = int(ops.split('#')[1].split(',')[0], 0)
                if 8 < abs(v) < 0x7fffffff:
                    note = f'   {GREY}({v}){OFF}'
                if dst is not None:
                    regimm[dst] = (v, len(rows))
            except (ValueError, IndexError):
                pass
        elif m == 'mov' and dst is not None:
            src = _reg(ops.split(',')[1]) if ',' in ops else None
            if src in regcls and first.startswith('x'):
                regcls[dst] = regcls[src]
        elif m == 'cmp' and '#' in ops:
            src = _reg(ops.split(',')[0])
            if src in regmem:
                try:
                    v = int(ops.split('#')[1], 0)
                    et, mname = regmem[src]
                    nm = enumnames.name_of(et, v)
                    if nm:
                        note = f'   {CYAN}{mname} == {et}: {nm}{OFF}'
                except ValueError:
                    pass

        rowof[ins.address] = len(rows)
        rows.append([ins.address, f'  {ins.address:#x}  {m:<9s} {ops}{note}'])

    for _, text in rows:
        print(text)

    print('\n--- REFERENCES ---')
    def _cut(k):
        return k if args.full or len(k) <= 80 else k[:77] + '...'
    named = [k for k in calls if '[clone]' not in k]
    line = ', '.join(f'{_cut(k)}' + (f' x{calls[k]}' if calls[k] > 1 else '') for k in (calls if args.full else named))
    clones = len(calls) - len(named)
    if clones and not args.full:
        line += (', ' if line else '') + f'+{clones} clones (in the asm above)'
    print('calls  :', line or '-')
    print('vslots :', ', '.join(f'{o:#x}={n}' for o, n in sorted(vslots.items())) or '-')
    def _key(k):
        return (k[0], k[1]) if isinstance(k, tuple) else ('', k)

    def _fmt(k):
        c, o = _key(k)
        return f'{c}+{o:#x}' if c else f'{o:#x}'
    unknown = sorted((k for k, n in memoff.items() if n == '?'), key=_key)
    print('members:', ', '.join(f'{_fmt(k)}={n}' for k, n in sorted(memoff.items(), key=lambda kv: _key(kv[0])) if n != '?') or '-')
    if unknown:
        print('  unnamed offsets:', ', '.join(_fmt(k) for k in unknown))


if __name__ == '__main__':
    main()
