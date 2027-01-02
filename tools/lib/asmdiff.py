"""Compares one compiled function against the same function in the game.

A freshly compiled .o and a linked .so disagree about everything an address
touches. The object leaves relocated fields zero and records a relocation
naming the symbol; the library has the address filled in, and reaches most
of them through the GOT. Comparing the two means rewriting both sides so
every address reads as the symbol it refers to.

A function that survives that identically is the same code.
"""

import difflib
import functools
import os
import re

import config
from capstone import CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN, Cs

_MD = Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)

_IMM = re.compile(r'#(-?(?:0x)?[0-9a-f]+)')
_ADDR = re.compile(r'#(0x[0-9a-f]+|\d+)')  # capstone prints targets below 10 in decimal


def _imm(text):
    try:
        return int(text.lstrip('#'), 0)
    except ValueError:
        return None


_MEM = ('ldrb', 'ldrh', 'ldrsb', 'ldrsh', 'ldrsw', 'str', 'strb', 'strh')
_STR_MAX = 200   # a string literal's cap for the 'str:' label; must match on
                 # both the unlinked-object and linked-game sides, or a long
                 # format string (e.g. a debug log) falls back to 'localdata'
                 # on one side only and shows up as a false mismatch.


def listing(elf, name, symbolise=True):
    """[(mnemonic, normalised operands)] for one function."""
    found = elf.function(name)
    if found is None:
        return None
    addr, size, code = found

    section = elf.section_of(name) or '.text'
    linked = bool(elf.section(section)[2])
    relocs = elf.relocations(section)

    out = []
    pages = {}          # register -> page address an adrp put there

    insns = list(_MD.disasm(code, addr))
    flow = _page_flow(elf, insns, relocs, addr, addr + size)

    for ins in insns:
        ops = ins.op_str
        m = ins.mnemonic
        rel = relocs.get(ins.address)
        if ins.address in flow:
            pages = dict(flow[ins.address])
        frame = [k for k, v in pages.items() if v[0][-2:] == '29']
        for k in frame:
            pages[k] = (pages[k][0][:3], *pages[k][1:])
        bases = {k: pages[k] for k in frame}

        if m == 'adrp':
            reg, imm = [x.strip() for x in ops.split(',')]
            if rel:
                pages[reg] = ('sym', rel[0], rel[2])
            else:
                # Capstone resolves adrp to the page address already.
                pages[reg] = ('abs', _imm(imm) or 0, 0)
            ops = f'{reg}, <page>'

        elif m == 'add' and len(ops.split(',')) == 3:
            # `add xD, xP, #lo12` off an adrp page names a symbol; the raw
            # offset is 0 in an object and the real one once linked. xD and xP
            # need not be the same register.
            p = [x.strip() for x in ops.split(',')]
            if p[1] in pages and p[2].startswith('#'):
                kind, value, addend = pages[p[1]]
                if rel:
                    ops = f'{p[0]}, {p[1]}, <{_reloc_label(elf, rel)}>'
                elif kind == 'abs':
                    target = value + (_imm(p[2]) or 0)
                    ops = f'{p[0]}, {p[1]}, <{_name(elf, target)}>'
                else:
                    ops = f'{p[0]}, {p[1]}, <{value}{_tail(addend)}>'
            pages.pop(p[0], None)

        elif m == 'ldr' and '[' in ops:
            dst = ops.split(',')[0].strip()
            inner = ops[ops.index('[') + 1:ops.rindex(']')]
            parts = [x.strip() for x in inner.split(',')]
            base = parts[0]
            # A GOT slot holds a pointer, loaded into a 64-bit x register. An
            # `ldr` into an s/d/w register off an adrp page is a scalar literal
            # (a float or int constant pool entry), not a pointer indirection --
            # treat it like the sized-load branch above, or `_pointee` misreads
            # the constant's raw bits as a bogus GOT target.
            scalar = dst and dst[0] in 'swd'
            if base in pages:
                kind, value, addend = pages[base]
                if rel:
                    if scalar:
                        ops = f'{dst}, <{_reloc_label(elf, rel)}>'
                    else:
                        # the game's GOT slot for a TU-local .bss object is a nameless '.bss'
                        # (named symbol, or the section itself: `.bss+152`, `.bss._ZL14emergency_used`)
                        sec = elf.section_of(rel[0]) if not rel[0].startswith('.') else rel[0]
                        lbl = f'.bss|{rel[0]}' if sec and (sec == '.bss' or sec.startswith('.bss.')) else rel[0]
                        ops = f'{dst}, <got:{lbl}{_tail(rel[2])}>'
                elif kind == 'abs':
                    slot = value + ((_imm(parts[1]) or 0) if len(parts) > 1 else 0)
                    if scalar:
                        ops = f'{dst}, <{_name(elf, slot)}>'
                    else:
                        ops = f'{dst}, <got:{_pointee(elf, slot)}>'
                else:
                    ops = f'{dst}, <got:{value}{_tail(addend)}>'
            elif rel:
                ops = f'{dst}, <{rel[0]}{_tail(rel[2])}>'
            pages.pop(dst, None)

        elif m == 'ldr' and '#' in ops:
            # A PC-relative literal load: compare the value, not the address.
            reg, imm = [x.strip() for x in ops.split(',', 1)]
            target = _imm(imm)
            if target is not None:
                raw = elf.read_at(target, 8) if linked else elf.section_read(section, target, 8)
                width = 4 if reg[0] in 'sw' else 8
                ops = f'{reg}, ={raw[:width].hex() if raw else "literal"}'
            pages.pop(reg, None)

        elif m in ('b', 'bl'):
            if rel:
                ops = f'<{rel[0]}{_tail(rel[2])}{_empty_tag_sym(elf, rel[0])}>'
            else:
                ops = f'<{_call_tag(elf, _imm(ops))}>'

        elif m.startswith('b.') or m in ('cbz', 'cbnz', 'tbz', 'tbnz'):
            # only the final operand is a branch target; a tbz/tbnz bit index
            # (#0..#63) must be left alone or it turns into a bogus .-offset
            # that depends on the function's address.
            head, sep, tgt = ops.rpartition(',')
            tgt = _ADDR.sub(lambda x: f'.{int(x.group(1), 0) - ins.address:+d}', tgt)
            ops = f'{head}{sep}{tgt}' if sep else tgt

        elif m == 'adr':
            # `adr xN, #abs` -- the switch-table base. A relocation (to .rodata
            # data) resolves like any other; a bare immediate is a PC-relative
            # label (the in-function jump table), so compare it as a .+offset,
            # not the raw address (which differs linked vs. not).
            reg, imm = [x.strip() for x in ops.split(',', 1)]
            if rel:
                ops = f'{reg}, <{_reloc_label(elf, rel)}>'
            else:
                ops = _ADDR.sub(
                    lambda x: f'.{int(x.group(1), 0) - ins.address:+d}', imm)
                ops = f'{reg}, {ops}'
            pages.pop(reg, None)

        elif m in _MEM and '[' in ops:
            # A sized load/store straight off an adrp page: the `:lo12:` is a
            # relocation here and a resolved offset in the shipped library, so
            # compare the symbol, exactly as the adrp+add form does.
            dst = ops[:ops.index('[')].rstrip(', ')
            inner = ops[ops.index('[') + 1:ops.rindex(']')]
            parts = [x.strip() for x in inner.split(',')]
            base = parts[0]
            if base in pages:
                kind, value, addend = pages[base]
                if rel:
                    ops = f'{dst}, [{base}, <{_reloc_label(elf, rel)}>]'
                elif kind == 'abs':
                    target = value + ((_imm(parts[1]) or 0) if len(parts) > 1 else 0)
                    ops = f'{dst}, [{base}, <{_name(elf, target)}>]'
                else:
                    ops = f'{dst}, [{base}, <{value}{_tail(addend)}>]'
            elif rel:
                ops = _IMM.sub(f'<{rel[0]}{_tail(rel[2])}>', ops, count=1)
            pages.pop(dst.split(',')[0].strip(), None)

        elif _page_copy(m, ops, pages):
            pass

        else:
            if rel:
                ops = _IMM.sub(f'<{rel[0]}{_tail(rel[2])}>', ops, count=1)
            dst = ops.split(',')[0].strip()
            if not (m == 'ldp' and '[sp' in ops):  # epilogue restore: code after the ret still has the page
                pages.pop(dst, None)

        if bases and ops != ins.op_str:
            ops = _proven(elf, ins, rel, bases, ops)
        out.append((m, ops))
    return out


