#!/usr/bin/env python3
"""Hill-climb permuter: mutate one function's source, recompile, keep what scores best vs the game."""

import argparse
import concurrent.futures as cf
import os
import random
import re
import sys
import time
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

from lib import asmdiff
import config
from lib import fastcc
import wd
from lib.pvzelf import Elf

FLIP = {'<': '>', '>': '<', '<=': '>=', '>=': '<='}
ATOM = re.compile(r'^[\w.:]+(\(.*\))?$|^\(.*\)$', re.S)


def mask(s):
    """Blank string/char literals so operators inside them are ignored."""
    out, i = list(s), 0
    while i < len(s):
        if s[i] in '"\'':
            q, j = s[i], i + 1
            while j < len(s) and s[j] != q:
                j += 2 if s[j] == '\\' else 1
            for k in range(i + 1, min(j, len(s))):
                out[k] = ' '
            i = j
        i += 1
    return ''.join(out)


def operand_end(m, k):
    """True if m[k] ends an operand (so a following +/- is binary)."""
    return k >= 0 and (m[k].isalnum() or m[k] in '_)].')


def left_extent(m, i, mode):
    d, j = 0, i - 1
    while j >= 0:
        c = m[j]
        if c in ')]':
            d += 1
        elif c in '([':
            if d == 0:
                return j + 1
            d -= 1
        elif d == 0:
            if c in ',;?{}':
                return j + 1
            if c == ':' and m[j - 1:j] != ':' and m[j + 1:j + 2] != ':':
                return j + 1
            if c in '&|' and m[j - 1:j] == c:
                return j + 1
            if c == '=':
                return j + 1
            if c in '<>' and m[j + 1:j + 2] != '>' and m[j - 1:j] != '-':
                if not (c == '>' and m[j - 1:j] == '-'):
                    return j + 1
            if c in '+-' and operand_end(m, next((k for k in range(j - 1, -1, -1) if not m[k].isspace()), -1)):
                if mode == 'add':
                    return None
                return j + 1
            if c in '*/%' and mode == 'mul':
                pass
            if c == '!' and m[j + 1:j + 2] != '=':
                pass
        j -= 1
    return 0


def right_extent(m, i, mode):
    d, j = 0, i
    while j < len(m):
        c = m[j]
        if c in '([':
            d += 1
        elif c in ')]':
            if d == 0:
                return j
            d -= 1
        elif d == 0:
            if c in ',;?{}':
                return j
            if c == ':' and m[j + 1:j + 2] != ':' and m[j - 1:j] != ':':
                return j
            if c in '&|' and m[j + 1:j + 2] == c:
                return j
            if c in '=<>' and not (c == '>' and m[j - 1:j] == '-'):
                return j
            if c == '!' and m[j + 1:j + 2] == '=':
                return j
            if c in '+-' and operand_end(m, next((k for k in range(j - 1, -1, -1) if not m[k].isspace()), -1)):
                return j
            if c in '*/%' and mode in ('mul', 'add') and (mode == 'mul' or False):
                return j
        j += 1
    return len(m)


def wrap(t):
    t = t.strip()
    return t if ATOM.match(t) and t.count('(') == t.count(')') else f'({t})'


def swap_at(s, m, i, oplen, mode):
    lo = left_extent(m, i, mode)
    if lo is None:
        return None
    hi = right_extent(m, i + oplen, mode)
    left, right = s[lo:i].strip(), s[i + oplen:hi].strip()
    if not left or not right or left.startswith('return') or left[0] in '!~':
        return None
    return lo, hi, left, right


def m_cmp(s, rng):
    m = mask(s)
    hits = [x for x in re.finditer(r'\s(<=|>=|<|>)\s', m)]
    if not hits:
        return None
    x = rng.choice(hits)
    op = x.group(1)
    r = swap_at(s, m, x.start(1), len(op), 'cmp')
    if not r:
        return None
    lo, hi, left, right = r
    return s[:lo] + f'{right} {FLIP[op]} {left}' + s[hi:]


def m_commute(s, rng):
    m = mask(s)
    hits = [x for x in re.finditer(r'\s(\*|\+|==|!=)\s', m)]
    if not hits:
        return None
    x = rng.choice(hits)
    op = x.group(1)
    mode = {'*': 'mul', '+': 'add'}.get(op, 'cmp')
    r = swap_at(s, m, x.start(1), len(op), mode)
    if not r:
        return None
    lo, hi, left, right = r
    lead = s[lo:i_first_nonspace(s, lo)]
    return s[:lo] + lead + f'{wrap(right)} {op} {wrap(left)}' + s[hi:]


