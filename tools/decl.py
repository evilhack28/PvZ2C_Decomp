"""Compact header lookup: decl.py <Class> [name ...] | --find <regex> [--in include|src] (src = Decomp/<lib>/) (replaces grep/sed/cat on headers)."""

import argparse
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import config
from lib import hdrindex

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAX_LINES = 120


def _code(line):
    """The line without // comments, or '' if nothing but comment/blank."""
    return re.sub(r'//.*', '', line).rstrip()


def class_span(lines, cls):
    """(first, last) 0-based line indexes of cls's body in lines, or None."""
    head = re.compile(r'^\s*(?:template\s*<[^>]*>\s*)?(?:class|struct|union)\s+(?:\w+\s+)?' + re.escape(cls) + r'\b[^;]*$')
    for i, l in enumerate(lines):
        if not head.match(_code(l)):
            continue
        depth, seen = 0, False
        for j in range(i, len(lines)):
            c = _code(lines[j])
            depth += c.count('{') - c.count('}')
            seen = seen or '{' in c
            if seen and depth <= 0:
                return i, j
            if not seen and ';' in c:
                break
    return None


def strip_block_comments(lines):
    out, inside = [], False
    for l in lines:
        s = l
        if inside:
            if '*/' in s:
                s, inside = s.split('*/', 1)[1], False
            else:
                out.append('')
                continue
        while '/*' in s:
            a, b = s.split('/*', 1)
            if '*/' in b:
                s = a + b.split('*/', 1)[1]
            else:
                s, inside = a, True
        out.append(s)
    return out


def show_class(cls, names):
    hdr = hdrindex.header_of(cls.split('::')[-1])
    if not hdr:
        sys.exit(f'{cls}: no header in include/ defines it')
    path = os.path.join(ROOT, hdr)
    raw = open(path, encoding='utf-8', errors='replace').read().splitlines()
    lines = strip_block_comments(raw)
    span = None
    for part in cls.split('::')[-1:]:
        span = class_span(lines, part)
    if not span:
        sys.exit(f'{cls}: not found in {hdr}')
    a, b = span
    print(f'{hdr}:{a + 1}-{b + 1}')
    shown = 0
    for i in range(a, b + 1):
        c = _code(lines[i])
        if not c.strip():
            continue
        if names and i not in (a, b) and not any(re.search(r'\b' + re.escape(n) + r'\b', c) for n in names):
            continue
        print(f'{i + 1:5} {c.strip()}')
        shown += 1
        if shown >= MAX_LINES:
            print(f'  ... cut at {MAX_LINES} lines: pass member names, or Read {hdr} with offset/limit')
            break


def find(pattern, where):
    try:
        rx = re.compile(pattern)
    except re.error as e:
        # `Foo(` and the like: search the text as typed
        print(f'(not a regex: {e}; searching the plain text)')
        rx = re.compile(re.escape(pattern))
    base = config.SRC if where == 'src' else os.path.join(ROOT, where)
    hits = 0
    for d, _, fs in os.walk(base):
        for f in sorted(fs):
            if not f.endswith(('.h', '.hpp', '.cpp', '.c', '.inl')):
                continue
            p = os.path.join(d, f)
            for n, l in enumerate(open(p, encoding='utf-8', errors='replace'), 1):
                if rx.search(l):
                    print(f'{os.path.relpath(p, ROOT).replace(os.sep, "/")}:{n}: {l.strip()[:160]}')
                    hits += 1
                    if hits >= 40:
                        print('  ... 40 hits shown: narrow the pattern')
                        return
    if not hits:
        print('no hits')


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('cls', nargs='?', help='class name (Outer::Inner allowed)')
    ap.add_argument('names', nargs='*', help='only lines naming these members')
    ap.add_argument('--find', help='regex search, max 40 hits, 160 chars a line')
    ap.add_argument('--in', dest='where', default='include', help='folder for --find (include or src)')
    args = ap.parse_args()
    if args.find:
        find(args.find, args.where)
    elif args.cls:
        show_class(args.cls, args.names)
    else:
        ap.print_help()


if __name__ == '__main__':
    main()