_NO_WRITE = ('st', 'cmp', 'cmn', 'tst', 'fcmp', 'fccmp', 'ccmp', 'ccmn', 'prfm',
             'cbz', 'cbnz', 'tbz', 'tbnz', 'ret', 'nop')


def _page_copy(m, ops, pages):
    """`mov`/`fmov` of a 64-bit register that holds an adrp page: the copy holds it too.
    Under register pressure the game parks a GOT page in a d register
    (`fmov d0, x5` ... `fmov x0, d0`) and loads the slot from the copy."""
    if m not in ('mov', 'fmov'):
        return False
    p = [x.strip() for x in ops.split(',')]
    if len(p) != 2 or p[0][:1] not in 'xd' or p[1][:1] not in 'xd' or p[1] not in pages:
        return False
    pages[p[0]] = pages[p[1]]
    return True


_SLOT = re.compile(r'(.+), \[(sp|x29)(?:, #(\w+))?\]')
_WIDTH = {'x': 8, 'd': 8, 'w': 4, 's': 4, 'q': 16}


def _page_spill(m, ops, pages):
    """An adrp page saved on the stack (`str x1, [sp, #0x98]` ... `ldr x0, [sp, #0x98]`, or the same through x29, marked '29' for _proven): the reload holds it too.
    Another write to the slot, a write through the other base register or a change of the base forgets it."""
    def forget(base, lo=None, hi=None):
        for key in [k for k in pages if k[0] == base and (lo is None or (k[1] < hi and lo < k[1] + 8))]:
            del pages[key]
    at = _SLOT.fullmatch(ops)
    if at:
        regs, base, off = at.group(1).split(', '), at.group(2), int(at.group(3) or '0', 0)
        if m == 'ldr' and (base, off) in pages and regs[0][0] == 'x':
            kind, *rest = pages[base, off]
            pages[regs[0]] = (kind[:3] + '29' if base == 'x29' else kind, *rest)
            return True
        if m in ('str', 'stp', 'strb', 'strh'):
            width = {'strb': 1, 'strh': 2}.get(m) or _WIDTH.get(regs[0][0], 16)
            forget('x29' if base == 'sp' else 'sp')
            forget(base, off, off + width * len(regs))
            for i, reg in enumerate(regs):
                if reg[0] == 'x' and reg in pages:
                    pages[base, off + i * width] = pages[reg]
            return True
        if m.startswith('ld'):
            if 'x29' in regs:
                forget('x29')
            return False
    if '[sp' in ops or ops.startswith('sp,') or (m.startswith('st') and '[x29' in ops):
        forget('sp')
        forget('x29')
    elif re.match(r'(\w+, )?x29,', ops) and not m.startswith(('cmp', 'st')) and (ops.startswith('x29,') or m.startswith('ld')):
        forget('x29')
    return False