def i_first_nonspace(s, lo):
    k = lo
    while k < len(s) and s[k].isspace():
        k += 1
    return k


def block_end(m, i):
    d = 0
    for k in range(i, len(m)):
        if m[k] == '{':
            d += 1
        elif m[k] == '}':
            d -= 1
            if d == 0:
                return k
    return None


def m_ifelse(s, rng):
    m = mask(s)
    hits = list(re.finditer(r'\bif \(', m))
    rng.shuffle(hits)
    for x in hits:
        p, d = x.end() - 1, 0
        for k in range(p, len(m)):
            d += m[k] == '('
            d -= m[k] == ')'
            if d == 0:
                break
        cond = s[p + 1:k]
        b = re.compile(r'\s*\{').match(m, k + 1)
        if not b:
            continue
        b1 = m.index('{', k)
        e1 = block_end(m, b1)
        e = re.compile(r'\s*else\s*\{').match(m, e1 + 1) if e1 else None
        if not e:
            continue
        b2 = m.index('{', e1)
        e2 = block_end(m, b2)
        if not e2:
            continue
        then, els = s[b1:e1 + 1], s[b2:e2 + 1]
        c = cond[2:-1] if cond.startswith('!(') and cond.endswith(')') else f'!({cond})'
        return s[:x.start()] + f'if ({c}) ' + els + ' else ' + then + s[e2 + 1:]
    return None


def pure(t):
    return not re.search(r'\w\s*\(|->|\[|\+\+|--|=', t.replace('==', '').replace('!=', '').replace('<=', '').replace('>=', ''))


def m_andor(s, rng):
    m = mask(s)
    hits = list(re.finditer(r'(&&|\|\|)', m))
    rng.shuffle(hits)
    for x in hits:
        i = x.start()
        lo = left_extent(m, i, 'cmp')
        hi = right_extent(m, i + 2, 'cmp')
        if lo is None:
            continue
        # extents stop at the same logical op, so only single-op conditions qualify
        left, right = s[lo:i].strip(), s[i + 2:hi].strip()
        if not left or not right or not pure(left) or not pure(right):
            continue
        return s[:lo] + f'{right} {x.group(1)} {left}' + s[hi:]
    return None


def m_incr(s, rng):
    hits = list(re.finditer(r'\b(\w+)\+\+|\+\+(\w+)\b', s))
    if not hits:
        return None
    x = rng.choice(hits)
    n = x.group(1) or x.group(2)
    tail = s[x.end():x.end() + 1]
    if tail not in ')' and tail != ';':
        return None
    return s[:x.start()] + (f'++{n}' if x.group(1) else f'{n}++') + s[x.end():]


def m_declswap(s, rng):
    lines = s.split('\n')
    pat = re.compile(r'^\s+[\w:<>*& ]+\s+(\w+)\s*=\s*(.+);\s*$')
    idx = [k for k in range(len(lines) - 1) if pat.match(lines[k]) and pat.match(lines[k + 1])]
    rng.shuffle(idx)
    for k in idx:
        a, b = pat.match(lines[k]), pat.match(lines[k + 1])
        if pure(a.group(2)) and pure(b.group(2)) and not re.search(rf'\b{a.group(1)}\b', b.group(2)) \
                and not re.search(rf'\b{b.group(1)}\b', a.group(2)):
            lines[k], lines[k + 1] = lines[k + 1], lines[k]
            return '\n'.join(lines)
    return None


def m_inline(s, rng):
    lines = s.split('\n')
    pat = re.compile(r'^(\s+)(float|int|double|size_t|bool|auto)\s+(\w+)\s*=\s*(.+);\s*$')
    idx = [k for k in range(len(lines)) if pat.match(lines[k])]
    rng.shuffle(idx)
    for k in idx:
        g = pat.match(lines[k])
        name, expr = g.group(3), g.group(4)
        uses = [j for j in range(len(lines)) if j != k and re.search(rf'\b{name}\b', lines[j])]
        if len(uses) == 1 and uses[0] == k + 1 and pure(expr):
            lines[k + 1] = re.sub(rf'\b{name}\b', f'({expr})' if not ATOM.match(expr) else expr, lines[k + 1])
            del lines[k]
            return '\n'.join(lines)
    return None


