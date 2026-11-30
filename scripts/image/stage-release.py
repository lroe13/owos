#!/usr/bin/env python3
"""Stage explicit development-release inputs into a new directory, never a device."""
import argparse
import gzip
import hashlib
import lzma
from pathlib import Path, PurePosixPath
import re
import shutil
import stat
import subprocess
import tarfile
import json

BOOT_FILES = ('kernel8.img', 'initramfs8', 'bcm2711-rpi-4-b.dtb', 'bcm2711-rpi-4-b-emulator.dtb')
CHUNK = 1024 * 1024


def no_symlinks(path: Path) -> None:
    for part in (path.absolute(), *path.absolute().parents):
        if part.is_symlink():
            raise ValueError(f'Refusing symlink path: {part}')


def regular(path: Path) -> Path:
    no_symlinks(path)
    if not stat.S_ISREG(path.stat().st_mode):
        raise ValueError(f'Require a regular file: {path}')
    return path.resolve()


def git(root: Path, *args: str) -> bytes:
    return subprocess.check_output(['git', '-C', str(root), *args])


def file_record(path: Path) -> dict:
    with path.open('rb') as stream:
        checksum = hashlib.file_digest(stream, 'sha256').hexdigest()
    return {'bytes': path.stat().st_size, 'sha256': checksum}


def source_info(root: Path, revision: str) -> tuple[str, bytes]:
    commit = git(root, 'rev-parse', '--verify', '--end-of-options', revision + '^{commit}').decode().strip()
    if commit == git(root, 'rev-parse', 'HEAD').decode().strip() and git(
            root, 'status', '--porcelain', '--untracked-files=normal').strip():
        raise ValueError('HEAD source must have a clean worktree')
    names = git(root, 'ls-tree', '-r', '--name-only', '-z', commit).split(b'\0')
    for name in names:
        path = PurePosixPath(name.decode())
        if any(part in ('.git', '.cache', 'build') for part in path.parts) or path.name in (
                'id_ed25519', 'id_rsa', 'id_dsa', 'id_ecdsa'):
            raise ValueError(f'Refusing generated or credential source path: {path}')
    # Reject PEM headers and embedded headers followed by real base64 lines.
    # Quoted header-only regression fixtures are not secret material.
    header = rb'-----BEGIN ([A-Z]+ )?PRIVATE KEY-----'
    keys = subprocess.run(['git', '-C', str(root), 'grep', '-l', '-z', '-E',
                           '-e', header.decode(), commit, '--'], capture_output=True)
    if keys.returncode not in (0, 1):
        raise ValueError('Unable to inspect source snapshot for private keys')
    for object_name in keys.stdout.split(b'\0'):
        if not object_name:
            continue
        content = git(root, 'show', object_name.decode())
        if (re.search(rb'^' + header + rb'\r?$', content, re.MULTILINE)
                or re.search(header + rb'[^\r\n]*\r?\n[ \t]*[A-Za-z0-9+/]{16,}={0,2}(?:\r?\n|$)', content)):
            raise ValueError('Source snapshot contains a private-key header')
    return commit, git(root, 'show', commit + ':upstream/mixxx.env')


