"""Minimal ELF reader: sections, symbols, relocations, and function bytes.

Handles both the 32-bit and 64-bit game libraries and the relocatable .o
files the toolchain produces, because the differ needs to read a function
out of either one.
"""

import mmap
import os
import struct

_SYMS = {}   # (path, size, mtime) -> decoded table of a big library, shared by every Elf of it
_SHARED = {}  # (kind, path, size, mtime) -> function index / relocations of a big library
_MAP_MIN = 8 << 20   # a big library is mapped, so parallel workers share its pages


def _cached(key, kind, build):
    """build() once per process for a big library, shared by every Elf of it (wd.py opens it several times)."""
    mem = (kind,) + key
    if mem not in _SHARED:
        _SHARED[mem] = build()
    return _SHARED[mem]


class Elf:
    def __init__(self, path):
        self.path = path
        with open(path, 'rb') as f:
            # a mapping locks the file on Windows: only the reference library, never a .o we rebuild
            big = os.fstat(f.fileno()).st_size >= _MAP_MIN
            self.data = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) if big else f.read()
        d = self.data
        if d[:4] != b'\x7fELF':
            raise ValueError(f'{path}: not an ELF')
        self.is64 = d[4] == 2
        self.machine = struct.unpack('<H', d[18:20])[0]

        if self.is64:
            shoff = struct.unpack('<Q', d[0x28:0x30])[0]
            shentsize = struct.unpack('<H', d[0x3A:0x3C])[0]
            shnum = struct.unpack('<H', d[0x3C:0x3E])[0]
            shstrndx = struct.unpack('<H', d[0x3E:0x40])[0]
        else:
            shoff = struct.unpack('<I', d[0x20:0x24])[0]
            shentsize = struct.unpack('<H', d[0x2E:0x30])[0]
            shnum = struct.unpack('<H', d[0x30:0x32])[0]
            shstrndx = struct.unpack('<H', d[0x32:0x34])[0]

        raw = d[shoff:shoff + shentsize * shnum]
        self._sh = []
        for i in range(shnum):
            o = i * shentsize
            b = raw[o:o + shentsize]
            name, stype = struct.unpack('<II', b[0:8])
            if self.is64:
                addr, off, size = struct.unpack('<QQQ', b[0x10:0x28])
                link, = struct.unpack('<I', b[0x28:0x2C])
                entsize, = struct.unpack('<Q', b[0x38:0x40])
            else:
                addr, off, size = struct.unpack('<III', b[0x0C:0x18])
                link, = struct.unpack('<I', b[0x18:0x1C])
                entsize, = struct.unpack('<I', b[0x24:0x28])
            self._sh.append([name, stype, addr, off, size, link, entsize])

        shstr = self._sh[shstrndx]
        st = d[shstr[3]:shstr[3] + shstr[4]]
        self.sections = {}
        for i, s in enumerate(self._sh):
            nm = st[s[0]:st.index(b'\0', s[0])].decode()
            s.append(nm)
            self.sections[nm] = i

    # ── sections ─────────────────────────────────────────────────────────

    def section(self, name):
        i = self.sections.get(name)
        return None if i is None else self._sh[i]

    def section_read(self, section_name, addr, n):
        """n bytes at an offset inside a named section."""
        s = self.section(section_name)
        if s is None:
            return None
        return self.data[s[3] + addr:s[3] + addr + n]

    def section_bytes(self, name):
        s = self.section(name)
        return b'' if s is None else self.data[s[3]:s[3] + s[4]]

    # ── symbols ──────────────────────────────────────────────────────────

    def _symtab(self):
        for nm in ('.symtab', '.dynsym'):
            s = self.section(nm)
            if s is not None:
                strtab = self._sh[s[5]]
                return s, self.data[strtab[3]:strtab[3] + strtab[4]]
        raise ValueError(f'{self.path}: no symbol table')

    def symbols(self):
        """Yields (name, value, size, shndx, type)."""
        for name, value, size, shndx, typ, _bind in self.symbols_full():
            yield name, value, size, shndx, typ

    def symbols_full(self):
        """Yields (name, value, size, shndx, type, bind); a big library is decoded once per process."""
        if len(self.data) < _MAP_MIN:
            return self._decode_symbols()
        key = self._big_key()
        if key not in _SYMS:
            _SYMS[key] = _cached(key, 'symbols', lambda: list(self._decode_symbols()))
        return iter(_SYMS[key])

    def _big_key(self):
        """(path, size, mtime) of a big library, None for a small file (a .o we rebuild)."""
        if len(self.data) < _MAP_MIN:
            return None
        st = os.stat(self.path)
        return (os.path.abspath(self.path), st.st_size, st.st_mtime_ns)

    def _decode_symbols(self):
        """Yields (name, value, size, shndx, type, bind).

        bind is 0 local, 1 global, 2 weak. A weak function symbol in one of
        our objects is a template instantiation or an inline from a header,
        not code this translation unit set out to define."""
        sec, strs = self._symtab()
        step = 24 if self.is64 else 16
        blob = self.data[sec[3]:sec[3] + sec[4] // step * step]
        find = strs.index
        if self.is64:
            for nameoff, info, _other, shndx, value, size in struct.iter_unpack('<IBBHQQ', blob):
                yield (strs[nameoff:find(b'\0', nameoff)].decode('utf-8', 'replace'),
                       value, size, shndx, info & 0xF, info >> 4)
        else:
            for nameoff, value, size, info, _other, shndx in struct.iter_unpack('<IIIBBH', blob):
                yield (strs[nameoff:find(b'\0', nameoff)].decode('utf-8', 'replace'),
                       value, size, shndx, info & 0xF, info >> 4)

    _func_index = None

    def _function_index(self):
        """{name: (value, size, shndx)} keeping the largest-size definition.

        Built once. `function()` is called per-symbol by the differ, and a
        linear scan of a 380k-symbol .dynsym each time is minutes of work
        across a whole-project run."""
        if self._func_index is None:
            key = self._big_key()
            self._func_index = _cached(key, 'funcindex', self._build_function_index) if key else self._build_function_index()
        return self._func_index

    def _build_function_index(self):
        idx = {}
        for nm, value, size, shndx, styp in self.symbols():
            if shndx == 0 or not nm:
                continue
            cur = idx.get(nm)
            if cur is None or size > cur[1]:
                idx[nm] = (value, size, shndx)
        return idx

    def function(self, name):
        """(address, size, bytes) for a function symbol, or None."""
        best = self._function_index().get(name)
        if best is None:
            return None
        addr, size, shndx = best
        sec = self._sh[shndx]
        # A relocatable object addresses from the section start; a linked
        # library addresses from the load address.
        off = sec[3] + (addr if sec[2] == 0 else addr - sec[2])
        return addr, size, self.data[off:off + size]

    _first_shndx = None

    def section_of(self, name):
        best = self._function_index().get(name)
        if best is not None:
            return self._sh[best[2]][-1]
        if self._first_shndx is None:
            first = {}
            for nm, value, size, shndx, styp in self.symbols():
                if shndx != 0:
                    first.setdefault(nm, shndx)
            self._first_shndx = first
        shndx = self._first_shndx.get(name)
        return None if shndx is None else self._sh[shndx][-1]

    # ── relocations ──────────────────────────────────────────────────────

    def relocations(self, section_name):
        """{offset: (symbol name, type, addend)} for one section, cached."""
        cache = self.__dict__.setdefault('_rel_cache', {})
        if section_name not in cache:
            key = self._big_key()
            cache[section_name] = (_cached(key, 'rel' + section_name, lambda: self._relocations(section_name))
                                   if key else self._relocations(section_name))
        return cache[section_name]

    def _relocations(self, section_name):
        out = {}
        sec, strs = self._symtab()
        # a linked file that kept .symtab still numbers its dynamic relocations by .dynsym
        rel = self.section('.rela' + section_name)
        if rel is not None and rel[5] and self._sh[rel[5]] is not sec and self._sh[rel[5]][1] == 11:
            sec = self._sh[rel[5]]
            strs = self.data[self._sh[sec[5]][3]:self._sh[sec[5]][3] + self._sh[sec[5]][4]]
        symblob = self.data[sec[3]:sec[3] + sec[4]]
        step = 24 if self.is64 else 16

        names = {}

        def symname(idx):
            # most relocations share a handful of symbols (every RELATIVE one uses 0): look each up once
            if idx not in names:
                names[idx] = _symname(idx)
            return names[idx]

        def _symname(idx):
            o = idx * step
            nameoff, = struct.unpack('<I', symblob[o:o + 4])
            name = strs[nameoff:strs.index(b'\0', nameoff)].decode('utf-8', 'replace')
            if name:
                return name
            # A relocation against a section carries no symbol name of its
            # own; what it points at is that section plus the addend.
            if self.is64:
                info, shndx = struct.unpack('<BxH', symblob[o + 4:o + 8])
            else:
                info, shndx = struct.unpack('<BxH', symblob[o + 12:o + 16])
            if (info & 0xF) == 3 and shndx < len(self._sh):
                return self._sh[shndx][-1]
            return name

        if section_name == '.dyn':
            candidates = ('.rela.dyn', '.rel.dyn')
        else:
            candidates = (f'.rela{section_name}', f'.rel{section_name}')
        for want in candidates:
            s = self.section(want)
            if s is None:
                continue
            blob = self.data[s[3]:s[3] + s[4]]
            has_addend = want.startswith('.rela')
            esize = (24 if has_addend else 16) if self.is64 else (12 if has_addend else 8)
            blob = blob[:len(blob) // esize * esize]
            fmt = ('<QQq' if has_addend else '<QQ') if self.is64 else ('<IIi' if has_addend else '<II')
            shift, mask = (32, 0xFFFFFFFF) if self.is64 else (8, 0xFF)
            for row in struct.iter_unpack(fmt, blob):
                out[row[0]] = (symname(row[1] >> shift), row[1] & mask, row[2] if has_addend else 0)
        return out

    _dynrel = None

    def dynamic_relocations(self):
        """{address: (symbol name, type, addend)} from .rela.dyn.

        A GOT slot in a linked library is empty in the file; what it will
        hold is in the dynamic relocation for that address."""
        if self._dynrel is not None:
            return self._dynrel
        self._dynrel = self.relocations('.dyn')
        return self._dynrel

    def read_at(self, addr, n):
        """n bytes at a virtual address in a linked image."""
        for s in self._sh:
            if s[2] and s[2] <= addr < s[2] + s[4] and s[1] != 8:
                off = s[3] + (addr - s[2])
                return self.data[off:off + n]
        return None

    def cstr(self, addr):
        """The C string at a virtual address in a linked image."""
        for s in self._sh:
            if s[2] and s[2] <= addr < s[2] + s[4] and s[1] != 8:
                off = s[3] + (addr - s[2])
                end = self.data.find(b'\0', off)
                return self.data[off:end].decode('utf-8', 'replace')
        return None