def m_temp(s, rng):
    lines = s.split('\n')
    pat = re.compile(r'\(([\w .*/+-]*[*/+-][\w .*/+-]*)\)')
    idx = [k for k in range(len(lines)) if lines[k].strip().startswith(('i_g->', 'return', 'float', 'int')) and pat.search(lines[k])]
    rng.shuffle(idx)
    for k in idx:
        x = pat.search(lines[k])
        e = x.group(1)
        if not pure(e) or re.search(r'\bm_|\bthis\b', e):
            continue
        ind = re.match(r'\s*', lines[k]).group(0)
        n = f't{rng.randrange(1000)}'
        lines[k] = lines[k][:x.start()] + n + lines[k][x.end():]
        lines.insert(k, f'{ind}auto {n} = {e};')
        return '\n'.join(lines)
    return None


def _decl_at(lines, k, name, expr, kind):
    ind = re.match(r'\s*', lines[k]).group(0)
    lines.insert(k, f'{ind}{kind} {name} = {expr};')


def m_hoist(s, rng):
    """Cache a repeated or pre-call member/getter read in a local, declared before the first use."""
    lines = s.split('\n')
    body = [k for k in range(1, len(lines)) if lines[k].strip() not in ('{', '}')]
    cands = set(re.findall(r'\b(m_\w+|Get\w+\(\))', '\n'.join(lines)))
    cands = [c for c in cands if not re.search(rf'\b{re.escape(c)}\s*(=|\+=|-=|\+\+|--)(?!=)', s)]
    rng.shuffle(cands)
    for c in cands:
        uses = [k for k in body if c in lines[k] and not re.match(r'\s*(auto|float|int|bool)\s+h\d+\s*=', lines[k])]
        if not uses:
            continue
        n = f'h{rng.randrange(1000)}'
        at = uses[0] if rng.random() < 0.6 else body[0]
        for k in uses:
            lines[k] = lines[k].replace(c, n)
        _decl_at(lines, at, n, c, 'auto')
        return '\n'.join(lines)
    return None


def m_negsplit(s, rng):
    """`!(A == B)` / `!f(x)` -> named bool first, so the temporary dies before the negation."""
    lines = s.split('\n')
    pat = re.compile(r'!\(([^()]*(?:\([^()]*\)[^()]*)*)\)')
    idx = [k for k in range(len(lines)) if pat.search(lines[k]) and lines[k].strip().startswith(('return', 'result', 'if'))]
    rng.shuffle(idx)
    for k in idx:
        x = pat.search(lines[k])
        n = f'b{rng.randrange(1000)}'
        lines[k] = lines[k][:x.start()] + '!' + n + lines[k][x.end():]
        _decl_at(lines, k, n, x.group(1), 'bool')
        return '\n'.join(lines)
    return None


def m_retsplit(s, rng):
    """`return EXPR;` -> `auto r = EXPR; return r;`."""
    lines = s.split('\n')
    idx = [k for k, l in enumerate(lines) if re.match(r'\s*return\s+[^;]+;\s*$', l)]
    rng.shuffle(idx)
    for k in idx:
        g = re.match(r'(\s*)return\s+([^;]+);', lines[k])
        n = f'r{rng.randrange(1000)}'
        lines[k] = f'{g.group(1)}return {n};'
        _decl_at(lines, k, n, g.group(2), 'auto')
        return '\n'.join(lines)
    return None


def m_earlyret(s, rng):
    """`if (!C) { ... return X; } return Y;` <-> `if (C) return Y; ... return X;` for the simple 2-exit shape."""
    m = re.search(r'\n(\s*)if \(([^\n]*)\)\n\1\{\n((?:\1\t[^\n]*\n)+)\1\}\n\n?\1return ([^;]+);', s)
    if not m:
        return None
    ind, cond, inner, tail = m.groups()
    ret = re.search(rf'\n{ind}\treturn ([^;]+);\s*$', '\n' + inner.rstrip('\n'))
    if not ret:
        return None
    neg = cond[1:] if cond.startswith('!') and cond.count('(') == cond.count(')') else f'!({cond})'
    dedent = '\n'.join(l[len(ind) + 1:] if l.startswith(ind + '\t') else l for l in inner.rstrip('\n').split('\n'))
    out = f'\n{ind}if ({neg})\n{ind}\treturn {tail};\n\n' + '\n'.join(ind + l for l in dedent.split('\n')) + '\n'
    return s[:m.start()] + out + s[m.end():]


