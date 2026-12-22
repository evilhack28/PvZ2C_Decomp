"""Draft a C++ body for a game function by matching its shape (guess.py <sym> | --class <Name>)."""

import argparse
import os
import re
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from capstone import CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN, Cs

import config
from lib import fields as fieldtool, qname
from lib.pvzelf import Elf

MD = Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)
GREEN, YELLOW, RED, GREY, BOLD, OFF = config.colors(32, 33, 31, 90, 1, 0)

LDR_SZ = {'B': 'uint8', 'H': 'int16', 'W': 'int', 'b': 'uint8', 'h': 'uint16', 'w': 'int', 'x': 'int64', 's': 'float', 'd': 'double'}


def load_syms(elf):
    syms = {}
    for n, v, s, sh, t in elf.symbols():
        if sh and t == 2:
            syms.setdefault(v, n)
    return syms


def insns(code, addr):
    return list(MD.disasm(code, addr))


def strip_frame(ins):
    """Drop a standard prologue/epilogue so the body stands alone."""
    body = list(ins)
    while body and (
        (body[0].mnemonic == 'stp' and body[0].op_str.startswith(('x29', 'x19', 'x20', 'x21')))
        or (body[0].mnemonic == 'str' and re.match(r'x(19|2[0-8]|30)', body[0].op_str))
        or (body[0].mnemonic == 'mov' and body[0].op_str in ('x29, sp',))
        or (body[0].mnemonic == 'sub' and body[0].op_str.startswith('sp,'))):
        body.pop(0)
    while body and (
        (body[-1].mnemonic in ('ldp', 'ldr') and re.search(r'x(19|2[0-8]|29|30)', body[-1].op_str))
        or (body[-1].mnemonic == 'ret')
        or (body[-1].mnemonic == 'add' and body[-1].op_str.startswith('sp,'))):
        body.pop()
    return body


def field_map(elf, cls):
    try:
        out = {}
        found = elf.function(qname.static_init(cls, elf))
        if found:
            for name, off in fieldtool.fields(elf, found[0]):
                out[off] = name
        return out
    except Exception:
        return {}


def branch_target(i):
    try:
        return int(i.op_str.lstrip('#'), 0)
    except ValueError:
        return None


def imm(text):
    """First #<number> in an operand string, or None."""
    m = re.search(r'#(0x[0-9a-fA-F]+|\d+)', text)
    return int(m.group(1), 0) if m else None


def comps(sym):
    """Length-prefixed name components of a _ZN... symbol."""
    i = 4 if sym.startswith('_ZNK') else 3 if sym.startswith('_ZN') else 0
    out = []
    while i < len(sym) and sym[i].isdigit():
        j = i
        while sym[j].isdigit():
            j += 1
        n = int(sym[i:j])
        out.append(sym[j:j + n])
        i = j + n
    return out


def _tail_args(tgt, movs):
    """`Method(a, b)` for a tail call whose arguments are the given `mov wN,#imm` instructions, enum values spelled by name; None if any is unknown."""
    import recon
    from lib import enumnames
    cp = recon.callee_params(tgt) if tgt else None
    if not cp or not cp[1]:
        return None
    regs = {}
    for i in movs:
        mm = re.match(r'[wx](\d+), #(-?(?:0x[0-9a-f]+|\d+))$', i.op_str)
        if not mm:
            return None
        regs[int(mm.group(1))] = int(mm.group(2), 0)
    args = []
    for k, ptype in enumerate(cp[0]):
        if k + 1 not in regs:
            return None
        v, t = regs[k + 1], re.sub(r'\b(const|class|struct)\b|[&\s]', '', ptype)
        if t == 'bool':
            args.append('true' if v else 'false')
        elif recon.enum_type(ptype):
            nm = enumnames.name_of(recon.enum_type(ptype), v)
            if not nm or ' | ' in nm and len(nm) > 60:
                return None
            args.append(nm)
        elif t in ('int', 'uint', 'unsignedint'):
            args.append(str(v))
        else:
            return None
    meth = recon.demangle(tgt).split('(')[0].split('::')[-1]
    return '%s(%s)' % (meth, ', '.join(args))


