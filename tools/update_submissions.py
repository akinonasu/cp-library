"""Regenerate the standalone C++ sources listed in submissions/sources.tsv."""

import argparse
import os
from pathlib import Path
import sys

from onlinejudge_verify.languages.list import get


ROOT = Path(__file__).resolve().parents[1]
OUTPUT = Path('submissions')


def sources():
    entries = {}
    for line in (OUTPUT / 'sources.tsv').read_text().splitlines():
        name, source = line.split('\t')
        target = OUTPUT / name
        if target.name != name or target.suffix != '.cpp' or target in entries or target.is_symlink():
            raise ValueError(f'Invalid or duplicate submission: {name}')
        if Path(source).parent != Path('test') or not source.endswith('.test.cpp') or not Path(source).is_file():
            raise ValueError(f'Invalid or missing source for {name}: {source}')
        entries[target] = Path(source)
    unknown = set(OUTPUT.glob('*.cpp')) - entries.keys()
    if unknown:
        raise ValueError(f'Unregistered submissions: {sorted(unknown)}')
    return entries


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true', help='Report outdated files without writing')
    args = parser.parse_args()
    os.chdir(ROOT)
    entries = sources()
    changes = {}
    for target, source in entries.items():
        code = get(source).bundle(source, basedir=ROOT, options={'include_paths': [ROOT]})
        if not target.exists() or target.read_bytes() != code:
            changes[target] = code
    for target, code in changes.items():
        print(target)
        if not args.check:
            target.write_bytes(code)
    print(f'{len(changes)} of {len(entries)} submissions {"outdated" if args.check else "updated"}')
    return int(args.check and bool(changes))


if __name__ == '__main__':
    sys.exit(main())