MUTATORS = [m_cmp, m_cmp, m_commute, m_commute, m_ifelse, m_andor, m_incr, m_declswap, m_inline, m_temp,
            m_hoist, m_hoist, m_negsplit, m_retsplit, m_earlyret]


def mutate(fn, rng):
    for _ in range(20):
        out = fn
        for _ in range(rng.choice([1, 1, 1, 2, 2, 3])):
            r = rng.choice(MUTATORS)(out, rng)
            if r and r != out:
                out = r
        if out != fn:
            return out
    return None


def find_fn(text, cls, method):
    pat = re.compile(rf'^(?:[^\s/#][^\n]*\b)?{re.escape(cls)}::{re.escape(method)}\s*\(', re.M)
    x = pat.search(text)
    if not x:
        return None
    end = re.compile(r'\n\}\r?\n').search(text, x.start())
    return (x.start(), end.end()) if end else None


def _skip(s, i):
    """Index past a string, char literal or comment starting at i (i itself if none starts there)."""
    c = s[i]
    if c in '"\'':
        j = i + 1
        while j < len(s) and s[j] != c:
            j += 2 if s[j] == '\\' else 1
        return j + 1
    if s.startswith('//', i):
        j = s.find('\n', i)
        return len(s) if j < 0 else j
    if s.startswith('/*', i):
        j = s.find('*/', i + 2)
        return len(s) if j < 0 else j + 2
    return i


def _block_end(s, i):
    """Index past the {...} block opening at s[i]."""
    depth = 0
    while i < len(s):
        j = _skip(s, i)
        if j != i:
            i = j
            continue
        if s[i] == '{':
            depth += 1
        elif s[i] == '}':
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1
    return len(s)


_CLONE_NO = re.compile(r'(\.(?:isra|constprop|part|cold))\.\d+')
_MACRO_LINE = re.compile(r'[A-Z_][A-Z0-9_]*\s*\(.*\)\s*$')
_KEEP_HEAD = re.compile(r'^\s*(namespace|class|struct|union|enum|extern|template|typedef|using)\b')


def _def_name(flat):
    """The unqualified name a definition head declares (`Board::Get` -> `Get`)."""
    return (flat[:flat.index('(')].split() or [''])[-1].rpartition('::')[2]


def strip_bodies(s, keep=frozenset(), defs=None):
    """Top-level member function definitions dropped, free ones turned into declarations; names in `keep` and everything else kept.
    `defs` (a list) collects (name, body) of every function definition seen."""
    out, i, n = [], 0, len(s)
    while i < n:
        if s[i].isspace():
            out.append(s[i])
            i += 1
            continue
        j = _skip(s, i)
        if j != i:
            out.append(s[i:j])
            i = j
            continue
        if s[i] == '#':
            j = i
            while True:
                k = s.find('\n', j)
                if k < 0:
                    k = n
                    break
                if s[k - 1] != '\\' and not (s[k - 1] == '\r' and s[k - 2] == '\\'):
                    break
                j = k + 1
            out.append(s[i:k])
            i = k
            continue
        # one construct: up to a top-level ';' or through a {...} block
        start, j, paren = i, i, 0
        while j < n:
            k = _skip(s, j)
            if k != j:
                j = k
                continue
            c = s[j]
            if c in '([':
                paren += 1
            elif c in ')]':
                paren -= 1
            elif paren == 0 and c in ';{':
                break
            elif paren == 0 and c == '\n' and _MACRO_LINE.match(s, start, j):
                break               # a `MACRO(x)` line with no ';' is a construct of its own
            j += 1
        if j < n and s[j] == '\n':
            out.append(s[start:j])
            i = j
            continue
        if j >= n or s[j] == ';':
            out.append(s[start:j + 1])
            i = j + 1
            continue
        head, end = s[start:j], _block_end(s, j)
        flat = re.sub(r'//[^\n]*|/\*.*?\*/', ' ', head, flags=re.S)
        if defs is not None and '(' in flat and not _KEEP_HEAD.match(flat):
            defs.append((_def_name(flat), s[j:end]))
        if _KEEP_HEAD.match(flat) or '(' not in flat or re.search(r'=\s*$', flat) or _def_name(flat) in keep:
            out.append(s[start:end])
        elif '::' in (flat[:flat.index('(')].split() or [''])[-1]:
            out.append('\n' * s.count('\n', start, end))
        else:
            out.append(head.rstrip() + ';' + '\n' * s.count('\n', j, end))
        i = end
    return ''.join(out)