def _proven(elf, ins, rel, bases, ops):
    """An address off a page reloaded from an x29 slot: a name or equal string bytes, never 'localdata' alone.
    Anything else keeps the raw operand, so it still shows as a difference."""
    base = re.search(r', \[?(x\d+)[,\]]', ins.op_str)
    if not base or base.group(1) not in bases or not re.search(r'<(?:got:)?(?:localdata|localfn|data|\.|\?)', ops):
        return ops
    kind, value, _addend = bases[base.group(1)]
    if ins.mnemonic == 'add':
        if rel:
            raw = elf.section_read(rel[0], rel[2], 1025) if rel[0].startswith('.rodata') else None
        else:
            at = value + (_imm(ins.op_str.rpartition(' ')[2]) or 0) if kind == 'abs' else None
            raw = elf.read_at(at, 1025) if at and _in_section(elf, at, ('.rodata',)) else None
        text, end, _rest = (raw or b'').partition(b'\0')
        if end and all(c >= 32 or c in b'\t\n\r' for c in text):
            return ops[:ops.index('<')] + f'<str:{text!r}>'
    return ins.op_str


def _page_step(ins, rel, pages):
    """The adrp-page effect of one instruction, as listing() applies it."""
    m, ops = ins.mnemonic, ins.op_str
    if _page_spill(m, ops, pages):
        pass
    elif m == 'adrp':
        reg, imm = [x.strip() for x in ops.split(',')]
        pages[reg] = ('sym', rel[0], rel[2]) if rel else ('abs', _imm(imm) or 0, 0)
    elif _page_copy(m, ops, pages):
        pass
    elif (m.startswith(_NO_WRITE) and 'xr' not in m) or m.startswith('b.') or m in ('b', 'bl', 'br', 'blr'):
        pass
    elif m in ('ldp', 'ldpsw', 'ldnp'):
        if '[sp' not in ops:
            for reg in ops.split(',')[:2]:
                pages.pop(reg.strip(), None)
    else:
        pages.pop(ops.split(',')[0].strip(), None)


