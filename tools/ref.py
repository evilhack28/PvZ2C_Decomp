"""Original source of a game function in reference/source: ref.py <Class::method | mangled> [-l] [-n LINES] | --file <src.cpp> (which reference files hold a unit's functions) | --rebuild."""

import collections
import json
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import config

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), os.pardir))
TREE = os.path.join(ROOT, 'reference', 'source')
CACHE = os.path.join(config.BUILD, 'ref_index.json')
VERSION = 2
EXTS = ('.cpp', '.cc', '.c', '.h', '.hpp', '.inl', '.mm')
SKIP_DIRS = {'test', 'tests', 'unittest', 'unittests', 'jdk-source-code', '.git'}
KEYWORDS = {'if', 'for', 'while', 'switch', 'return', 'sizeof', 'catch', 'defined', 'else', 'do', 'case', 'delete', 'new',
            'throw', 'static_assert', 'decltype', 'alignof', '__attribute__', 'operator'}
DEF = re.compile(r'^[ \t]*(?:[A-Za-z_][\w:<>,*& \t]*?[\s*&])?((?:[A-Za-z_]\w*::)*~?[A-Za-z_]\w*)\s*\(')


def _files():
    for d, dirs, fs in os.walk(TREE):
        dirs[:] = [x for x in dirs if x.lower() not in SKIP_DIRS]
        for f in fs:
            if f.endswith(EXTS):
                yield os.path.join(d, f)


def build():
    """{last name component: [[qualified, path, line]]} for every function definition (a `(` line whose statement opens a `{`)."""
    idx = collections.defaultdict(list)
    for p in _files():
        try:
            lines = open(p, encoding='utf-8', errors='replace').read().splitlines()
        except OSError:
            continue
        rel = os.path.relpath(p, ROOT).replace(os.sep, '/')
        for i, line in enumerate(lines):
            m = DEF.match(line)
            if not m or line.lstrip().startswith(('#', '//', '*', '/*')):
                continue
            q = m.group(1)
            name = q.split('::')[-1].lstrip('~')
            if name in KEYWORDS or name.isupper():
                continue
            # the statement must reach `{` before any `;`
            tail = '\n'.join(lines[i:i + 8])[m.end():]
            brace, semi = tail.find('{'), tail.find(';')
            if brace < 0 or 0 <= semi < brace:
                continue
            close = tail.find(')')
            idx[name].append([q, rel, i + 1, tail[:close if 0 <= close < brace else brace][:240]])
    os.makedirs(config.BUILD, exist_ok=True)
    json.dump({'version': VERSION, 'idx': idx}, open(CACHE, 'w'))
    return idx


def load(rebuild=False):
    if not rebuild and os.path.exists(CACHE):
        saved = json.load(open(CACHE))
        if isinstance(saved, dict) and saved.get('version') == VERSION:
            return saved['idx']
    print('indexing reference/source once (cached in build/ref_index.json) ...', file=sys.stderr, flush=True)
    return build()


def demangle(names):
    filt = config.OBJDUMP.replace('objdump', 'c++filt')
    r = subprocess.run([filt], input='\n'.join(names), capture_output=True, text=True, encoding='utf-8', errors='replace')
    return r.stdout.splitlines()


def qualified(sym):
    """`EA::IO::File::Exists` from a mangled name or a Class::method."""
    if sym.startswith('_Z'):
        sym = demangle([sym])[0]
    depth, out = 0, ''
    for ch in sym:  # drop template args and the parameter list
        if ch in '<(':
            if ch == '(' and depth == 0:
                break
            depth += 1
        elif ch in '>)':
            depth -= 1
        elif depth == 0:
            out += ch
    return out.strip()


TYPE_WORDS = {'int', 'char', 'long', 'short', 'unsigned', 'signed', 'float', 'double', 'bool', 'void', 'wchar_t',
              'size_t', 'char16_t', 'char32_t', 'const', 'volatile', 'struct', 'class', 'enum', 'typename'}


def param_types(params):
    """[sorted type words per parameter] from `char const*, int` or `const char* pString, int n = 0`."""
    params = re.sub(r'<[^<>]*>|/\*.*?\*/', '', params.replace('\n', ' ')).strip()
    if params in ('', 'void'):
        return []
    out = []
    for p in params.split(','):
        p = p.split('=')[0]
        words = re.findall(r'[A-Za-z_]\w*', p)
        if len(words) > 1 and words[-1] not in TYPE_WORDS and not re.search(r'[*&]\s*$', p):
            words = words[:-1]  # the parameter name
        out.append(sorted(w.split('::')[-1] for w in words if w not in ('const', 'volatile', 'struct', 'class', 'typename')))
    return out