_CALL = re.compile(r'\b([A-Za-z_]\w*)\s*\(')


def focus_text(text, names):
    """text with only the definitions of `names` and of everything they call (by name, transitively) kept whole."""
    defs = []
    strip_bodies(text, defs=defs)
    keep, todo = set(), set(names)
    while todo:
        keep |= todo
        todo = {c for name, body in defs if name in todo for c in _CALL.findall(body)} - keep
    return strip_bodies(text, frozenset(keep))


def fast_text(text, a, b):
    """(pre, post) around text[a:b] with every other function body stripped, for quick scoring."""
    return strip_bodies(text[:a]), strip_bodies(text[b:])


def fast_ok(src_dir, stem, text, a, b, enc, orig, mangled, build_dir, full):
    """(pre, post) when the stripped file compiles orig to exactly the listing the full file gives, else None."""
    if full is None:
        return None
    pre, post = fast_text(text, a, b)
    got = evaluate((src_dir, stem, 'fastbase', pre + enc(orig) + post, mangled, build_dir))
    # a clone's number (.isra.3 vs .isra.18) counts the functions before it, which the stripped file lacks
    norm = lambda rows: [(m, _CLONE_NO.sub(r'\1', o)) for m, o in rows or []]
    return (pre, post) if got is not None and norm(got) == norm(full) else None


def cached_listing(source, mangled):
    """The function's listing from the shared object of the file as it is on disk (rebuilt only if stale)."""
    obj, _err = fastcc.compile_file(source, pch=True)
    return asmdiff.listing(Elf(obj), mangled) if obj else None


def confirm(ex, game, jobs):
    """Full-file rank of each (tag, full text) job, in order."""
    return [rank(game, r) for r in ex.map(evaluate, jobs)]


def evaluate(job):
    src_dir, stem, tag, full, mangled, build_dir = job
    # one object name per function, so runs on different functions can go side by side
    obj = os.path.join(build_dir, f'pm{zlib.crc32(mangled.encode()):08x}_{tag}.o')
    done, _err = fastcc.compile_text(os.path.join(src_dir, f'{stem}.cpp'), full, obj)
    if done is None:
        return None
    return asmdiff.listing(Elf(obj), mangled)