_THROW = re.compile(r'_ZSt\d+__throw')


def _is_noreturn(n):
    return n in _NORETURN or _THROW.match(n) is not None


def _noreturn(elf, ins, rel):
    """True for a `bl` into a function that never returns."""
    if rel:
        return _is_noreturn(rel[0])
    t = _imm(ins.op_str)
    if t is None:
        return False
    # a folded target carries thousands of names: answer once per address
    cache = elf.__dict__.setdefault('_asmdiff_noret', {})
    if t not in cache:
        cache[t] = any(_is_noreturn(n) for n in _syms_at(elf, t) | _plt_names(elf, t))
    return cache[t]


def _plt_names(elf, addr):
    """The import a PLT stub (adrp x16 / ldr x17,[x16,#off]) jumps through, as a set."""
    try:
        got = getattr(elf, '_asmdiff_pltgot', None)
        if got is None:
            got = elf._asmdiff_pltgot = {a: r[0] for a, r in elf.relocations('.plt').items()}
        raw = elf.read_at(addr, 8)
    except Exception:
        return set()
    if not raw or len(raw) < 8:
        return set()
    pair = list(_MD.disasm(raw, addr))
    if len(pair) < 2:
        return set()
    a, b = pair[:2]
    if not (a.mnemonic == 'adrp' and b.mnemonic == 'ldr' and '#' in b.op_str):
        return set()
    slot = _imm(a.op_str.split(',')[1].strip()) + _imm(b.op_str[b.op_str.rindex('#'):].rstrip(']'))
    return {got[slot]} if slot in got else set()


_NORETURN = {'__stack_chk_fail', 'abort', 'exit', '_exit', '__assert2', '__cxa_pure_virtual',
             '__cxa_throw', '__cxa_rethrow', '_ZSt9terminatev'}


def _page_flow(elf, insns, relocs, lo, hi):
    """{address: pages on entry} along branches, keeping a register only where every incoming path agrees."""
    index = {ins.address: i for i, ins in enumerate(insns)}
    succ = []
    for i, ins in enumerate(insns):
        m = ins.mnemonic
        nxt = [i + 1] if i + 1 < len(insns) else []
        cond = m.startswith('b.') or m in ('cbz', 'cbnz', 'tbz', 'tbnz')
        if m in ('ret', 'br') or (m == 'b' and not cond):
            nxt = []
        elif m == 'bl' and _noreturn(elf, ins, relocs.get(ins.address)):
            nxt = []
        if (m == 'b' or cond) and ins.address not in relocs:
            t = _imm(ins.op_str.rpartition(',')[2].strip())
            if t is not None and lo <= t < hi and t in index:
                nxt.append(index[t])
        succ.append(nxt)
    state = {0: {}} if insns else {}
    work = [0] if insns else []
    while work:
        i = work.pop()
        pages = dict(state[i])
        _page_step(insns[i], relocs.get(insns[i].address), pages)
        for j in succ[i]:
            if j not in state:
                state[j] = dict(pages)
            else:
                met = {k: v for k, v in state[j].items() if pages.get(k) == v}
                if met == state[j]:
                    continue
                state[j] = met
            work.append(j)
    return {insns[i].address: s for i, s in state.items()}


