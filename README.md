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
| PvZ2 | ![PvZ2 13.49%](https://img.shields.io/badge/PvZ2-13.49%25-orange) | 37,500 / 135,668 (27.64%) |
| SexyAppFramework | ![SexyAppFramework 38.93%](https://img.shields.io/badge/SexyAppFramework-38.93%25-yellow) | 5,033 / 9,013 (55.84%) |
| Third party | ![Third party 2.02%](https://img.shields.io/badge/Third%20party-2.02%25-red) | 164 / 9,899 (1.66%) |
| Total | ![Total 14.93%](https://img.shields.io/badge/Total-14.93%25-orange) | 42,697 / 154,580 (27.62%) |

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
