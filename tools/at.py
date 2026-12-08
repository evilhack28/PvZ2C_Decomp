"""What is at a game address: at.py <0xADDR | symbol>... [-n BYTES] -- section, owning symbol, string (utf-8/16/32), hex, pointer target, int/float."""

import bisect
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import config
from lib.pvzelf import Elf

SHT_NOBITS = 8


def section_at(elf, va):
    for s in elf._sh:
        if s[2] and s[2] <= va < s[2] + s[4]:
            return s
    return None


def section_name(elf, s):
    return s[-1] if isinstance(s[-1], str) else '?'


class Syms:
    def __init__(self, elf):
        rows = sorted((v, s, n) for n, v, s, sh, t in elf.symbols() if sh and v)
        self.rows, self.keys = rows, [r[0] for r in rows]
        self.by_name = {n: (v, s) for v, s, n in rows}

    def owner(self, va):
        """(name, offset) of the symbol whose [value, value+size) holds va, or the nearest one below."""
        i = bisect.bisect_right(self.keys, va) - 1
        best = None
        while i >= 0 and self.keys[i] > va - (1 << 20):
            v, s, n = self.rows[i]
            if v <= va < v + max(s, 1):
                return n, va - v
            best = best or (n, va - v)
            if s == 0:
                i -= 1
                continue
            break
        return best and (best[0] + ' (nearest below)', best[1])

    def exact(self, va):
        i = bisect.bisect_left(self.keys, va)
        return [self.rows[j][2] for j in range(i, min(i + 4, len(self.rows))) if self.keys[j] == va]


def text(raw, width):
    """The string raw starts with, read as `width`-byte characters, if it looks like text."""
    out = []
    for k in range(0, len(raw) - width + 1, width):
        c = int.from_bytes(raw[k:k + width], 'little')
        if c == 0:
            break
        if not (c in (9, 10, 13) or 32 <= c < 0xD800 or 0xE000 <= c < 0x110000):
            return None
        out.append(chr(c))
    s = ''.join(out)
    return s if len(s) >= 2 and sum(ch.isprintable() or ch in '\t\n\r' for ch in s) == len(s) else None


def show(elf, syms, dyn, arg, n):
    va = 0
    for part in arg.split('+'):
        if part.lower().startswith('0x') or part.isdigit():
            try:
                va += int(part, 0)
            except ValueError:
                print(f'{arg}: {part} is not a number (0x hex or decimal)')
                return
        elif part in syms.by_name:
            va += syms.by_name[part][0]
            if part == arg:
                n = max(n, min(syms.by_name[part][1], 256))
        else:
            print(f'{arg}: no such address or symbol ({part})')
            return
    sec = section_at(elf, va)
    if sec is None:
        print(f'{va:#x}: outside every section')
        return
    own = syms.owner(va)
    print(f'{va:#x}  {section_name(elf, sec)}' + (f'  in {own[0]}+{own[1]:#x}' if own and own[1] else f'  = {own[0]}' if own else ''))
    if sec[1] == SHT_NOBITS:
        print('  (.bss: zero in the file, written at run time)')
        return
    raw = bytes(elf.read_at(va, n) or b'')
    long = bytes(elf.read_at(va, 1024) or b'')
    end = long.find(b'\0')
    u8 = long[:end if end >= 0 else len(long)].decode('utf-8', 'replace')
    for tag, s in (('utf-8 ', u8 if len(u8) >= 2 and '�' not in u8 and all(c.isprintable() or c in '\t\n\r' for c in u8) else None),
                   ('utf-16', text(long, 2)), ('utf-32', text(long, 4))):
        if s:
            print(f'  {tag} {s!r}')
    print('  hex    ' + ' '.join(raw[i:i + 8].hex() for i in range(0, min(len(raw), 32), 8)) + (' ...' if len(raw) > 32 else ''))
    # every 8-byte word that is a pointer: what the loader writes (relocation) or what the file holds
    words = []
    for off in range(0, len(raw) - 7, 8):
        q = int.from_bytes(raw[off:off + 8], 'little')
        rel = dyn.get(va + off)
        if rel:
            tgt = rel[0] or (syms.exact(rel[2]) or [f'{rel[2]:#x}'])[0]
            words.append(f'  +{off:#05x} -> {tgt}' + (f' + {rel[2]:#x}' if rel[0] and rel[2] else ''))
        elif q and syms.exact(q):
            words.append(f'  +{off:#05x} -> {", ".join(syms.exact(q))}')
    print('\n'.join(words[:40]) + (f'\n  ... {len(words) - 40} more' if len(words) > 40 else '') if words else '', end='\n' if words else '')
    if len(raw) >= 4:
        i32, f32 = struct.unpack('<i', raw[:4])[0], struct.unpack('<f', raw[:4])[0]
        line = f'  int    {i32}  float {f32:g}'
        if len(raw) >= 8:
            line += f'  double {struct.unpack("<d", raw[:8])[0]:g}'
        print(line)


def main():
    args = sys.argv[1:]
    n = 32
    if '-n' in args:
        i = args.index('-n')
        n, args = int(args[i + 1], 0), args[:i] + args[i + 2:]
    if not args:
        sys.exit(__doc__)
    elf = Elf(config.TARGET_LIB)
    syms, dyn = Syms(elf), elf.dynamic_relocations()
    for a in args:
        show(elf, syms, dyn, a, n)


if __name__ == '__main__':
    main()
