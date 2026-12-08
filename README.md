# PvZ2C

A matching decompilation of the PvZ2 CN 3.5.7 client library (`libSrc.so`,
`arm64-v8a`).

```
SHA256  12bbf37af8c9d6201d00c8267fef30f735f26ba5753e540e043d1ed849695377
size    110723808
```

The APK is archived at
<https://archive.org/details/pvz2c-all-tv-apk> (`pvz2c_TV_3.5.7_1612.apk`). Run
`python tools/setup.py extract` to download it and pull the library out, or pass
a local copy; that copy is read in place, never modified.

## Status

<!-- status -->
| | Code matched | Functions matched |
|---|---|---|
| PvZ2 | ![PvZ2 14.26%](https://img.shields.io/badge/PvZ2-14.26%25-orange) | 37,747 / 138,699 (27.22%) |
| SexyAppFramework | ![SexyAppFramework 64.64%](https://img.shields.io/badge/SexyAppFramework-64.64%25-green) | 7,078 / 7,716 (91.73%) |
| Third party | ![Third party 79.77%](https://img.shields.io/badge/Third%20party-79.77%25-brightgreen) | 1,934 / 2,354 (82.16%) |
| Total | ![Total 18.87%](https://img.shields.io/badge/Total-18.87%25-orange) | 46,759 / 148,769 (31.43%) |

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
