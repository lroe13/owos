#!/usr/bin/env python3
"""Install explicit source notices into a dedicated image documentation directory."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess


def safe(path):
    for item in (path.absolute(), *path.absolute().parents):
        if item.is_symlink():
            raise ValueError(f'Refusing symlink: {item}')
    return path


def install(repository, upstream, output):
    for path in (repository, upstream, output):
        safe(path)
    if output.resolve() == Path('/'):
        raise ValueError('Refusing filesystem root output')
    pin = re.search(r'^MIXXX_COMMIT=([0-9a-f]{40})$',
                    (repository / 'upstream/mixxx.env').read_text(), re.MULTILINE)
    revision = subprocess.check_output(
        ['git', '-C', str(upstream), 'rev-parse', 'HEAD'], text=True).strip()
    if pin is None or revision != pin.group(1):
        raise ValueError('Upstream checkout does not match repository pin')
    inputs = {'LICENSE': repository / 'LICENSE',
              'THIRD_PARTY_NOTICES.md': repository / 'THIRD_PARTY_NOTICES.md',
              'MIXXX-LICENSE': upstream / 'LICENSE', 'MIXXX-COPYING': upstream / 'COPYING'}
    payload = {}
    for name, path in inputs.items():
        safe(path)
        if not path.is_file():
            raise ValueError(f'Missing regular notice: {path}')
        safe(output / name)
        payload[name] = (subprocess.check_output(
            ['git', '-C', str(upstream), 'show', revision + ':' + path.name])
            if name.startswith('MIXXX-') else path.read_bytes())
    safe(output / 'NOTICE-MANIFEST.json')
    output.mkdir(parents=True, exist_ok=True)
    records = {}
    for name, data in payload.items():
        (output / name).write_bytes(data)
        records[name] = hashlib.sha256(data).hexdigest()
    (output / 'NOTICE-MANIFEST.json').write_text(json.dumps(
        {'mixxx_commit': revision, 'sha256': records,
         'status': 'Notice copies only; whole-image redistribution review remains required.'},
        indent=2) + '\n')
    return records


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('repository', 'upstream', 'output'):
        parser.add_argument('--' + name, type=Path, required=True)
    args = parser.parse_args()
    try:
        install(args.repository, args.upstream, args.output)
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        parser.exit(1, f'Notice installation failed: {error}\n')


if __name__ == '__main__':
    main()
