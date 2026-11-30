#!/usr/bin/env python3
"""Apply the versioned Deck OS UI overlay only to the pinned Mixxx checkout."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
PIN = '3ebac449e7e5fe2a0186596657696e87ce8b0e56'


def git(source: Path, *args: str) -> bytes:
    return subprocess.check_output(['git', '-C', str(source), *args])


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def apply(source: Path) -> None:
    if git(source, 'rev-parse', 'HEAD').decode().strip() != PIN:
        raise ValueError('Mixxx checkout does not match the pinned commit')
    if git(source, 'remote', 'get-url', 'origin').decode().strip() != 'https://github.com/mixxxdj/mixxx.git':
        raise ValueError('Unexpected Mixxx origin')
    patches = sorted((ROOT / 'integration/mixxx').glob('*.patch'))
    paths = {line[6:] for patch in patches for line in patch.read_text().splitlines()
             if line.startswith('+++ b/')}
    original = {path: git(source, 'show', f'HEAD:{path}') for path in paths}
    expected = {}
    with tempfile.TemporaryDirectory(prefix='deck-ui-overlay-') as temporary:
        stage = Path(temporary)
        for name, data in original.items():
            target = stage / name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
        for patch in patches:
            subprocess.run(['git', 'apply', str(patch)], cwd=stage, check=True)
        expected.update({name: (stage / name).read_bytes() for name in paths})
    for file in (ROOT / 'integration/mixxx/src').rglob('*'):
        if file.is_symlink():
            raise ValueError(f'Refusing overlay symlink: {file}')
        if file.is_file():
            expected[str(file.relative_to(ROOT / 'integration/mixxx'))] = file.read_bytes()
    git_dir = Path(git(source, 'rev-parse', '--absolute-git-dir').decode().strip())
    marker = git_dir / 'deck-os-ui.json'
    previous = json.loads(marker.read_text()) if marker.exists() else {}
    changed = set(git(source, 'diff', '--name-only', 'HEAD').decode().splitlines())
    changed.update(git(source, 'ls-files', '--others', '--exclude-standard').decode().splitlines())
    if changed - expected.keys():
        raise ValueError('Refusing unrelated checkout changes: ' + ', '.join(sorted(changed - expected.keys())))
    for name, data in expected.items():
        target = source / name
        if target.is_symlink() or not target.resolve().is_relative_to(source):
            raise ValueError(f'Refusing escaping source path: {name}')
        if target.exists():
            current = target.read_bytes()
            if current not in (original.get(name), data) and digest(current) != previous.get(name):
                raise ValueError(f'Refusing edited source file: {name}')
    # Every source path has been checked before any checkout mutation.
    for name, data in expected.items():
        target = source / name
        target.parent.mkdir(parents=True, exist_ok=True)
        if not target.exists() or target.read_bytes() != data:
            target.write_bytes(data)
    marker.write_text(json.dumps({name: digest(data) for name, data in sorted(expected.items())}, indent=2) + '\n')
    print(f'Applied verified UI overlay to Mixxx {PIN}; {len(expected)} managed files')


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    args = parser.parse_args()
    try:
        if args.source.is_symlink():
            raise ValueError("Refusing symlinked source checkout")
        apply(args.source.resolve(strict=True))
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        parser.exit(1, f'UI overlay refused: {error}\n')


if __name__ == '__main__':
    main()