_TEXT = {}


def _declares(path, owner):
    """The file opens `namespace owner` / `class owner` / `struct owner`: a 1-part name match there is the right function."""
    if path not in _TEXT:
        _TEXT[path] = open(os.path.join(ROOT, path), encoding='utf-8', errors='replace').read()
    return re.search(r'\b(?:namespace|class|struct)\s+' + re.escape(owner) + r'\b', _TEXT[path]) is not None


def find(idx, sym):
    """[(score, qualified, path, line)]: score = name parts that agree, owner declared in the file, parameters, .cpp first."""
    full = demangle([sym])[0] if sym.startswith('_Z') else sym
    want = qualified(full).split('::')
    wparams = param_types(full[full.index('(') + 1:full.rindex(')')]) if '(' in full else None
    out = []
    for q, path, line, *rest in idx.get(want[-1].lstrip('~'), []):
        have = q.split('::')
        if have[-1] != want[-1]:
            continue
        k = 0
        while k < min(len(have), len(want)) and have[-1 - k] == want[-1 - k]:
            k += 1
        if k != len(have):  # a source prefix that disagrees with the query is a different function
            continue
        hp = param_types(rest[0]) if rest else None
        same = 0
        if wparams is not None and hp is not None:
            same = (len(hp) == len(wparams)) * (1 + sum(a == b for a, b in zip(hp, wparams)))
        owner = k >= 2 or len(want) < 2 or _declares(path, want[-2])
        out.append(((k, owner, same, path.endswith(('.cpp', '.cc', '.c', '.mm'))), q, path, line))
    return sorted(out, key=lambda x: (tuple(-v for v in x[0]), x[2], x[3]))


def body(path, line, cap):
    lines = open(os.path.join(ROOT, path), encoding='utf-8', errors='replace').read().splitlines()
    depth, seen, out = 0, False, []
    for ln in lines[line - 1:]:
        out.append(ln)
        code = re.sub(r'//.*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', '', ln)
        depth += code.count('{') - code.count('}')
        seen = seen or '{' in code
        if seen and depth <= 0:
            break
    more = len(out) - cap
    return '\n'.join(out[:cap]) + (f'\n... {more} more lines (-n {len(out)})' if more > 0 else '')


def show(idx, sym, cap, list_only):
    hits = find(idx, sym)
    if not hits:
        print(f'{qualified(sym)}: no definition in reference/source')
        return
    print(f'{qualified(sym)}: {len(hits)} definition(s), best first (score = name parts, owner, params, .cpp)')
    for k, q, path, line in hits[:12]:
        print(f'  {k[0]}{int(k[1])}{k[2]}{int(k[3])}  {path}:{line}  {q}')
    if not hits[0][0][1]:
        print(f'  (weak: no hit is in a file that declares {qualified(sym).split("::")[-2]})')
    if len(hits) > 12:
        print(f'  ... {len(hits) - 12} more')
    if not list_only:
        k, q, path, line = hits[0]
        print(f'\n--- {path}:{line}')
        print(body(path, line, cap))


def by_file(idx, src):
    units = json.load(open(os.path.join(ROOT, 'units.json')))['units']
    key = os.path.relpath(os.path.abspath(src), ROOT).replace(os.sep, '/')
    if key not in units:
        sys.exit(f'{key}: not in units.json')
    syms = [s for s, _ in units[key]['funcs']]
    files, miss = collections.Counter(), []
    for s, d in zip(syms, demangle(syms)):
        hits = find(idx, d)
        best = hits and hits[0][0]
        if hits and best[1]:
            files[hits[0][2]] += 1
        else:
            miss.append(qualified(d))
    print(f'{key}: {len(syms) - len(miss)}/{len(syms)} functions have a reference definition')
    for f, n in files.most_common(12):
        print(f'  {n:4d}  {f}')
    if miss:
        print(f'  none for {len(miss)}: ' + ', '.join(miss[:15]) + (' ...' if len(miss) > 15 else ''))


def main():
    a = sys.argv[1:]
    cap = 80
    if '-n' in a:
        i = a.index('-n')
        cap, a = int(a[i + 1]), a[:i] + a[i + 2:]
    flags = {x for x in a if x.startswith('-')}
    a = [x for x in a if not x.startswith('-')]
    idx = load('--rebuild' in flags)
    if '--file' in flags:
        for f in a:
            by_file(idx, f)
        return
    if not a:
        sys.exit(None if '--rebuild' in flags else __doc__)
    for s in a:
        show(idx, s, cap, '-l' in flags)


if __name__ == '__main__':
    main()