def rank(game, ours):
    if ours is None:
        return (-1, 0)
    same, total, _ = asmdiff.compare(game, ours)
    return (same - abs(len(game) - len(ours)), -abs(len(game) - len(ours)))


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('cls')
    ap.add_argument('method')
    ap.add_argument('--symbol', help='mangled name when Class/method is ambiguous')
    ap.add_argument('--jobs', type=int, default=12)
    ap.add_argument('--minutes', type=float, default=2)
    ap.add_argument('--variants', help='file of whole-function variants split by ===== lines; just score them')
    ap.add_argument('--seed', type=int, default=None)
    ap.add_argument('--apply', action='store_true', help='write the best variant into the source file')
    ap.add_argument('--file', help='source file, when units.json names a same-named stub')
    args = ap.parse_args()

    if args.variants and not os.path.isfile(args.variants):
        sys.exit(f'no variants file {args.variants} (in bash write C:/... with forward slashes)')
    # an overload is found by the variant's own first line
    head = open(args.variants, encoding='utf-8').read().split('\n', 1)[0].strip() if args.variants else ''
    mangled, source = wd.resolve(args.symbol or args.cls, None if args.symbol else args.method,
                                 wd.find_source(args.file) if args.file else None, hint=head or None)
    text = open(source, encoding='utf-8', newline='').read()
    close = re.compile(r'\n\}\r?\n').search(text, text.index(head)) if head and head in text else None
    if close:
        a, b = text.index(head), close.end()
    else:
        found = find_fn(text, args.cls, args.method)
        if found:
            a, b = found
        elif args.variants:
            # body was removed after a miss: score the variants appended to the file
            text += '' if text.endswith('\n') else '\n'
            a = b = len(text)
            # inside a file-wide `namespace X {`, before its closing brace
            if re.search(r'^namespace\s+\w+\s*\{?\s*$', text, re.M):
                last = list(re.finditer(r'^\}[^\n]*\n', text, re.M))
                a = b = last[-1].start() if last else a
            print(f'{args.cls}::{args.method} has no body in {os.path.relpath(source)}; variants are appended for scoring')
        else:
            sys.exit(f'no definition of {args.cls}::{args.method} in the source (--variants can score bodies that are not written yet)')
    crlf = '\r\n' in text
    orig = text[a:b].replace('\r\n', '\n')
    enc = (lambda t: t.replace('\n', '\r\n')) if crlf else (lambda t: t)
    game = asmdiff.listing(Elf(config.TARGET_LIB), mangled)
    src_dir, stem = os.path.dirname(source), os.path.splitext(os.path.basename(source))[0]
    build_dir = os.path.join(config.BUILD, 'pm')
    os.makedirs(build_dir, exist_ok=True)
    rng = random.Random(args.seed)

    def job(tag, fn):
        return (src_dir, stem, tag, text[:a] + enc(fn) + text[b:], mangled, build_dir)

    ours = cached_listing(source, mangled) or evaluate(job('base', orig))
    base = rank(game, ours)
    pool = {orig: base}
    print(f'{mangled}: baseline score {base[0]} of {len(game)}', flush=True)
    if args.variants:
        parts = [v.strip('\n') + '\n' for v in open(args.variants, encoding='utf-8').read().split('\n=====\n')]
        with cf.ThreadPoolExecutor(args.jobs) as ex:
            res = list(ex.map(evaluate, [job(f'v{i}', v) for i, v in enumerate(parts)]))
        scores = [rank(game, r) for r in res]
        for i, sc in enumerate(scores):
            full = '  <- full score, confirm with wd.py' if sc[0] == len(game) and sc[1] == 0 else ''
            print(f'variant {i}: {sc[0]}/{len(game)}{full}')
        i = max(range(len(parts)), key=lambda k: scores[k])
        print(f'best: variant {i} ({scores[i][0]}/{len(game)}, baseline {base[0]})')
        if args.apply and scores[i] > base:
            sep = '\n' if a == b else ''
            open(source, 'w', encoding='utf-8', newline='').write(text[:a] + enc(sep + parts[i]) + text[b:])
            print('applied to', source)
        return
    fast = fast_ok(src_dir, stem, text, a, b, enc, orig, mangled, build_dir, ours)
    if fast:
        print('scoring on a stripped copy of the file, confirming the best on the full one', flush=True)

    def sjob(tag, fn):
        return (src_dir, stem, tag, fast[0] + enc(fn) + fast[1], mangled, build_dir) if fast else job(tag, fn)
    best, seen, gen, deadline = orig, {orig}, 0, time.time() + args.minutes * 60
    with cf.ThreadPoolExecutor(args.jobs) as ex:
        while time.time() < deadline and pool[best][0] < len(game):
            gen += 1
            ranked = sorted(pool, key=lambda k: pool[k], reverse=True)[:6]
            batch, tries = [], 0
            while len(batch) < args.jobs and tries < 400:
                tries += 1
                parent = ranked[min(int(rng.expovariate(1.2)), len(ranked) - 1)]
                child = mutate(parent, rng)
                if child and child not in seen:
                    seen.add(child)
                    batch.append(child)
            if not batch:
                print('search space exhausted', flush=True)
                break
            results = list(ex.map(evaluate, [sjob(f'{gen}_{i}', c) for i, c in enumerate(batch)]))
            for c, r in zip(batch, results):
                sc = rank(game, r)
                if sc[0] >= 0 and (len(pool) < 6 or sc >= min(pool.values())):
                    pool[c] = sc
            for k in sorted(pool, key=lambda k: pool[k], reverse=True)[6:]:
                del pool[k]
            top = max(pool, key=lambda k: pool[k])
            if pool[top] > pool[best]:
                best = top
                print(f'gen {gen}: {pool[best][0]}/{len(game)}', flush=True)
            elif gen % 10 == 0:
                print(f'gen {gen}: still {pool[best][0]}/{len(game)}  ({len(seen)} tried)', flush=True)
        if fast:
            top = [k for k in sorted(pool, key=lambda k: pool[k], reverse=True) if k != orig]
            pool = {orig: base, **dict(zip(top, confirm(ex, game, [job(f'c{i}', c) for i, c in enumerate(top)])))}
            best = max(pool, key=lambda k: pool[k])

    out = os.path.join(build_dir, f'{args.cls}_{args.method}.best.cpp')
    open(out, 'w', encoding='utf-8', newline='').write(best)
    print(f'best {pool[best][0]}/{len(game)} (baseline {base[0]}) -> {out}')
    if args.apply and pool[best] > base:
        open(source, 'w', encoding='utf-8', newline='').write(text[:a] + enc(best) + text[b:])
        print('applied to', source)


if __name__ == '__main__':
    main()
