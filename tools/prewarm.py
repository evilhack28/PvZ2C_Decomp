"""Pre-fill recon.py's decompile cache for every unmatched function under a path, in batches (one JVM per batch): prewarm.py <dir|file.cpp> [--max-size B] [--batch N] [--dry]."""

import argparse
import hashlib
import json
import os
import re
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import config
import ghidra as ghidramod
import oracle
from lib.pvzelf import Elf

SCRIPT = 'Decomp'


def cache_path(arg):
    """The file oracle.run() uses for Decomp over one argument string."""
    key = hashlib.sha1('\0'.join([SCRIPT + '.java', arg]).encode()).hexdigest()[:16]
    return os.path.join(config.BUILD, f'{oracle.backend()}-cache', f'{key}.txt')


def targets(path, max_size):
    """(biased hex arg, size) of unmatched functions in units under path, smallest first."""
    load = lambda name: json.load(open(os.path.join(config.HERE, name), encoding='utf-8'))
    units, report = load('units.json')['units'], load('report.json')['units']
    rel = os.path.relpath(os.path.abspath(path), config.HERE).replace(os.sep, '/')
    matched = {}
    for u in report:
        matched[u['name']] = {f['name'] for f in u.get('functions', []) if f['matched']}
    syms = []
    for unit, info in units.items():
        if unit != rel and not unit.startswith(rel.rstrip('/') + '/'):
            continue
        done = matched.get(unit, set())
        for sym, size in info.get('funcs', []):
            if size <= max_size:
                syms.append((sym, size, done))
    from recon import demangle
    plain = demangle('\n'.join(s[0] for s in syms)).split('\n') if syms else []
    syms = [s for s, name in zip(syms, plain) if name.split('(')[0] not in s[2]]
    elf = Elf(config.TARGET_LIB)
    out, seen = [], set()
    for sym, size, done in sorted(syms, key=lambda s: s[1]):
        found = elf.function(sym)
        if not found:
            continue
        arg = ghidramod._biased(f'{found[0]:x}')
        if arg in seen or os.path.exists(cache_path(arg)):
            continue
        seen.add(arg)
        out.append((arg, size))
    return out


def split(dump):
    """{biased address int: section text} from a multi-function Decomp dump."""
    parts = {}
    for block in re.split(r'(?m)^// ===== ', dump)[1:]:
        m = re.search(r'@\s*([0-9a-fA-F]+)\s', block.split('\n', 1)[0])
        if m:
            parts[int(m.group(1), 16)] = '// ===== ' + block.rstrip() + '\n'
    return parts


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('path')
    ap.add_argument('--max-size', type=int, default=6000, help='skip functions bigger than this (B)')
    ap.add_argument('--batch', type=int, default=40)
    ap.add_argument('--dry', action='store_true', help='only count what is not cached yet')
    args = ap.parse_args()

    todo = targets(args.path, args.max_size)
    print(f'{len(todo)} functions not cached under {args.path}')
    if args.dry or not todo:
        return
    t0, written = time.time(), 0
    for i in range(0, len(todo), args.batch):
        chunk = [a for a, _ in todo[i:i + args.batch]]
        dump = oracle.locked(SCRIPT, [','.join(chunk)])
        parts = split(dump)
        os.makedirs(os.path.dirname(cache_path(chunk[0])), exist_ok=True)
        for arg in chunk:
            text = parts.get(int(arg, 16))
            if text:
                open(cache_path(arg), 'w', encoding='utf-8').write(text)
                written += 1
        print(f'  batch {i // args.batch + 1}: {written}/{len(todo)} cached, {time.time() - t0:.0f} s', flush=True)
        time.sleep(2)   # let a waiting recon.py take the lock between batches


if __name__ == '__main__':
    main()
