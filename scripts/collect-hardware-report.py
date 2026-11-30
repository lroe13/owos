#!/usr/bin/env python3
"""Collect read-only Linux diagnostics into a new internal-storage directory."""
import argparse
import json
from pathlib import Path
import platform
import shutil
import subprocess
from datetime import datetime, timezone

COMMANDS = {
    'kernel': ['uname', '-a'],
    'cpu': ['lscpu'],
    'memory': ['free', '-h'],
    'usb': ['lsusb'],
    'usb-tree': ['lsusb', '-t'],
    'storage': ['lsblk', '-o', 'NAME,SIZE,FSTYPE,LABEL,MOUNTPOINTS'],
    'audio': ['aplay', '-l'],
    'midi': ['amidi', '-l'],
    'temperature': ['vcgencmd', 'measure_temp'],
    'throttling': ['vcgencmd', 'get_throttled'],
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', required=True, type=Path,
                        help='New directory on internal writable storage, never the music USB')
    args = parser.parse_args()
    if platform.system() != 'Linux':
        parser.error('Run on the target Linux appliance; host results are not Pi evidence')
    if args.output.exists() or args.output.is_symlink():
        parser.error('Output must be a new directory; existing reports are preserved')
    args.output.mkdir(parents=True)
    results = {}
    for name, command in COMMANDS.items():
        if shutil.which(command[0]) is None:
            results[name] = {'status': 'UNAVAILABLE', 'command': command}
            continue
        try:
            completed = subprocess.run(command, capture_output=True, text=True,
                                       timeout=15, check=False)
            (args.output / (name + '.txt')).write_text(completed.stdout + completed.stderr)
            results[name] = {'status': 'COLLECTED' if completed.returncode == 0 else 'ERROR',
                             'exit_code': completed.returncode, 'command': command}
        except (OSError, subprocess.TimeoutExpired) as error:
            results[name] = {'status': 'ERROR', 'command': command, 'error': str(error)}
    for name in ('/etc/os-release', '/usr/share/doc/deck-os/SOURCE-COMMIT',
                 '/usr/share/doc/deck-os/SOURCE-COMMIT.txt',
                 '/usr/share/doc/deck-os/mixxx-build.txt'):
        source = Path(name)
        if source.is_file():
            shutil.copyfile(source, args.output / source.name)
    report = {'collected_at_utc': datetime.now(timezone.utc).isoformat(),
              'scope': 'Environment diagnostics only; no functional test has passed automatically',
              'commands': results}
    (args.output / 'collection.json').write_text(json.dumps(report, indent=2) + '\n')
    print(f'Diagnostics saved to {args.output}. Review before sharing; record functional results separately.')


if __name__ == '__main__':
    main()
