"""Run the session shell with isolated process stubs, never X11/systemd/audio.

These checks prove the session's retry bound, not an engine or display-manager
recovery guarantee. Only the fixed appliance state path is redirected.
"""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class SessionRecoveryTests(unittest.TestCase):
    def run_session(self, capture_status=0, engine_status=0, terminal_status=0):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            commands = root / 'bin'
            commands.mkdir()
            events = root / 'events.jsonl'
            stub = '#!' + sys.executable + '\n' + '''import json, os, pathlib, sys
name = pathlib.Path(sys.argv[0]).name
with open(os.environ['SESSION_EVENTS'], 'a') as events:
    events.write(json.dumps([name, sys.argv[1:]]) + '\\n')
if name == 'systemd-cat':
    status = int(os.environ['CAPTURE_STATUS'])
    if not status:
        with open(os.environ['SESSION_EVENTS'], 'a') as events:
            events.write(json.dumps(['engine', sys.argv[-1]]) + '\\n')
        status = int(os.environ['ENGINE_STATUS'])
    sys.exit(status)
if name == 'xterm':
    sys.exit(int(os.environ['TERMINAL_STATUS']))
'''
            for name in ('cat', 'xsetroot', 'xset', 'openbox', 'pulseaudio',
                         'systemd-cat', 'xterm'):
                path = commands / name
                path.write_text(stub)
                path.chmod(0o700)
            session = root / 'session'
            source = (ROOT / 'appliance/deck-os-session').read_text()
            session.write_text(source.replace('/var/lib/deck-os', str(root / 'state')))
            environment = dict(os.environ, PATH=f'{commands}:/usr/bin:/bin',
                               SESSION_EVENTS=str(events), CAPTURE_STATUS=str(capture_status),
                               ENGINE_STATUS=str(engine_status), TERMINAL_STATUS=str(terminal_status))
            result = subprocess.run(['/bin/sh', str(session)], env=environment,
                                    capture_output=True, text=True, timeout=10)
            return result, [json.loads(line) for line in events.read_text().splitlines()]

    def test_normal_exit_and_crash_status_open_recovery_once_without_retry(self):
        for status in (0, 1, 139):
            with self.subTest(status=status):
                result, events = self.run_session(engine_status=status)
                self.assertEqual(result.returncode, 0, result.stderr)
                names = [event[0] for event in events]
                self.assertEqual(names.count('engine'), 1)
                self.assertEqual(names.count('systemd-cat'), 1)
                self.assertEqual(names.count('xterm'), 1)
                self.assertLess(names.index('engine'), names.index('xterm'))

    def test_capture_failure_opens_recovery_without_starting_engine(self):
        result, events = self.run_session(capture_status=1)
        self.assertEqual(result.returncode, 0, result.stderr)
        names = [event[0] for event in events]
        self.assertNotIn('engine', names)
        self.assertEqual(names.count('systemd-cat'), 1)
        self.assertEqual(names.count('xterm'), 1)

    def test_recovery_terminal_failure_exits_without_retry(self):
        result, events = self.run_session(engine_status=139, terminal_status=1)
        self.assertEqual(result.returncode, 1)
        names = [event[0] for event in events]
        self.assertEqual(names.count('engine'), 1)
        self.assertEqual(names.count('xterm'), 1)


if __name__ == '__main__':
    unittest.main()
