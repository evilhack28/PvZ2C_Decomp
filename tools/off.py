"""Struct offsets from the headers: off.py <Class> [member ...] | --all (every field) | --game [--all] (vs the game's reflected offsets: one line when all +0, else the rows around each change) [--hdr path]."""

import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import config
from lib import fastcc, hdrindex, qname
from tidy import strip_comments

SKIP = re.compile(r'^\s*(typedef|using|static|friend|enum|class|struct|union|template|public|protected|private)\b')


def header_for(cls, hdr=None):
    hdr = hdr or hdrindex.header_of(qname.bare(cls))
    if hdr is None:
        sys.exit(f'no header defines {cls} -- pass --hdr <path under include/>')
    return re.sub(r'^include/', '', hdr)


def declared_members(cls, hdr):
    """Every non-static data member declared directly in cls's body, in order."""
    text = strip_comments(open(os.path.join(config.HEADERS, hdr), encoding='utf-8', errors='ignore').read())
    m = re.search(r'\b(?:class|struct)\s+(?:\w+\s+)?' + re.escape(qname.bare(cls)) + r'\s*(?:final\s*)?(?::[^;{]*)?\{', text)
    if not m:
        return []
    out, depth, stmt = [], 1, ''
    for ch in text[m.end():]:
        if ch == '{':
            depth += 1
        elif ch == '}':
            depth -= 1
            if depth == 0:
                break
            if depth == 1:
                stmt = ''
            continue
        if depth != 1:
            continue
        if ch == ';':
            s = re.sub(r'^\s*#.*$', '', stmt, flags=re.M).strip()
            s = re.sub(r'^(public|protected|private)\s*:', '', s).strip()
            if s and '(' not in s and not SKIP.match(s):
                for part in s.split(','):
                    nm = re.search(r'(\w+)\s*(?:\[[^\]]*\])*\s*(?::\s*\d+)?\s*(?:=.*)?$', part.strip())
                    if nm:
                        out.append(nm.group(1))
            stmt = ''
        elif ch == ':' and depth == 1 and re.search(r'\b(public|protected|private)\s*$', stmt):
            stmt = ''
        else:
            stmt += ch
    return out


def probe(cls, hdr, members):
    """{member: offset} (members that do not compile, e.g. bitfields, are left out) and sizeof."""
    offs, size = fastcc.memo(('off.probe', cls, hdr, list(dict.fromkeys(members))), lambda: _probe(cls, hdr, members))
    for ext in ('.o', '.d'):  # per-process names: do not let them pile up
        try:
            os.remove(os.path.join(config.BUILD, 'probe', f'offprobe{os.getpid()}{ext}'))
        except OSError:
            pass
    return offs, size


def _probe(cls, hdr, members):
    # per process: parallel off.py runs must not read each other's .o or depfile
    src = os.path.join(config.BUILD, f'offprobe{os.getpid()}.cpp')
    obj = os.path.join(config.BUILD, 'probe', f'offprobe{os.getpid()}.o')
    names = list(dict.fromkeys(members))
    for _ in range(len(names) + 2):
        lines = ['#define private public', '#define protected public', '#include "SexyAppFramework/Common.h"', f'#include "{hdr}"', '#include <cstddef>',
                 f'char probe__size[sizeof({cls})] = {{}};']
        first = len(lines) + 1  # 1-based line of the first member probe
        lines += [f'char probe_{n}[offsetof({cls}, {n}) + 1] = {{}};' for n in names]
        ok, err = fastcc.compile_text(src, '\n'.join(lines) + '\n', obj, pch=False)
        if ok:
            break
        bad = {int(m.group(1)) - first for m in re.finditer(r'offprobe\d*\.cpp:(\d+):\d+: error', err)}
        if not bad or min(bad) < 0:
            sys.exit('\n'.join([l[:200] for l in err.splitlines() if ' error: ' in l][:8]))
        names = [n for i, n in enumerate(names) if i not in bad]
    else:
        sys.exit('could not get a clean probe')
    from lib.pvzelf import Elf
    syms = {n: s for n, v, s, sh, t in Elf(obj).symbols()}
    return ({n: syms['probe_' + n] - 1 for n in names if 'probe_' + n in syms}, syms.get('probe__size')), obj


def game_fields(cls):
    from lib import fields
    from lib.pvzelf import Elf
    elf = Elf(config.TARGET_LIB)
    found = elf.function(f'_ZN{qname.tag(cls)}15StaticClassInitEv')
    fn = found and fields._regfn(elf, found[0], found[1])
    return [(k, o) for k, o in fields.fields(elf, fn) if not k[0].isupper()] if fn else []


def main():
    a = sys.argv[1:]
    hdr = None
    if '--hdr' in a:
        i = a.index('--hdr')
        hdr, a = a[i + 1], a[:i] + a[i + 2:]
    flags = {x for x in a if x.startswith('--')}
    hdr = hdr or next((x for x in a if x.endswith('.h')), None)
    a = [x for x in a if not x.startswith('--') and not x.endswith('.h')]
    if not a or '-h' in sys.argv or '--help' in sys.argv:
        sys.exit(__doc__)
    cls = qname.qualify(a[0])
    hdr = header_for(cls, hdr)
    if '--game' in flags:
        want = game_fields(cls)
        if not want:
            sys.exit(f'{cls}: the game registers no fields (no reflected StaticClassInit; check offsets against recon.py asm instead)')
        ours, size = probe(cls, hdr, [k for k, _ in want if re.fullmatch(r'\w+', k)])
        print(f'{cls}: sizeof {size:#x} in the headers ({hdr})\n')
        if '--all' not in flags and all(ours.get(n) == off for n, off in want):
            # the usual answer: one line, not a table of +0 rows
            print(f'every delta +0: all {len(want)} reflected fields sit at the game offset (--all for the table)')
            return
        print(f'{"field":<34} {"game":>7} {"headers":>8} {"delta":>7}')
        last, rows = None, []
        for name, off in sorted(want, key=lambda x: x[1]):
            mine = ours.get(name)
            if mine is None:
                rows.append((True, f'{name:<34} {off:>7x} {"absent":>8}'))
                continue
            mark = '' if off - mine == (0 if last is None else last) else '   <-- delta changes'
            last = off - mine
            rows.append((bool(mark) or off != mine, f'{name:<34} {off:>7x} {mine:>8x} {off - mine:>+7d}{mark}'))
        # +0 rows far from any change are noise: keep two either side of each wrong row
        keep = set(range(len(rows))) if '--all' in flags else {
            j for i, (bad, _) in enumerate(rows) if bad for j in range(max(0, i - 2), min(len(rows), i + 3))}
        prev = -1
        for i in sorted(keep):
            if i != prev + 1:
                print('  ...')
            print(rows[i][1])
            prev = i
        if prev != len(rows) - 1:
            print(f'  ... ({len(rows)} fields, {len(rows) - len(keep)} more at +0; --all for every row)')
        return
    members = a[1:] or (declared_members(cls, hdr) if '--all' in flags else [])
    ours, size = probe(cls, hdr, members)
    for n, off in sorted(ours.items(), key=lambda x: x[1]) if '--all' in flags else [(n, ours.get(n)) for n in members]:
        print(f'  {n:<34} {"?" if off is None else hex(off)}')
    print(f'  {"sizeof(" + cls + ")":<34} {size:#x}')


if __name__ == '__main__':
    main()
