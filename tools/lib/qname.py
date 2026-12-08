"""Class names with namespaces: `ImageFont` -> `Sexy::ImageFont` from the game symbols, and the mangled forms of either."""

import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

import config


def parts(cls):
    return [p for p in cls.split('::') if p]


def bare(cls):
    """Last component: what headers and hdrindex key on."""
    return parts(cls)[-1]


def tag(cls):
    """Length-prefixed components: `4Sexy9ImageFont` (the inside of an _ZN...E name)."""
    return ''.join(f'{len(p)}{p}' for p in parts(cls))


def nested(cls):
    """The mangled type name: `9ImageFont` or `N4Sexy9ImageFontE`."""
    p = parts(cls)
    return tag(cls) if len(p) == 1 else f'N{tag(cls)}E'


def vtable(cls):
    return '_ZTV' + nested(cls)


def _split(name, i):
    """Components of a nested name starting at name[i] (just after the N), up to the E."""
    out = []
    while i < len(name) and name[i].isdigit():
        m = re.match(r'\d+', name[i:])
        n = int(m.group())
        i += m.end()
        out.append(name[i:i + n])
        i += n
    return out


def scope_of(sym):
    """`Sexy::ImageFont` from `_ZN4Sexy9ImageFontD2Ev`: the name components before the first non-name part."""
    m = re.match(r'_ZNK?', sym)
    return '::'.join(_split(sym, m.end())) if m else ''


def static_init(cls, elf=None):
    """Mangled StaticClassInit of a reflected class, namespace looked up when cls is bare."""
    return f'_ZN{tag(qualify(cls, elf))}15StaticClassInitEv'


def qualify(cls, elf=None):
    """cls with its namespace as the game spells it; cls unchanged if it is global, already qualified or unknown."""
    if '::' in cls:
        return cls
    if elf is None:
        from lib.pvzelf import Elf
        elf = Elf(config.TARGET_LIB)
    t = f'{len(cls)}{cls}'
    seen = collections.Counter()
    for n, *_ in elf.symbols():
        if t not in n:
            continue
        if n.startswith((f'_ZN{t}', f'_ZTV{t}', f'_ZTI{t}', f'_ZNK{t}')):
            return cls
        m = re.match(r'_Z(?:TV|TI|TS)?NK?', n)
        if not m:
            continue
        comps = _split(n, m.end())
        if cls in comps[1:]:
            seen[tuple(comps[:comps.index(cls)])] += 1
    return '::'.join(seen.most_common(1)[0][0] + (cls,)) if seen else cls


def clean(token):
    """A typed symbol with paste debris dropped: quotes, a trailing CR, `*`, `,` or `()`."""
    t = token.strip().strip('\'"`').rstrip('*,;')
    return t[:-2] if t.endswith('()') else t


def near(names, token, limit=8):
    """Game names holding every identifier in `token` (Class::method, a bare name, a mistyped mangled name), shortest first."""
    words = [w for w in re.findall(r'[A-Za-z_]\w*', token.split('(')[0]) if not w.startswith('_Z')]
    tags = [f'{len(w)}{w}' for w in words]
    if not words and token.startswith('_Z'):
        # a mangled name with a wrong <length>: its identifiers without the counts or the parameter codes
        runs = (re.sub(r'(?<=[a-z])E[A-Za-z_]*$', '', w) for w in re.findall(r'\d+([A-Za-z_]+)', token))
        tags = [w for w in runs if len(w) > 2][:3]
    if not tags:
        return []
    names = list(names)
    hits = {n for n in names if all(x in n for x in tags)}
    if not hits and words:
        # a partly typed name (`SWDrawShap`): plain substrings
        hits = {n for n in names if all(w in n for w in words)}
    return sorted(hits, key=len)[:limit]