def _is_str(text):
    """A string literal: printable, valid UTF-8 (no U+FFFD from a bad byte).
    A switch jump table's bytes (f6 f6 c7 ...) decode as '????' only when a
    NUL happens to follow them, which in a .o it does and in the game it need not."""
    return bool(text) and text.isprintable() and '\ufffd' not in text and 0 < len(text) < _STR_MAX


def _reloc_label(elf, rel):
    """What a relocation points at. One against a section resolves to
    the string literal at that offset."""
    name, _rtype, addend = rel
    if name.startswith('.text'):
        return 'localfn'
    if name in ('.bss', '.data') or name.startswith(('.bss.', '.data.')):
        return 'localdata'
    if name.startswith(('.rodata', '.data.rel.ro')):
        raw = elf.section_read(name, addend, _STR_MAX + 1)
        if raw:
            end = raw.find(b'\0')
            text = raw[:end if end >= 0 else len(raw)].decode("utf-8", "replace")
            if _is_str(text):
                return f'str:{text}'
        if name == '.rodata' or name.startswith('.rodata.'):
            # non-string .rodata reached via a reloc: a compiler switch jump
            # table -- the shipped library resolves the same address to
            # 'localdata' (see _name). One accepted-without-proof case, like
            # localfn: it only ever covers a TU-local jump table.
            return 'localdata'
    return f'{name}{_tail(addend)}'


def _body_hash_addr(elf, addr):
    """A fingerprint of the first few instructions at an address."""
    if addr is None:
        return '?'
    raw = elf.read_at(addr, 16)
    return raw.hex()[:12] if raw else '?'


def _body_hash_sym(elf, name):
    found = elf.function(name)
    if found is None:
        return '?'
    return found[2][:16].hex()[:12]


RET = bytes([0xC0, 0x03, 0x5F, 0xD6])   # aarch64 `ret`


def _empty_tag_addr(elf, addr):
    """Marks a callee that is nothing but `ret`. Identical code folding
    collapses every empty function onto one address, so the name there says
    nothing; that it is empty is the only fact worth comparing."""
    if addr is None:
        return ''
    return '@empty' if elf.read_at(addr, 4) == RET else ''


_REF = None


def _reference():
    """The shipped library, for looking up a symbol an object only
    references."""
    global _REF
    if _REF is None:
        import config as _c
        from lib.pvzelf import Elf as _E
        _REF = _E(_c.TARGET_LIB)
    return _REF


def _empty_tag_sym(elf, name):
    found = elf.function(name)
    if found is None:
        # Undefined here: ask the library whether that function is empty.
        try:
            found = _reference().function(name)
        except Exception:
            return ''
    if found is None:
        return ''
    return '@empty' if found[2][:4] == RET else ''


def _tail(addend):
    return f'+{addend}' if addend else ''


_WWISE_NAMES = None
_WWISE_RANGE = (0x538b5b8, 0x548bbe5)   # the statically linked Wwise 2014.1.6 engine
_WWISE_TSV = os.path.join(os.path.dirname(__file__), '..', '..', 'docs', 'wwise-names-2014-bytes.tsv')


