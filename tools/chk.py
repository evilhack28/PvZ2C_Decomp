"""Compile one .cpp once; print match state (and with -d the diff) for every function whose mangled name contains a pattern (chk.py <file.cpp|dir> [-d] [--all] [pattern ...]).
Without a pattern or --all, functions of other units (header inlines, templates) fold into one count line."""

import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from lib import asmdiff
import config
from lib import fastcc
import wd
from lib.pvzelf import Elf


_UNITS = None


def own_functions(src):
    """Mangled names units.json places in this .cpp (empty if the file is not a unit)."""
    global _UNITS
    if _UNITS is None:
        path = os.path.join(config.HERE, 'units.json')
        _UNITS = json.load(open(path, encoding='utf-8')).get('units', {}) if os.path.exists(path) else {}
    rel = os.path.relpath(os.path.abspath(src), config.HERE).replace(os.sep, '/')
    return {f[0] for f in _UNITS.get(rel, {}).get('funcs', [])}


def check(src, pats, diff, game, show_all=False):
    obj, err = fastcc.compile_file(src, pch=True)
    if obj is None:
        print('\n'.join([l for l in err.splitlines() if 'error:' in l][:20]))
        print(f'{os.path.basename(src)}: compile failed')
        return False
    ours = Elf(obj)
    names = sorted({n for n, v, s, sh, t in ours.symbols() if sh and t == 2 and s and not n.startswith('_ZTV')})
    own = own_functions(src)
    # a C1/D1 in units.json stands for the C2/D2 the object emits too
    own |= {n.replace('C1E', 'C2E', 1).replace('D1E', 'D2E', 1) for n in own}
    fold = not pats and not show_all and own
    other = [0, 0]
    for n in names:
        if pats and not any(p in n for p in pats):
            continue
        g, o = asmdiff.listing(game, n), asmdiff.listing(ours, n)
        if g is None:
            continue
        same, tot, _ = asmdiff.compare(g, o)
        ok = same == tot and len(g) == len(o)
        if fold and n not in own:
            other[ok] += 1
            continue
        print(f'{"OK" if ok else f"{same}/{tot}":>8}  {n}')
        if diff and not ok:
            wd.show(wd.aligned(g, o), 2, False)
    if sum(other):
        print(f'   (+{sum(other)} functions of other units emitted here: {other[1]} OK, {other[0]} differ; --all lists them)')
    return True


def main():
    args = sys.argv[1:]
    diff, show_all = '-d' in args, '--all' in args
    args = [a for a in args if a not in ('-d', '--all')]
    if not args:
        sys.exit(__doc__)
    pats, game = args[1:], Elf(config.TARGET_LIB)
    if os.path.isdir(args[0]):
        # a directory: every .cpp in it, recursively
        srcs = sorted(os.path.join(d, f) for d, _, fs in os.walk(args[0]) for f in fs if f.endswith('.cpp'))
        if not srcs:
            sys.exit(f'{args[0]}: no .cpp in this directory')
        bad = 0
        for src in srcs:
            print(f'== {os.path.relpath(src)}')
            bad += not check(src, pats, diff, game, show_all)
        if bad:
            sys.exit(f'{bad} of {len(srcs)} files did not compile')
        return
    if not check(wd.find_source(args[0]), pats, diff, game, show_all):
        sys.exit(1)


main()
