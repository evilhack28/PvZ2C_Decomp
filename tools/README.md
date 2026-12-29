# tools

All Python, all driven by `config.py` (which reads the per-machine
`config_local.py` written by `configure.py`).

The repo root also has `first_diff.py` (what is left across the whole tree,
biggest first). `make` wraps all of this — see the top-level `Makefile`.

## Setup

| tool | what it does |
| --- | --- |
| `extract.py <apk>` | pull `libSrc.so` out of the 3.5.7 APK (path or url), verify SHA256 |
| `configure.py` | find the NDK and `libSrc.so`, write `config_local.py` |
| `config.py` | paths and build flags; imported by everything else |
| `scaffold.py` | regenerate the stubs under `Decomp/<lib>/` + the units file from the library; `--target libxyTvControl64` for the TV library |
| `genstage.py <Name>` | scaffold `<Name>Stage.cpp` -- RT_CLASS boilerplate for the stage / properties pair |

## Progress

| tool | what it does |
| --- | --- |
| `progress.py` | compile all of `Decomp/libSrc/` (`--target libxyTvControl64`: the TV library), diff every function; `<File>.cpp --quiet`, `--report`, `--check` |
| `chk.py <file.cpp> [-d] [pat]` | one compile, match state of every function in the file |
| `plant.py <Name>` | one plant's methods: matched / near / not written, with `--todo`, `--calls`, `--callers` |
| `m.py <file.cpp>` | compile one translation unit, diff every function it shares with the game |
| `ltodiff.py <src>... -f <sym>` | whole-program `-flto` diff, for the LTO-sensitive list |

## One function at a time

| tool | what it does |
| --- | --- |
| `wd.py <sym>...` / `<Class> <method>...` / `<file.cpp> <sym>...` | only the instructions that still differ; one compile for many functions. `-s` source + header decl, `--asm [--ours]` clean listing, `--shape` mnemonics only, `-a` all lines, `-c N` context, `-n N` diff line cap (default 60, 0 = none) |
| `recon.py <sym \| 0xADDR>` | decompile (Ghidra or IDA) + annotated game asm, members / vslots / calls named; an address inside a function shows that function, an unnamed one runs to the next symbol |
| `ref.py <Class::method \| sym> [-l] [-n N]` | the original source of a function in `reference/source` (EA packages, SexyFramework, Prime, ...), overloads ranked by parameter types; `--file <src.cpp>` = which reference files hold a unit's functions. Index cached in `build/ref_index.json` (`--rebuild`, ~4 s) |
| `at.py <0xADDR \| sym \| sym+0xOFF>... [-n BYTES]` | what is at a game address: section, owning symbol, utf-8/16/32 string, hex, each 8-byte word as a pointer (dynamic relocations included), int/float |
| `oracle.py <Script> [args]` | run an `oracle_scripts/` script (`RawFn`, `Grep`, `XrefsTo`, `WhoWrites`, ...) on this machine's Ghidra or IDA 9.x; `--list` names them |
| `explain.py <sym>` | annotated disassembly: floats resolved, member offsets labelled, unnamed clones followed |
| `guess.py <sym>` / `--class <Name>` | a draft body from the function's shape (empty, accessor, flag, forwarder, RT_CLASS). A start, never an answer |
| `autofill.py <file.cpp> [--dry]` | write missing methods, keep only what compiles to OK |
| `permute.py <Class> <method> [--variants F [--apply]]` | hill-climb one function, or score hand-written variants in parallel; `--apply` writes the best variant; with `--variants` the body need not be in the .cpp yet |
| `reflect.py <Class> [--cpp]` | a `StaticClassInit` straight to `REFLECTION_CLASSBUILDER` lines |

## Cleaning source

| tool | what it does |
| --- | --- |
| `tidy.py [file.cpp...]` | all of the below (layout only when given < 20 files) |
| `tidy.py args` | rename `i_arg` placeholders to the header's parameter names |
| `tidy.py nums [--report]` | `(Enum)N`, `case N:`, `x == N`, `x = N;` on enum-typed values -> the enumerator; kept only if the object is byte-identical. `--report` lists literals it could not type |
| `tidy.py layout <file>...` | group a file into Lifecycle / Reflection / Accessors / Logic sections |

## Layout and vtables

| tool | what it does |
| --- | --- |
| `off.py <Class> [member...]` | `offsetof` / `sizeof` from the headers; `--all` every declared field |
| `decl.py <Class> [member...]` / `decl.py --find <regex> [--in src]` | one class's declaration from its header, comments stripped, with line numbers (only lines naming the given members); `--find` = capped search (40 hits, 160 chars). Use instead of grep/sed/cat on headers |
| `prewarm.py <dir|file.cpp> [--dry]` | fill recon.py's Ghidra cache for every unmatched function there, 80 per JVM (22 functions: 12 s instead of ~190 s); afterwards `recon.py` takes ~1 s instead of ~8.6 s. Run in the background at the start of a folder |
| `off.py <Class> --game` | the game's reflected field offsets vs the headers; every delta must be `+0` |
| `vt.py <Class>` | our vtable vs the game's (falls back to `names` when our build emits none). `Sexy::ImageFont` or bare `ImageFont`: the namespace comes from the game symbols (same in `off.py`) |
| `vt.py names <Class>` | slot numbering by symbol name; says where missing declarations belong |
| `vt.py slot <Class> [0xOFF\|method...]` | which no-argument virtual compiles to an offset (ICF-proof naming) |
| `vt.py expr ['<params>' '<call>']...` | same for virtuals that take arguments |
| `vt.py fix <Class>... [--chain]` | pad a header until its slots and size agree with the game |

Headers are found automatically (`lib/hdrindex.py`); `--hdr <path>` overrides.

## Running in the game

| tool | what it does |
| --- | --- |
| `hybrid.py <src.cpp>...` | build `libpvzours.so` from matched functions + a Frida loader; `hybrid.py run [s]` launches it |
| `trace/` | Frida boot traces (`trace_run.py`, `trace_live.py`, `trace_all.py`) and their results |
| `mods/` | cheat menus (3.5.7 / 4.2.4 / 9.6.1), console, and the 4.2.4 / 9.6.1 RE scripts (local only) |

## Layout

```
tools/*.py            the commands above (plus config.py / config_local.py)
tools/lib/            modules the commands import, never run directly:
                      asmdiff (normaliser), pvzelf (ELF reader), fastcc (cached /
                      PCH compiles), hdrindex, fields, layout, foldcopy, ctorinit
tools/oracle_scripts/ ghidra/*.java and ida/*.py: the same scripts for each
                      decompiler (same arguments, same output); ida_api.py is the
                      IDA side, asmtext.py prints capstone in Ghidra's syntax
tools/trace/          Frida boot traces
```

Import a library as `from lib import pvzelf` (run from `tools/`, or put
`tools/` on `sys.path`). Oracle script addresses are the decompiler's own:
ref-lib + `GHIDRA_ADDR_BIAS` / `IDA_ADDR_BIAS`.
