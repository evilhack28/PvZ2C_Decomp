"""Rewrite the README status box from report.json, one row per top-level folder of a library, then the library's total."""
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import config

REPORT = config.REPORT
README = os.path.join(config.HERE, 'README.md')
BEGIN, END = '<!-- status -->', '<!-- /status -->'
LABELS = {'ThirdParty': 'Third party'}


def color(pct):
    for limit, name in ((75, 'brightgreen'), (50, 'green'), (25, 'yellow'), (10, 'orange')):
        if pct >= limit:
            return name
    return 'red'


def badge(label, pct):
    text = label.replace('-', '--').replace(' ', '%20')
    return f'![{label} {pct:.2f}%](https://img.shields.io/badge/{text}-{pct:.2f}%25-{color(pct)})'


def row(label, code, code_total, fn, fn_total):
    pct = 100 * code / code_total if code_total else 0
    fpct = 100 * fn / fn_total if fn_total else 0
    return f'| {label} | {badge(label, pct)} | {fn:,} / {fn_total:,} ({fpct:.2f}%) |'


def table(report):
    lines = []
    for lib, m in report['libs'].items():
        sums = {}
        for unit in report['units']:
            parts = unit['name'].split('/')
            if parts[1] == lib and len(parts) > 3:      # Decomp/<lib>/<folder>/...
                s = sums.setdefault(parts[2], [0, 0, 0, 0])
                s[0] += unit['matched_code']
                s[1] += unit['total_code']
                s[2] += unit['matched_functions']
                s[3] += unit['total_functions']
        lines += [f'| `{lib}.so` | Code matched | Functions matched |', '|---|---|---|']
        lines += [row(LABELS.get(key, key), *sums[key]) for key in sorted(sums, key=lambda k: (k == 'ThirdParty', k))]
        lines += [row('Total', m['matched_code'], m['total_code'], m['matched_functions'], m['total_functions']), '']
    lines.append('<sub>Code matched: share of code bytes that compile to the same instructions as the game.</sub>')
    return '\n'.join(lines)


def main():
    if sys.argv[1:]:
        # takes no arguments: `-h` or a stray word must not rewrite the README
        sys.exit(__doc__ + '\n  (no arguments: run `python tools/badges.py` to rewrite the README box)')
    with open(REPORT, encoding='utf-8') as f:
        report = json.load(f)
    with open(README, encoding='utf-8') as f:
        text = f.read()
    block = f'{BEGIN}\n{table(report)}\n{END}'
    pattern = re.compile(re.escape(BEGIN) + '.*?' + re.escape(END), re.S)
    if pattern.search(text):
        text = pattern.sub(lambda _: block, text)
    else:
        text = text.replace('\n## Layout', f'\n## Status\n\n{block}\n\n## Layout', 1)
    with open(README, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)
    print(table(report))


if __name__ == '__main__':
    main()