def guess(elf, syms, name):
    found = elf.function(name)
    if not found:
        return name, None, 0, 'symbol not in the library'
    addr, size, code = found
    ins = insns(code, addr)
    mnem = [i.mnemonic for i in ins]
    body = strip_frame(ins)
    bm = [i.mnemonic for i in body]

    cls = None
    m = re.match(r'_ZN?K?(\d+)([A-Za-z0-9_]+)', name)
    if m:
        n = int(m.group(1))
        cls = m.group(2)[:n] if len(m.group(2)) >= n else m.group(2)
    fields = field_map(elf, cls) if cls else {}

    def fld(off):
        return fields.get(off, f'/*+{off:#x}*/')

    # ---- empty body -------------------------------------------------------
    if mnem == ['ret']:
        return name, '{\n}', 90, 'single ret -- empty body (void)'

    # ---- constant return ------------------------------------------------
    if bm and bm[-1] == 'mov' and re.match(r'w0, #(0x)?[0-9a-f]+$', body[-1].op_str) and len(bm) == 1:
        k = int(body[-1].op_str.split('#')[1], 0)
        lit = {0: 'false', 1: 'true'}.get(k, str(k))
        return name, f'{{\n\treturn {lit};\n}}', 70, f'mov w0,#{k}; ret'

    # ---- null / float-zero / address-of-member returns ----------------
    if bm == ['mov'] and body[0].op_str == 'x0, #0':
        return name, '{\n\treturn NULL;\n}', 70, 'mov x0,#0; ret'
    if bm == ['movi'] and re.match(r'v0\.2s, #0$', body[0].op_str):
        return name, '{\n\treturn 0.0f;\n}', 70, 'movi v0,#0; ret'
    if bm == ['fmov'] and re.match(r's0, #1\.0', body[0].op_str):
        return name, '{\n\treturn 1.0f;\n}', 70, 'fmov s0,#1.0; ret'
    if bm == ['add'] and body[0].op_str.startswith('x0, x0, #'):
        off = imm(body[0].op_str)
        return name, f'{{\n\treturn &{fld(off)};\n}}', 60 if off in fields else 30, f'address of member +{off:#x}'

    # ---- pure tail call with no argument set-up -------------------------
    if bm == ['b'] and cls:
        tgt = syms.get(branch_target(body[0]), '')
        parts = comps(tgt) if tgt.endswith('Ev') else []
        if len(parts) >= 2:
            return name, '{\n\t__TAIL__ %s();\n}' % '::'.join(parts[-2:]), 65, 'tail call -> ' + tgt

    # ---- member accessor: ldr REG,[x0,#N]; ret ------------------------
    if len(body) == 1 and body[0].mnemonic in ('ldr', 'ldrb', 'ldrh', 'ldrsw', 'ldrsb', 'ldrsh'):
        mm = re.match(r'([wxsd])\d+, \[x0(?:, #(0x[0-9a-f]+|\d+))?\]', body[0].op_str)
        if mm:
            off = int(mm.group(2), 0) if mm.group(2) else 0
            return name, f'{{\n\treturn {fld(off)};\n}}', 75 if off in fields else 45, \
                f'ldr {mm.group(1)}0,[x0,+{off:#x}]  ({LDR_SZ.get(mm.group(1),"?")})'

    # ---- plain setter: str REG,[x0,#N]; ret --------------------------
    if len(body) == 1 and body[0].mnemonic in ('str', 'strb', 'strh'):
        mm = re.match(r'[wxsd]\d+, \[x0(?:, #\S+)?\]$', body[0].op_str)
        if mm:
            off = imm(body[0].op_str) or 0
            return name, f'{{\n\t{fld(off)} = i_arg;\n}}', 65 if off in fields else 40, \
                f'str into member +{off:#x}'

    # ---- negated flag getter: ldrb w0,[x0,#N]; eor w0,w0,#1; ret ---------
    if len(body) == 2 and [i.mnemonic for i in body] == ['ldrb', 'eor'] and re.match(r'w0, \[x0(?:, #\S+)?\]$', body[0].op_str) \
       and body[1].op_str == 'w0, w0, #1':
        off = imm(body[0].op_str) or 0
        return name, f'{{\n\treturn !{fld(off) if off in fields else f"%M{off:#x}%"};\n}}', 70 if off in fields else 40, f'ldrb [x0,+{off:#x}]; eor #1 -- negated flag'

    # ---- member-pointer tail call: ldr x0,[x0,#N]; mov args; b <method> ---
    if len(body) >= 2 and body[0].mnemonic == 'ldr' and body[-1].mnemonic == 'b' and cls \
       and re.match(r'x0, \[x0(?:, #\S+)?\]$', body[0].op_str) and all(i.mnemonic == 'mov' for i in body[1:-1]):
        tgt = syms.get(branch_target(body[-1]), '')
        got = _tail_args(tgt, body[1:-1])
        if got:
            off = imm(body[0].op_str) or 0
            return name, f'{{\n\t__TAIL__ {fld(off) if off in fields else f"%M{off:#x}%"}->{got};\n}}', 55 if off in fields else 35, f'member pointer +{off:#x}, tail call {tgt}'

    # ---- member tail-thunk: add x0,x0,#N; b <fn> ----------------------
    if bm == ['add', 'b'] and body[0].op_str.startswith('x0, x0, #'):
        off = imm(body[0].op_str)
        tgt = syms.get(branch_target(body[1]), '?')
        conf = 45 if off in fields else 30
        if re.search(r'aSERKS0?_$', tgt):          # operator=
            return name, f'{{\n\t{fld(off)} = i_arg;\n}}', conf, \
                f'assign into member +{off:#x} (operator= on {tgt})'
        return name, f'{{\n\t// {fld(off)}.<{tgt}>(...)\n}}', conf, \
            f'tail call on member +{off:#x} -> {tgt}'

    # ---- tail flag read: ldr w0,[x0,#N]; b <TestFlag|TeamsAreOpposing> --
    if bm == ['ldr', 'b'] and re.match(r'w0, \[x0(, #\S+)?\]', body[0].op_str):
        off = imm(body[0].op_str) or 0
        tgt = syms.get(branch_target(body[1]), '?')
        conf = 60 if off in fields else 40
        if '_Z8TestFlagI' in tgt:
            return name, f'{{\n\treturn TestFlag({fld(off)}, i_arg);\n}}', conf, \
                f'read member +{off:#x}, tail TestFlag'
        return name, f'{{\n\treturn {tgt.split("E")[0]}({fld(off)}, i_arg);\n}}', conf - 10, \
            f'read member +{off:#x}, tail call {tgt}'

    # ---- flag get/set: ... TestFlag / SetFlag ------------------------
    calls = [syms.get(branch_target(i), '') for i in ins if i.mnemonic in ('b', 'bl')]
    if any('_Z8TestFlagI' in c for c in calls) and mnem[-1] == 'ret':
        offs = [imm(i.op_str) for i in ins
                if i.mnemonic == 'ldr' and re.match(r'w0, \[x0, #', i.op_str)]
        off = offs[0] if offs else None
        f = fld(off) if off is not None else '/*flag member*/'
        return name, f'{{\n\treturn TestFlag({f}, /*FLAG*/);\n}}', 50, 'reads a member, calls TestFlag'
    if any('_Z7SetFlagI' in c for c in calls):
        offs = [imm(i.op_str) for i in ins
                if i.mnemonic == 'add' and i.op_str.startswith('x0, x0, #')]
        off = offs[0] if offs else None
        f = fld(off) if off is not None else '/*flag member*/'
        bit = [imm(i.op_str) for i in ins if i.mnemonic == 'mov' and i.op_str.startswith('w1, #')]
        return name, f'{{\n\tSetFlag({f}, /*FLAG={bit}*/, i_on);\n}}', 50, 'add on member, calls SetFlag'

    # ---- single virtual call ----------------------------------------
    vslots = []
    for a, b in zip(ins, ins[1:]):
        if a.mnemonic == 'ldr' and re.search(r'x\d+, \[x\d+\]$', a.op_str) \
           and b.mnemonic == 'ldr' and '#' in b.op_str:
            mm = re.search(r'#(0x[0-9a-f]+)', b.op_str)
            if mm:
                vslots.append(int(mm.group(1), 0))
    ncalls = sum(1 for i in ins if i.mnemonic in ('bl', 'blr', 'b', 'br'))
    if len(vslots) == 1 and ncalls == 1:
        return name, f'{{\n\t// one virtual call, vtable +{vslots[0]:#x}\n' \
                     f'\t// name it:  py -3 tools/vt.py names {cls}\n}}', 35, \
               f'single virtual dispatch at vtable +{vslots[0]:#x}'

    # ---- RT_CLASS machinery ---------------------------------------
    tail = name.split(cls or '', 1)[-1] if cls else name
    rtc = {
        '9StaticNewEv': ('return new %s;' % cls, 80),
        '8IsAbstractEv': ('return false;', 80),
        '8GetClassEv': ('return StaticGetClass();', 80),
    }
    if tail in rtc:
        src, conf = rtc[tail]
        return name, f'{{\n\t{src}\n}}', conf, 'RT_CLASS_IMPLEMENT boilerplate'
    if '15StaticClassInitEv' in name:
        return name, ('{\n\tREFLECTION_CLASSBUILDER_BEGIN(%s);\n'
                      '\tREFLECTION_CLASSBUILDER_RTCLASS_BIND;\n\n'
                      '\t\tREFLECTION_CLASSBUILDER_ANCESTOR(/*base*/);\n\n'
                      '\tREFLECTION_CLASSBUILDER_END(%s);\n}' % (cls, cls)), 45, \
               'looks like StaticClassInit -- fill the ancestor / fields'

    lits, pages, ncall = [], {}, 0
    for i in ins:
        if i.mnemonic == 'adrp':
            r, v = [x.strip() for x in i.op_str.split(',')]
            pages[r] = int(v.lstrip('#'), 0)
        elif i.mnemonic == 'add' and i.op_str.count(',') == 2:
            d, s, k = [x.strip() for x in i.op_str.split(',')]
            if d == s and s in pages and k.startswith('#') and d.startswith('x1'):
                try:
                    s_ = elf.cstr(pages[s] + int(k[1:], 0))
                    if s_ is not None:
                        lits.append(s_)
                except Exception:
                    pass
        elif i.mnemonic in ('bl', 'blr', 'br'):
            ncall += 1
    if len(lits) == 1 and 1 <= ncall <= 3 and re.fullmatch(r"[ -~]{1,40}", lits[0]) and not re.search(r'["\\%]', lits[0]) \
            and size <= 160 and not any(i.mnemonic in ('cbz', 'cbnz') or i.mnemonic.startswith('b.') for i in ins):
        return name, '{\n\treturn "%s";\n}' % lits[0], 55, 'returns the string literal "%s"' % lits[0]

    if len(lits) == 1 and 1 <= ncall <= 3 and re.fullmatch(r"[ -~]{1,40}", lits[0]) and not re.search(r'["\\%]', lits[0]) and size <= 200:
        ldr = [(imm(i.op_str)) for i in ins if i.mnemonic == 'ldrb' and re.match(r'w\d+, \[x\d+, #', i.op_str)]
        clr = [(imm(i.op_str)) for i in ins if i.mnemonic == 'strb' and i.op_str.startswith('wzr, [x')]
        both = [o for o in ldr if o in clr and o]
        nbr = sum(1 for i in ins if i.mnemonic in ('cbz', 'cbnz') or i.mnemonic.startswith('b.'))
        if len(both) == 1 and nbr <= 2:
            return name, '{\n\tif (%%M0x%x%%)\n\t\t%%M0x%x%% = false;\n\treturn "%s";\n}' % (both[0], both[0], lits[0]), 50, 'clears a byte member, returns a literal'

    return name, None, 0, f'{size} B, {len(ins)} insns -- no shape matched'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('symbols', nargs='*')
    ap.add_argument('--class', dest='cls', help='guess every method this class has')
    ap.add_argument('--templates', action='store_true',
                    help='with --class, also include template instantiations')
    args = ap.parse_args()

    elf = Elf(config.TARGET_LIB)
    syms = load_syms(elf)

    targets = list(args.symbols)
    if args.cls:
        pre = (f'_ZN{len(args.cls)}{args.cls}', f'_ZNK{len(args.cls)}{args.cls}')
        cand = {n for n in syms.values() if n.startswith(pre)}
        if not args.templates:
            cand = {n for n in cand if not re.search(r'I[A-Z0-9]', n)}
        targets += sorted(cand)

    if not targets:
        ap.error('give a symbol or --class NAME')

    hi = 0
    for sym in targets:
        nm, src, conf, why = guess(elf, syms, sym)
        col = GREEN if conf >= 70 else YELLOW if conf >= 40 else GREY
        print(f'{col}{conf:3d}%{OFF}  {BOLD}{nm}{OFF}')
        print(f'      {GREY}{why}{OFF}')
        if src:
            for ln in src.splitlines():
                print(f'      {ln}')
        print()
        hi = max(hi, conf)
    return 0 if hi else 1


if __name__ == '__main__':
    sys.exit(main())
