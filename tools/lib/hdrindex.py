"""Map class name -> header path by scanning include/ once (cached in build/hdr_index.json)."""

import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

import config

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), os.pardir, os.pardir)
CACHE = os.path.join(config.BUILD, 'hdr_index.json')
DEF = re.compile(r'^\s*(?:class|struct)\s+(?:\w+\s+)?(\w+)\s*(?:final\s*)?(?::[^;{]*)?\{', re.M)


FOREIGN = {'wii', 'ps3', 'psp2', 'cafe', 'win32', 'win64', 'xenon', 'xbox', 'xbox360', 'durango', 'capilano', 'kettle',
           'orbis', 'mac', 'osx', 'macosx', 'winrt', 'unix', 'linux', 'stdc', 'windows', 'x86', 'x86_64', 'powerpc', 'ppc'}


def _rank(rel, name):
    """Own-name header first, then one outside another platform's folder, then the Android copy of the class's own header."""
    dirs = [d.lower() for d in rel.split('/')[:-1]]
    base = os.path.splitext(os.path.basename(rel))[0]
    return (base == name, not FOREIGN & set(dirs), 'android' in dirs and name.lower() in base.lower())


def build():
    idx = {}
    base = os.path.join(ROOT, 'include')
    for d, _, fs in os.walk(base):
        for f in fs:
            if not f.endswith(('.h', '.hpp')):
                continue
            p = os.path.join(d, f)
            try:
                text = open(p, encoding='utf-8', errors='replace').read()
            except OSError:
                continue
            rel = os.path.relpath(p, ROOT).replace(os.sep, '/')
            for m in DEF.finditer(text):
                name = m.group(1)
                if name not in idx or _rank(rel, name) > _rank(idx[name], name):
                    idx[name] = rel
    os.makedirs(config.BUILD, exist_ok=True)
    json.dump(idx, open(CACHE, 'w'))
    return idx


def load():
    if os.path.exists(CACHE) and os.path.getmtime(CACHE) > os.path.getmtime(os.path.join(ROOT, 'include')):
        return json.load(open(CACHE))
    return build()


def header_of(cls, idx=None):
    return (idx or load()).get(cls)
