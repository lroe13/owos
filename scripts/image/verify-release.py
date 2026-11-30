#!/usr/bin/env python3
"""Verify a staged release without extraction, image mounting or file mutation."""
import argparse
import hashlib
import json
import lzma
from pathlib import Path, PurePosixPath
import re
import tarfile

CHUNK = 1024 * 1024
HEX = re.compile(r'^[0-9a-f]{64}$')


def release_file(root: Path, name: str) -> Path:
    if not isinstance(name, str) or '\\' in name:
        raise ValueError(f'Invalid release path: {name!r}')
    relative = PurePosixPath(name)
    if relative.is_absolute() or not relative.parts or any(p in ('.', '..') for p in name.split('/')):
        raise ValueError(f'Unsafe release path: {name!r}')
    target = root
    for part in relative.parts:
        target = target / part
        if target.is_symlink():
            raise ValueError(f'Refusing symlink: {name}')
    if not target.is_file() or not target.resolve().is_relative_to(root):
        raise ValueError(f'Missing or escaping release file: {name}')
    return target


def digest(stream) -> tuple[int, str]:
    size = 0
    result = hashlib.sha256()
    for data in iter(lambda: stream.read(CHUNK), b''):
        size += len(data)
        result.update(data)
    return size, result.hexdigest()


def expected(record: dict) -> tuple[int, str]:
    size, checksum = record.get('bytes'), record.get('sha256')
    if type(size) is not int or size < 0 or not isinstance(checksum, str) or not HEX.fullmatch(checksum):
        raise ValueError('Invalid size or SHA256 in artifact manifest')
    return size, checksum


def verify(directory: Path, raw_image: Path | None = None) -> list[str]:
    if directory.is_symlink():
        raise ValueError('Refusing symlinked release directory')
    root = directory.resolve(strict=True)
    manifest = json.loads(release_file(root, 'ARTIFACTS.json').read_text())
    commit = manifest['source_commit']
    if not re.fullmatch('[0-9a-f]{40}', commit):
        raise ValueError('Invalid source commit')
    if release_file(root, 'SOURCE-COMMIT.txt').read_text().strip() != commit:
        raise ValueError('SOURCE-COMMIT.txt disagrees with manifest')
    checksums = {}
    for line in release_file(root, 'SHA256SUMS').read_text().splitlines():
        if len(line) < 67 or not HEX.fullmatch(line[:64]) or line[64:66] != '  ':
            raise ValueError('Malformed SHA256SUMS entry')
        name = line[66:]
        if name in checksums:
            raise ValueError(f'Duplicate checksum entry: {name}')
        path = release_file(root, name)
        with path.open('rb') as stream:
            checksums[name] = digest(stream)
        if checksums[name][1] != line[:64]:
            raise ValueError(f'Checksum mismatch: {name}')
    if 'ARTIFACTS.json' not in checksums or 'SOURCE-COMMIT.txt' not in checksums:
        raise ValueError('Checksum list must cover manifest and source commit')
    records = manifest['artifacts']
    names = set()
    for record in records:
        name = record['path']
        release_file(root, name)
        if name in names:
            raise ValueError(f'Duplicate artifact: {name}')
        names.add(name)
        if checksums.get(name) != expected(record):
            raise ValueError(f'Artifact size/hash mismatch or missing checksum: {name}')
    compressed = [name for name in names if name.endswith('.img.xz')]
    sources = [name for name in names if name.endswith('-source.tar.gz')]
    if len(compressed) != 1 or len(sources) != 1 or 'SOURCE-COMMIT.txt' not in names:
        raise ValueError('Require one compressed image, source archive and source commit artifact')
    required_boot = {'kernel8.img', 'initramfs8', 'bcm2711-rpi-4-b.dtb', 'bcm2711-rpi-4-b-emulator.dtb'}
    if not all(f'emulator-boot/{name}' in names for name in required_boot):
        raise ValueError('Manifest lacks matching emulator boot resources')
    with tarfile.open(release_file(root, sources[0]), 'r|gz') as archive:
        if archive.pax_headers.get('comment') != commit:
            raise ValueError('Source archive Git commit differs from manifest')
        for member in archive:
            path = PurePosixPath(member.name)
            if path.is_absolute() or '..' in path.parts or member.issym() or member.islnk():
                raise ValueError(f'Unsafe source archive member: {member.name}')
    # Decompress in bounded chunks to verify both XZ integrity and the actual raw payload.
    raw_expected = expected(manifest['raw_image'])
    with lzma.open(release_file(root, compressed[0]), 'rb') as stream:
        if digest(stream) != raw_expected:
            raise ValueError('Decompressed image differs from raw-image manifest')
    if raw_image is not None:
        if raw_image.is_symlink() or not raw_image.is_file():
            raise ValueError('Raw image must be a regular, non-symlink file')
        with raw_image.open('rb') as stream:
            if digest(stream) != raw_expected:
                raise ValueError('Provided raw image differs from manifest')
    return [f'Verified {len(checksums)} checksums and {len(names)} artifacts',
            f'Source commit: {commit}', 'XZ integrity and decompressed raw image match',
            'Provided raw image matches' if raw_image is not None else 'External raw image not requested']


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('release_directory', type=Path)
    parser.add_argument('--raw-image', type=Path)
    args = parser.parse_args()
    try:
        for result in verify(args.release_directory, args.raw_image):
            print(result)
    except (OSError, ValueError, KeyError, TypeError, lzma.LZMAError, tarfile.TarError) as error:
        parser.exit(1, f'Release verification failed: {error}\n')


if __name__ == '__main__':
    main()