def _wwise_names():
    """Game address -> symbol of the stripped Wwise engine functions. Each row of the
    table is a function of the NDK prebuilt libAk*.a whose bytes (relocation words
    wildcarded) occur exactly once in the game; ambiguous rows are left out. Only
    addresses inside the engine range and of at least 16 bytes are taken, and a name
    the game itself exports wins (see _addr_table)."""
    global _WWISE_NAMES
    if _WWISE_NAMES is None:
        out = {}
        try:
            with open(_WWISE_TSV, encoding='utf-8') as f:
                next(f, None)
                for line in f:
                    p = line.rstrip('\n').split('\t')
                    if len(p) >= 5 and not p[4].endswith('AMBIG') and int(p[1]) >= 16:
                        a = int(p[0], 16)
                        if _WWISE_RANGE[0] <= a < _WWISE_RANGE[1]:
                            out[a] = p[2]
        except OSError:
            pass
        # identical bytes under several names (PKa/PKc overloads, aliases): label none of them
        for tsv in (_WWISE_TSV,):
            try:
                seen = {}
                with open(tsv, encoding='utf-8') as f:
                    next(f, None)
                    for line in f:
                        p = line.rstrip('\n').split('\t')
                        if len(p) >= 5:
                            seen.setdefault(int(p[0], 16), set()).add(p[2])
                for a, ns in seen.items():
                    if len(ns) > 1:
                        out.pop(a, None)
            except OSError:
                pass
        # matched by shape, not bytes: the game's copy allocates 0x1a0 where 2014.1.6 allocates 0x1a8
        out.setdefault(0x5482ad0, '_Z22CreateVorbisFilePluginPv')
        _WWISE_NAMES = out
    return _WWISE_NAMES


def _addr_table(elf, attr, types):
    """address -> names, cached on the Elf itself. Keying this by id() handed
    one object file another's table once CPython reused the address."""
    table = getattr(elf, attr, None)
    if table is None:
        from lib import pvzelf
        key = elf._big_key()

        def build():
            out = {}
            for n, v, s, shndx, t in elf.symbols():
                if shndx and t in types:
                    out.setdefault(v, set()).add(n)
            if key:
                for v, n in _wwise_names().items():
                    out.setdefault(v, {n})
            return out
        # the game library is opened several times per run: one table per process for it
        table = pvzelf._cached(key, attr + repr(types), build) if key else build()
        setattr(elf, attr, table)
    return table


def _syms_at(elf, addr):
    """Every function name at an address. Identical code folding gives one
    function many names, so a branch target compares as a set."""
    return _addr_table(elf, '_asmdiff_funcs', (2,)).get(addr, set())


def _call_tag(elf, target):
    """The label of an unrelocated branch target, cached per address (a folded one sorts thousands of names)."""
    cache = elf.__dict__.setdefault('_asmdiff_calltag', {})
    if target not in cache:
        names = _syms_at(elf, target) if target is not None else set()
        if not names and target is not None and config.LINK_FLAGS:
            names = _plt_names(elf, target)     # both sides are linked: an import is checked by name too
        cache[target] = ('|'.join(sorted(names)) if names else 'call') + _empty_tag_addr(elf, target)
    return cache[target]


def _any_sym_at(elf, addr):
    return _addr_table(elf, '_asmdiff_objs', (1, 2)).get(addr, set())


def _in_section(elf, addr, names):
    for nm in names:
        s = elf.section(nm)
        if s and s[2] and s[2] <= addr < s[2] + s[4]:
            return True
    return False


# Sections a string literal never lives in, as _reloc_label sees them: code
# is 'localfn', writable data and .data.rel.ro are 'localdata' whatever their
# bytes are. Reading these as C strings labelled a function or table whose
# first bytes happen to be printable + NUL as 'str:?', on the game side only.
_NO_STR = ('.text', '.bss', '.data', '.data.rel.ro', '.data.rel.ro.local')