def stage(raw: Path, boot: Path, repository: Path, revision: str, validation: Path,
          packages: Path, build_log: Path, output: Path, validated: bool = False,
          license_inventory: Path | None = None, version: str = '0.0.1') -> dict:
    if not re.fullmatch(r'[0-9]+\.[0-9]+\.[0-9]+(?:-[A-Za-z0-9][A-Za-z0-9.-]*)?', version):
        raise ValueError('Invalid release version')
    raw, validation, packages, build_log = map(regular, (raw, validation, packages, build_log))
    with raw.open('rb') as stream:
        signature = stream.read(6)
    if signature.startswith((b'\xfd7zXZ\x00', b'QFI\xfb', b'\x1f\x8b')):
        raise ValueError('Raw input must not be compressed or qcow2')
    no_symlinks(output)
    no_symlinks(repository)
    no_symlinks(boot)
    if output.exists() or not output.parent.is_dir():
        raise ValueError('Require a new output directory with an existing parent')
    boot_paths = [regular(boot / name) for name in BOOT_FILES]
    commit, pin = source_info(repository, revision)
    upstream = re.search(rb'^MIXXX_COMMIT=([0-9a-f]{40})$', pin, re.MULTILINE)
    if upstream is None:
        raise ValueError('Source snapshot lacks an exact upstream Mixxx pin')
    license_files = []
    if license_inventory is not None:
        no_symlinks(license_inventory)
        if not license_inventory.is_dir():
            raise ValueError('License inventory must be a directory')
        for path in sorted(license_inventory.rglob('*')):
            no_symlinks(path)
            if path.is_file():
                regular(path)
                license_files.append(path)
    if output.resolve().is_relative_to(repository.resolve() / '.git'):
        raise ValueError('Output must not be inside Git metadata')
    notices = {name: git(repository, 'show', commit + ':' + name)
               for name in ('LICENSE', 'THIRD_PARTY_NOTICES.md')}
    output.mkdir()
    for name, data in notices.items():
        (output / name).write_bytes(data)
    (output / 'INCOMPLETE').write_text('Staging in progress; do not distribute.\n')
    (output / 'SOURCE-COMMIT.txt').write_text(commit + '\n')
    (output / 'UPSTREAM-PIN.env').write_bytes(pin)
    with (output / 'deck-os-source.tar.gz').open('wb') as target:
        with gzip.GzipFile(fileobj=target, mode='wb', mtime=0) as compressed:
            with subprocess.Popen(['git', '-C', str(repository), 'archive', '--format=tar',
                                   '--prefix=deck-os/', commit], stdout=subprocess.PIPE) as process:
                shutil.copyfileobj(process.stdout, compressed, CHUNK)
                if process.wait() != 0:
                    raise ValueError('Git source archive failed')
    with tarfile.open(output / 'deck-os-source.tar.gz', 'r|gz') as archive:
        if archive.pax_headers.get('comment') != commit:
            raise ValueError('Git archive provenance missing')
        for member in archive:
            if member.issym() or member.islnk():
                raise ValueError('Source archive contains unsupported links')
    before = raw.stat()
    checksum = hashlib.sha256()
    size = 0
    with raw.open('rb') as source, lzma.open(output / 'deck-os.img.xz', 'wb', preset=3) as target:
        for data in iter(lambda: source.read(CHUNK), b''):
            checksum.update(data)
            size += len(data)
            target.write(data)
    after = raw.stat()
    if (before.st_size, before.st_mtime_ns, before.st_ino) != (after.st_size, after.st_mtime_ns, after.st_ino):
        raise ValueError('Raw input changed during staging')
    raw_hash = checksum.hexdigest()
    report_bytes = validation.read_bytes()
    report = report_bytes.decode()
    if validated and not all(re.search(r'(?<![0-9a-f])' + token + r'(?![0-9a-f])', report)
                             for token in (commit, raw_hash)):
        raise ValueError('Validated status requires full source commit and raw SHA256 in evidence')
    (output / 'VALIDATION.md').write_bytes(report_bytes)
    for source, name in ((packages, 'packages.tsv'), (build_log, 'build.log')):
        shutil.copyfile(source, output / name)
    (output / 'emulator-boot').mkdir()
    for source in boot_paths:
        shutil.copyfile(source, output / 'emulator-boot' / source.name)
    for source in license_files:
        target = output / 'license-inventory' / source.relative_to(license_inventory)
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, target)
    status = 'emulator-tested-development-poc' if validated else 'development-candidate'
    (output / 'RELEASE-NOTES.md').write_text(
        f'# Deck OS {version} development artifact\n\nStatus: {status}\n\nSource: `{commit}`. '
        f'Upstream Mixxx: `{upstream.group(1).decode()}`.\n\n'
        'Verify with scripts/image/verify-release.py. Boot resources and evidence were supplied by the operator; '
        'staging does not establish kernel/image compatibility or independently run acceptance tests. '
        'Validated status only checks that the supplied report identifies this exact source and raw hash. '
        'Physical Pi/controller, latency and licensing gates remain separate. '
        'This source archive excludes Git metadata; review all distribution inputs before publication.\n')
    records = [dict(path=str(path.relative_to(output)), **file_record(path))
               for path in sorted(output.rglob('*')) if path.is_file() and path.name != 'INCOMPLETE']
    manifest = {'version': version, 'status': status, 'source_commit': commit,
                'mixxx_commit': upstream.group(1).decode(),
                'raw_image': {'bytes': size, 'sha256': raw_hash}, 'artifacts': records}
    (output / 'ARTIFACTS.json').write_text(json.dumps(manifest, indent=2) + '\n')
    paths = sorted(path for path in output.rglob('*') if path.is_file() and path.name != 'INCOMPLETE')
    (output / 'SHA256SUMS').write_text(''.join(
        f'{file_record(path)["sha256"]}  {path.relative_to(output)}\n' for path in paths))
    (output / 'INCOMPLETE').unlink()
    return manifest


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('raw-image', 'boot-dir', 'repository', 'validation', 'packages', 'build-log', 'output'):
        parser.add_argument('--' + name, required=True, type=Path)
    parser.add_argument('--source-commit', required=True)
    parser.add_argument('--license-inventory', type=Path)
    parser.add_argument('--version', default='0.0.1')
    parser.add_argument('--validated', action='store_true')
    args = parser.parse_args()
    try:
        result = stage(args.raw_image, args.boot_dir, args.repository, args.source_commit,
                       args.validation, args.packages, args.build_log, args.output,
                       args.validated, args.license_inventory, args.version)
        print(f'Staged {result["status"]}: {args.output}')
        print(f'Raw SHA256: {result["raw_image"]["sha256"]}')
    except (OSError, ValueError, subprocess.SubprocessError, tarfile.TarError) as error:
        parser.exit(1, f'Staging failed; inspect any new INCOMPLETE directory: {error}\n')


if __name__ == '__main__':
    main()
