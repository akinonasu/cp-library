import json
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

import yaml


WORKFLOW = Path(__file__).resolve().parents[1] / '.github/workflows/retry-macos.yml'
FAILURE = 'The job was not acquired by Runner of type hosted even after multiple attempts'
NOTICE = 'Due to capacity constraints, jobs targeting macOS arm64 runners may experience longer queue times.'


class MacOSRetryTests(unittest.TestCase):
    def setUp(self):
        self.workflow = yaml.safe_load(WORKFLOW.read_text())
        self.retry = self.workflow['jobs']['retry']
        self.run_info = dict(id=20, run_attempt=1, head_branch='main', event='push', conclusion='failure')
        self.job = dict(id=30, name='portable', labels=['macos-15'], conclusion='cancelled', runner_id=0, steps=[])
        self.annotations = [dict(annotation_level='failure', message=FAILURE),
                            dict(annotation_level='notice', message=NOTICE)]

    def test_trigger_and_limit(self):
        self.assertEqual(self.workflow[True], {'workflow_run': {'workflows': ['macOS portability'],
                                                               'types': ['completed']}})
        self.assertEqual(self.workflow['permissions'], {'actions': 'write', 'checks': 'read'})
        self.assertIn("github.event.workflow.path == '.github/workflows/macos-portability.yml'", self.retry['if'])
        self.assertIn("github.event.workflow_run.conclusion == 'failure'", self.retry['if'])
        self.assertIn('github.event.workflow_run.run_attempt < 5', self.retry['if'])
        self.assertEqual(len(self.retry['steps']), 1)
        self.assertNotIn('uses', self.retry['steps'][0])

    def requests(self, **latest):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / 'event').write_text(json.dumps({'workflow_run': self.run_info}))
            (root / 'jobs').write_text(json.dumps({'jobs': [self.job]}))
            (root / 'annotations').write_text(json.dumps(self.annotations))
            (root / 'latest').write_text(json.dumps({'workflow_runs': [self.run_info | latest]}))
            gh = root / 'gh'
            gh.write_text('''#!/bin/bash
case "$*" in
  "api repos/test/lib/actions/runs/20/attempts/1/jobs") cat jobs ;;
  "api repos/test/lib/check-runs/30/annotations") cat annotations ;;
  "api -X GET repos/test/lib/actions/workflows/macos-portability.yml/runs -f branch=main -f event=push -F per_page=1") cat latest ;;
  "api -X POST "*) echo "$*" >> requests ;;
  *) exit 1 ;;
esac
''')
            gh.chmod(0o700)
            env = dict(GITHUB_REPOSITORY='test/lib', GITHUB_EVENT_PATH='event', PATH=tmp + ':' + os.environ['PATH'])
            subprocess.run(['bash', '-c', self.retry['steps'][0]['run']], check=True, cwd=tmp, env=env,
                           stdout=subprocess.PIPE)
            return (root / 'requests').read_text().splitlines() if (root / 'requests').exists() else []

    def test_capacity_failure(self):
        self.assertEqual(self.requests(), ['api -X POST repos/test/lib/actions/jobs/30/rerun'])

    def test_unrelated_failures(self):
        for change in [dict(steps=[{'name': 'Check Apple Clang'}]), dict(runner_id=42),
                       dict(labels=['macos-15-intel']), dict(conclusion='failure'), dict(name='scope')]:
            with self.subTest(change=change):
                original = self.job
                self.job = original | change
                self.assertEqual(self.requests(), [])
                self.job = original

    def test_requires_both_annotations(self):
        original = self.annotations
        for self.annotations in ([], original[:1], original[1:]):
            self.assertEqual(self.requests(), [])

    def test_stale_attempt(self):
        for latest in [dict(id=21), dict(run_attempt=2), dict(conclusion='success')]:
            self.assertEqual(self.requests(**latest), [])
