import argparse
from concurrent.futures import ProcessPoolExecutor, as_completed
import hashlib
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import unittest

from ci import environment_key, no_cache_context


ROOT = Path(__file__).resolve().parent.parent


def fingerprint(root, environment):
    names = subprocess.check_output(['git', '-C', str(root), 'ls-files', '--cached', '--others', '--exclude-standard', '-z'])
    inputs = []
    for name in sorted(set(names.decode().split('\0')) - {''}):
        if name.startswith('docs/') or name in ('README.md', 'AGENTS.md'):
            continue
        path = root / name
        inputs.append([name, hashlib.sha256(path.read_bytes()).hexdigest() if path.is_file() else None])
    return hashlib.sha256(json.dumps([1, environment, inputs], sort_keys=True).encode()).hexdigest()


def run(root, path, key, *, enabled=True, force=False):
    try:
        previous = json.loads(path.read_text())
    except (OSError, ValueError):
        previous = {}
    if enabled and not force and previous == {'version': 1, 'fingerprint': key}:
        print('Reusing successful CI support tests with matching sources and tools', flush=True)
        return
    subprocess.run([sys.executable, '.verify-helper/support_tests.py', 'suite'], cwd=root, check=True)
    if enabled:
        path.write_text(json.dumps({'version': 1, 'fingerprint': key}) + '\n')


def modules(root):
    return sorted(path.stem for path in (root / '.verify-helper').glob('*_test.py')
                  if path.stem != 'code_highlight_test')


def run_module(name):
    output = io.StringIO()
    tests = unittest.defaultTestLoader.loadTestsFromName(name)
    result = unittest.TextTestRunner(stream=output).run(tests)
    return result.wasSuccessful(), output.getvalue()


def run_suite(root):
    names = modules(root)
    heavy = ('implementation_variant_bundle_test', 'bundle_test', 'compiler_warnings_test', 'fps_constexpr_test')
    names.sort(key=lambda name: heavy.index(name) if name in heavy else len(heavy))
    success = True
    with ProcessPoolExecutor(max_workers=3) as pool:
        pending = {pool.submit(run_module, name): name for name in names}
        for task in as_completed(pending):
            passed, log = task.result()
            print(pending[task], log, sep='\n', file=sys.stderr, flush=True)
            success &= passed
    return success


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('command', choices=('key', 'run', 'suite'))
    parser.add_argument('--state', type=Path, default=ROOT / '.verify-helper/support-state.json')
    args = parser.parse_args()
    if args.command == 'suite':
        sys.exit(not run_suite(ROOT))
    key = fingerprint(ROOT, environment_key())
    if args.command == 'key':
        if os.environ.get('GITHUB_OUTPUT'):
            with open(os.environ['GITHUB_OUTPUT'], 'a') as output:
                output.write('key=' + key + '\n')
        print('CI support test key: ' + key, flush=True)
    else:
        run(ROOT, args.state, key, enabled=not no_cache_context(), force=os.environ.get('VERIFY_FULL') == 'true')


if __name__ == '__main__':
    main()
