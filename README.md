# PvZ2C

A matching decompilation of the PvZ2 CN 3.5.7 client library (`libSrc.so`,
`arm64-v8a`).

```
SHA256  12bbf37af8c9d6201d00c8267fef30f735f26ba5753e540e043d1ed849695377
size    110723808
```

The APK is archived at
<https://archive.org/details/com.popcap.pvz2cthdxy51>. Pull the library out
with `python tools/setup.py extract <apk-or-zip>`; it is read in place, never
modified.

## Status

<!-- status -->
| | Code matched | Functions matched |
|---|---|---|
| PvZ2 | ![PvZ2 13.50%](https://img.shields.io/badge/PvZ2-13.50%25-orange) | 37,511 / 139,331 (26.92%) |
| SexyAppFramework | ![SexyAppFramework 40.05%](https://img.shields.io/badge/SexyAppFramework-40.05%25-yellow) | 5,084 / 9,016 (56.39%) |
| Third party | ![Third party 71.64%](https://img.shields.io/badge/Third%20party-71.64%25-green) | 1,806 / 2,352 (76.79%) |
| Total | ![Total 16.53%](https://img.shields.io/badge/Total-16.53%25-orange) | 44,401 / 150,699 (29.46%) |

<sub>Code matched: share of code bytes that compile to the same instructions as the game.</sub>
<!-- /status -->

## Layout

```
src/           the reconstructed source, one file per translation unit
tools/         extract, configure, compile, disassemble, diff  (tools/README.md)
report.json    committed progress baseline (make check fails on regression)
```

## Use

```
python tools/setup.py configure           # detect the toolchain, write config_local.py
python tools/progress.py            # compile src/, print the match percentage
python tools/progress.py Iceburg    # one class family
python tools/wd.py <sym> | <Class> <method>   # game vs ours, only what differs
```

`make` wraps the same commands — see the `Makefile`.

## Credits

- [LolHacksRule/Prime](https://github.com/LolHacksRule/Prime) (MIT): reference for `src/SexyAppFramework/`.
- [DOCaCola/EAWebKit-DC](https://github.com/DOCaCola/EAWebKit-DC): EA packages in `src/SexyAppFramework/EATech/` (BSD-3).
- C libraries in `src/ThirdParty/CLibraries/`, original sources compiled as C: libpng 1.0.5 (libpng license),
  IJG libjpeg 6b (IJG license), [Lua 5.1.4](https://www.lua.org) (MIT),
  [lua-cjson 2.1.0](https://github.com/mpx/lua-cjson) (MIT), tolua++ and toluafix from
  [cocos2d-x](https://github.com/cocos2d/cocos2d-x) (MIT).
- GCC 4.9 runtime as shipped in Android NDK r10e
  ([AOSP toolchain/gcc](https://android.googlesource.com/toolchain/gcc)): libgcc (soft-fp, DWARF unwinder) in
  `src/ThirdParty/CLibraries/libgcc/`, libsupc++ and libiberty `cp-demangle.c` in `src/ThirdParty/cxxabi/` and
  `src/ThirdParty/std/` (GPL v3 with the GCC Runtime Library Exception).