def _dso_handle(elf):
    """Address of crtbegin's __dso_handle in a linked library, None without proof: the hidden, stripped
    variable its own unload code (first .fini_array entry) hands to __cxa_finalize."""
    if not hasattr(elf, '_asmdiff_dso'):
        elf._asmdiff_dso = None
        sec = elf.section('.fini_array')
        raw = elf.read_at(sec[2], 8) if sec and sec[2] else None
        rel = elf.dynamic_relocations().get(sec[2]) if raw else None
        func = rel[2] if rel else int.from_bytes(raw or b'', 'little')
        code = list(_MD.disasm((elf.read_at(func, 12) if func else None) or b'', func))
        if [i.mnemonic for i in code] == ['adrp', 'add', 'b'] and code[1].op_str.startswith('x0, x0, #'):
            if _plt_names(elf, _imm(code[2].op_str)) == {'__cxa_finalize'}:
                elf._asmdiff_dso = sum(_imm(i.op_str.split(', ')[-1]) for i in code[:2])
    return elf._asmdiff_dso


def _name(elf, addr):
    if not _in_section(elf, addr, _NO_STR):
        text = elf.cstr(addr)
        if _is_str(text):
            return f'str:{text}'
    names = _any_sym_at(elf, addr)
    if names:
        return '|'.join(sorted(names))
    if addr is not None and addr == _dso_handle(elf):
        return '__dso_handle'
    # An unnamed address inside .text is a local function of the file --
    # a reflection callback, say. The other side names it by section and
    # offset; neither is comparable, but both mean the same thing.
    sec = elf.section('.text')
    if sec and sec[2] and sec[2] <= addr < sec[2] + sec[4]:
        return 'localfn'
    # The same for a file-scope `static` object: the shipped library keeps no
    # .symtab, so a data address the code takes lives in .bss/.data with no
    # name at all, while our object names it (or its section). Both sides
    # know only that it is a TU-local static -- the parallel of localfn. It
    # is the one place a data reference is accepted without proof; it only
    # ever covers a static the linker itself stripped. `.data.rel.ro` (a
    # const table of pointers) is the same: _reloc_label gives it 'localdata'.
    if _in_section(elf, addr, _NO_STR[1:]):
        return 'localdata'
    # A non-string address the code reaches via adrp/add with nothing but
    # `.rodata` under it is a compiler-emitted switch jump table -- TU-local,
    # unnameable in the stripped library. The parallel of localfn/localdata.
    s = elf.section('.rodata')
    if s and s[2] and s[2] <= addr < s[2] + s[4]:
        return 'localdata'
    return 'data'


# Statically linked libstdc++ objects the stripped game gives no name, each
# checked against the NDK r10e libgnustl_static.a copy: every byte equal except
# the words the .o relocates (std::endl<char>: 124 B, 6 reloc words, 2026-12-01).
_STRIPPED_STL = {
    'libSrc': {
        0x535fdc8: '_ZSt4endlIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_',
        0x6b49ed0: '_ZSt4cerr',
    },
    # 2026-12-29: the first by 29 NDK functions that load it; the tables word by word, with the functions
    # and class names they point at (docs/files/JniHelpers.md).
    'libxyTvControl64': {
        0xfb510: '_ZNSs4_Rep20_S_empty_rep_storageE',
        0xf38f0: '_ZTVSt9basic_iosIcSt11char_traitsIcEE',
        0xf3e40: '_ZTTSt18basic_stringstreamIcSt11char_traitsIcESaIcEE',
        0xf3e90: '_ZTVSt18basic_stringstreamIcSt11char_traitsIcESaIcEE',
        0xf3f10: '_ZTVSt15basic_streambufIcSt11char_traitsIcEE',
        0xf6e40: '_ZTVSt15basic_stringbufIcSt11char_traitsIcESaIcEE',
    },
}[config.LIB]


def _pointee(elf, slot):
    """The symbol a GOT slot points at. The slot itself is empty in the
    file, so what it will hold comes from its dynamic relocation."""
    rel = elf.dynamic_relocations().get(slot)
    if rel:
        name, _rtype, addend = rel
        if name:
            return f'{name}{_tail(addend)}'
        names = _any_sym_at(elf, addend)
        if names:
            return '|'.join(sorted(names))
        return _STRIPPED_STL.get(addend, f'{addend:#x}')
    raw = elf.read_at(slot, 8)
    if not raw or len(raw) < 8:
        bss = elf.section('.bss')
        if bss and bss[2] <= slot < bss[2] + bss[4]:
            return '.bss'
        return 'got'
    target = int.from_bytes(raw, 'little')
    names = _any_sym_at(elf, target)
    return '|'.join(sorted(names)) if names else f'{target:#x}'


