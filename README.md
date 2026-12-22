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
| PvZ2 | ![PvZ2 17.25%](https://img.shields.io/badge/PvZ2-17.25%25-orange) | 44,120 / 137,227 (32.15%) |
| SexyAppFramework | ![SexyAppFramework 80.91%](https://img.shields.io/badge/SexyAppFramework-80.91%25-brightgreen) | 7,483 / 7,751 (96.54%) |
| Third party | ![Third party 79.98%](https://img.shields.io/badge/Third%20party-79.98%25-brightgreen) | 1,947 / 2,318 (83.99%) |
| Total | ![Total 22.63%](https://img.shields.io/badge/Total-22.63%25-orange) | 53,550 / 147,296 (36.36%) |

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

### Code from open-source projects

| Project | License | Used for |
|---|---|---|
| [LolHacksRule/Prime](https://github.com/LolHacksRule/Prime) | MIT | `src/SexyAppFramework/` |
| [LolHacksRule/sexy](https://github.com/LolHacksRule/sexy), [LolHacksRule/SexyToolsArchive](https://github.com/LolHacksRule/SexyToolsArchive) | PopCap Framework License | original SexyAppFramework 1.x functions |
| [DOCaCola/EAWebKit-DC](https://github.com/DOCaCola/EAWebKit-DC) | BSD-3 | EA packages in `src/SexyAppFramework/EATech/` |
| [chargrove-dev/feast](https://github.com/chargrove-dev/feast) | Public domain | `src/SexyAppFramework/Feast/` |
| [jvanverth/essentialmath](https://github.com/jvanverth/essentialmath) | BSD-3 | `Sexy::Bezier` |
| [open-source-parsers/jsoncpp](https://github.com/open-source-parsers/jsoncpp) | MIT | `Sexy::JsonReader` |
| [google/open-vcdiff](https://github.com/google/open-vcdiff) | Apache 2.0 | `src/ThirdParty/open_vcdiff/` |
| [chronic8000/BeOS4-Ressurected](https://github.com/chronic8000/BeOS4-Ressurected) | Bitstream | FontFusion in `src/ThirdParty/CLibraries/fontfusion/` |
| [libpng 1.0.5](https://github.com/glennrp/libpng) | libpng | `src/ThirdParty/CLibraries/png/` |
| IJG libjpeg 6b | IJG | `src/ThirdParty/CLibraries/jpeg/` |
| [Lua 5.1.4](https://www.lua.org) | MIT | `src/ThirdParty/CLibraries/lua/` |
| [mpx/lua-cjson 2.1.0](https://github.com/mpx/lua-cjson) | MIT | `src/ThirdParty/CLibraries/cjson/` |
| [cocos2d/cocos2d-x](https://github.com/cocos2d/cocos2d-x) | MIT | tolua++ and toluafix in `src/ThirdParty/CLibraries/tolua/` |
| [GCC 4.9, Android NDK r10e](https://android.googlesource.com/toolchain/gcc) | GPL v3 + GCC Runtime Library Exception | libgcc, libsupc++, libiberty `cp-demangle.c` in `src/ThirdParty/` |