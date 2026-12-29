"""units.<lib>.json and stub .cpp files of a small library (setup.py scaffold --target NAME): one file per class."""

import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

import config
from lib.pvzelf import Elf
from lib.setup_scaffold import write_stub
from recon import demangle

APP, JNI, CJSON = 'xyGameTvControl', 'ThirdParty/JniHelpers', 'ThirdParty/cJSON'

# class (or namespace) -> folder; the file has the class's name
CLASSES = {
    **dict.fromkeys(['ActivityThread', 'ControlWidget', 'Dispatch', 'GameConfigView', 'GameFileParse', 'GameFocusData',
                     'GameHelper', 'GameLogic', 'GameUtils', 'HandWidget', 'JniInteractive', 'KeyEventListener',
                     'MessageListener', 'Sexy::MyButtonWidget', 'XYGameData', 'XYRect', 'YTS'], APP),
    **dict.fromkeys(['spotify::jni::' + c for c in (
        'ByteArray', 'ClassRegistry', 'JavaClass', 'JavaClassLoader', 'JavaClassUtils', 'JavaExceptionUtils',
        'JavaString', 'JavaStringArray', 'JavaThreadUtils', 'NativeObject', 'ShortArray')], JNI),
}

# class -> the file it shares with another class
SHARED = {'MessageListener': 'KeyEventListener',   # one static id counter for both (0xf9268)
          'spotify::jni::JavaClassLoader': 'JavaClassUtils'}   # a class inside that .cpp in the original source

# functions outside a class: pattern on the demangled name -> file
FREE = [
    (r'^(JNI_On|Java_)', f'{APP}/JniInteractive.cpp'),
    (r'^(XYDir2|KeyCode2Dir|Num2XY|CheckKeyIs)', f'{APP}/GameLogic.cpp'),
    (r'^cJSONUtils', f'{CJSON}/cJSON_Utils.cpp'),
    (r'^cJSON', f'{CJSON}/cJSON.cpp'),
    (r'^jniHelpers', f'{JNI}/JniHelpers.cpp'),
]


def home(plain):
    """File of a function, None for runtime code and copies of the game's inline functions."""
    name = re.sub(r'^(non-virtual thunk to|virtual thunk to) ', '', plain)
    for pattern, path in FREE:
        if re.match(pattern, name):
            return path
    if name.startswith('std::') or ' std::' in name.split('(')[0]:
        return None
    for cls, folder in CLASSES.items():
        if name.startswith(cls + '::'):
            return f'{folder}/{SHARED.get(cls, cls.split("::")[-1])}.cpp'
    return None


def main():
    syms = sorted({(n, s) for n, v, s, sh, t in Elf(config.TARGET_LIB).symbols() if t == 2 and sh and s})
    names = demangle('\n'.join(n for n, _ in syms)).split('\n')
    files, left_out = {}, []
    for (sym, size), plain in zip(syms, names):
        path = home(plain)
        if path:
            files.setdefault(path, []).append([sym, size])
        else:
            left_out.append(sym)
    units, owner, made = {}, {}, 0
    for path, funcs in sorted(files.items()):
        rel = f'{config.SRC_REL}/{path}'
        units[rel] = {'original': path, 'code': sum(s for _, s in funcs), 'funcs': sorted(funcs, key=lambda f: -f[1])}
        owner.update((sym, rel) for sym, _ in funcs)
        if not os.path.exists(os.path.join(config.SRC, path)):
            write_stub('src/' + path, path, funcs)
            made += 1
    if os.path.exists(config.UNITS):
        # hand moves of functions between files stay
        owner.update({k: v for k, v in json.load(open(config.UNITS)).get('method_owner', {}).items() if k in owner})
    with open(config.UNITS, 'w') as f:
        json.dump({'units': units, 'unplaced': {}, 'nonclass': {}, 'generated': left_out, 'method_owner': owner}, f)
    print(f'{len(units)} files, {len(owner)} functions, {sum(u["code"] for u in units.values())} B; '
          f'{len(left_out)} runtime or inlined-header functions left out; {made} stubs written')


if __name__ == '__main__':
    main()