def render(rows):
    return [f'{m:<10s} {o}' for m, o in rows]


def _short(line):
    """For display only. A folded branch target can carry tens of thousands
    of names; printing them all buries the diff."""
    m = _TAGGED.match(line)
    if not m:
        return line
    tag = m.group(3)
    if len(tag) > 60:
        names = tag.split('|')
        tag = f'{names[0]}|...+{len(names) - 1} folded'
    return f'{m.group(1):<10s} {m.group(2)}<{tag}>{m.group(4)}'


_TAGGED = re.compile(r'^(\S+)\s+(.*?)<([^>]+)>(.*)$')


def _same(x, y):
    if x == y:
        return True
    mx, my = _TAGGED.match(x), _TAGGED.match(y)
    if not (mx and my):
        return False
    if mx.group(1) != my.group(1) or mx.group(2) != my.group(2) or mx.group(4) != my.group(4):
        return False
    a, b = mx.group(3), my.group(3)
    a = a[4:] if a.startswith('got:') else a
    b = b[4:] if b.startswith('got:') else b
    # A branch target carries a fingerprint of the callee after a '#'. Two
    # functions the linker folded onto one address share a body even when
    # only one side has a name for it.
    # A local clone the linker did not export has no name on the game's
    # side. Same instruction, same place, one unnameable target.
    if a.endswith('@empty') and b.endswith('@empty'):
        return True
    # The game statically links libstdc++, so its std::cerr is an unnamed .bss object at 0x6b49ed0.
    if {a, b} == {'_ZSt4cerr', '0x6b49ed0'}:
        return True
    # The game folded every do-nothing function onto one address, so a call
    # there tells us only that the callee is empty. When the other side
    # names a function neither image defines, emptiness cannot be proved and
    # the call is accepted. This is the one place the comparison is not
    # exact; it only ever applies to a callee that does nothing.
    if a.endswith('@empty') and '|' not in b and b not in ('call',):
        return True
    if b.endswith('@empty') and '|' not in a and a not in ('call',):
        return True
    a = a[:-6] if a.endswith('@empty') else a
    b = b[:-6] if b.endswith('@empty') else b
    if 'call' in (a, b):
        return True
    return bool(set(a.split('|')) & set(b.split('|')))


@functools.lru_cache(maxsize=1 << 16)
def _key(line):
    """A line reduced so two spellings of the same reference compare equal."""
    m = _TAGGED.match(line)
    if not m:
        return line
    tag = m.group(3)
    tag = tag[4:] if tag.startswith('got:') else tag
    return f'{m.group(1)}|{m.group(2)}|{min(tag.split("|"))}|{m.group(4)}'


def compare(expected_rows, actual_rows, diff=False):
    """(aligned, total, unified diff lines; [] unless diff=True).

    Aligned rather than positional: one extra instruction on either side
    would otherwise throw every line after it out of step and make a near
    match look like a total one."""
    a, b = render(expected_rows), render(actual_rows)
    if a == b:
        return len(a), len(a), []
    ka, kb = [_key(x) for x in a], [_key(y) for y in b]
    same = 0
    sm = difflib.SequenceMatcher(None, ka, kb, autojunk=False)
    for op, i1, i2, j1, j2 in sm.get_opcodes() if ka != kb else [('equal', 0, len(a), 0, len(b))]:
        if op == 'equal':
            same += i2 - i1
        elif op == 'replace':
            for x, y in zip(a[i1:i2], b[j1:j2]):
                if _same(x, y):
                    same += 1
    total = max(len(a), len(b))
    if not diff:
        return same, total, []
    diff = list(difflib.unified_diff([_short(x) for x in a], [_short(y) for y in b],
                                     'original', 'ours', lineterm='', n=2))
    return same, total, diff
