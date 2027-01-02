# PvZ2C

A matching decompilation of the PvZ2 CN 3.5.7 native libraries (`arm64-v8a`).

| Library | What it is | Size | SHA256 |
|---|---|---|---|
| `libSrc.so` | the game | 110,723,808 | `12bbf37af8c9d6201d00c8267fef30f735f26ba5753e540e043d1ed849695377` |
| `libxyTvControl64.so` | controller and remote support | 956,384 | `29ed893fb99f5bf9de32961bcbf2e52c53bb853e7668a9121c1fe91bdf6e53bf` |

The APK is archived at
<https://archive.org/details/pvz2c-all-tv-apk> (`pvz2c_TV_3.5.7_1612.apk`). Run
`python tools/setup.py extract` to download it and pull `libSrc.so` out, or pass
a local copy; that copy is read in place, never modified.

`libxyTvControl64.so` is not in the APK: the TV build downloads it when it runs.
Put a copy in `reference/`, then run
`python tools/setup.py scaffold --target libxyTvControl64`.

## Status

<!-- status -->
| `libSrc.so` | Code matched | Functions matched |
|---|---|---|
| PvZ2 | ![PvZ2 18.08%](https://img.shields.io/badge/PvZ2-18.08%25-orange) | 44,902 / 137,290 (32.71%) |
| SexyAppFramework | ![SexyAppFramework 96.99%](https://img.shields.io/badge/SexyAppFramework-96.99%25-brightgreen) | 8,322 / 8,382 (99.28%) |
| Third party | ![Third party 94.55%](https://img.shields.io/badge/Third%20party-94.55%25-brightgreen) | 2,084 / 2,179 (95.64%) |
| Total | ![Total 27.66%](https://img.shields.io/badge/Total-27.66%25-yellow) | 55,308 / 147,851 (37.41%) |

| `libxyTvControl64.so` | Code matched | Functions matched |
|---|---|---|
| xyGameTvControl | ![xyGameTvControl 100.00%](https://img.shields.io/badge/xyGameTvControl-100.00%25-brightgreen) | 460 / 460 (100.00%) |
| Third party | ![Third party 100.00%](https://img.shields.io/badge/Third%20party-100.00%25-brightgreen) | 218 / 218 (100.00%) |
| Total | ![Total 100.00%](https://img.shields.io/badge/Total-100.00%25-brightgreen) | 678 / 678 (100.00%) |

<sub>Code matched: share of code bytes that compile to the same instructions as the game.</sub>
<!-- /status -->

## Layout

```
Decomp/libSrc/              source of libSrc.so, one file per translation unit
Decomp/libxyTvControl64/    source of libxyTvControl64.so
tools/                      extract, configure, compile, disassemble, diff  (tools/README.md)
report.json                 committed progress baseline of both (make check fails on regression)
```

## Use

```
python tools/setup.py configure           # detect the toolchain, write config_local.py
python tools/progress.py            # compile Decomp/libSrc/, print the match percentage
python tools/progress.py --target libxyTvControl64    # the same for the TV library
python tools/progress.py Iceburg    # one class family
python tools/wd.py <sym> | <Class> <method>   # game vs ours, only what differs
```

`make` wraps the same commands — see the `Makefile`.

## Credits

### Code from open-source projects

| Project | License | Used for |
|---|---|---|
| [LolHacksRule/Prime](https://github.com/LolHacksRule/Prime) | MIT | `Decomp/libSrc/SexyAppFramework/` |
| [LolHacksRule/sexy](https://github.com/LolHacksRule/sexy), [LolHacksRule/SexyToolsArchive](https://github.com/LolHacksRule/SexyToolsArchive) | PopCap Framework License | original SexyAppFramework 1.x functions |
| [DOCaCola/EAWebKit-DC](https://github.com/DOCaCola/EAWebKit-DC) | BSD-3 | EA packages in `Decomp/libSrc/SexyAppFramework/EATech/` |
| [chargrove-dev/feast](https://github.com/chargrove-dev/feast) | Public domain | `Decomp/libSrc/SexyAppFramework/Feast/` |
| [jvanverth/essentialmath](https://github.com/jvanverth/essentialmath) | BSD-3 | `Sexy::Bezier` |
| [open-source-parsers/jsoncpp](https://github.com/open-source-parsers/jsoncpp) | MIT | `Sexy::JsonReader` |
| [google/open-vcdiff](https://github.com/google/open-vcdiff) | Apache 2.0 | `Decomp/libSrc/ThirdParty/open_vcdiff/` |
| [chronic8000/BeOS4-Ressurected](https://github.com/chronic8000/BeOS4-Ressurected) | Bitstream | FontFusion in `Decomp/libSrc/ThirdParty/CLibraries/fontfusion/` |
| [libpng 1.0.5](https://github.com/glennrp/libpng) | libpng | `Decomp/libSrc/ThirdParty/CLibraries/png/` |
| IJG libjpeg 6b | IJG | `Decomp/libSrc/ThirdParty/CLibraries/jpeg/` |
| [Lua 5.1.4](https://www.lua.org) | MIT | `Decomp/libSrc/ThirdParty/CLibraries/lua/` |
| [mpx/lua-cjson 2.1.0](https://github.com/mpx/lua-cjson) | MIT | `Decomp/libSrc/ThirdParty/CLibraries/cjson/` |
| [cocos2d/cocos2d-x](https://github.com/cocos2d/cocos2d-x) | MIT | tolua++ and toluafix in `Decomp/libSrc/ThirdParty/CLibraries/tolua/` |
| [GCC 4.9, Android NDK r10e](https://android.googlesource.com/toolchain/gcc) | GPL v3 + GCC Runtime Library Exception | libgcc, libsupc++, libiberty `cp-demangle.c` in `Decomp/libSrc/ThirdParty/` |