#!/usr/bin/env bash
# Collect evidence from a mounted target; no source downloads or license decisions.
set -euo pipefail
[[ $# -eq 2 && $(uname -s) == Linux && $EUID -eq 0 ]] || {
    echo 'Usage (root in Linux helper): collect-license-inventory.sh TARGET_ROOT NEW_OUTPUT' >&2; exit 2;
}
python3 - "$1" "$2" <<'PY'
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

root_arg, output_arg = map(Path, sys.argv[1:])
def reject_symlink_components(path):
    absolute = path.absolute()
    for candidate in (absolute, *absolute.parents):
        if candidate.is_symlink():
            raise SystemExit(f'Refusing symlinked path: {candidate}')
reject_symlink_components(root_arg)
reject_symlink_components(output_arg)
root, output = root_arg.resolve(), output_arg.resolve()
if root == Path('/') or not (root/'etc/os-release').is_file():
    raise SystemExit('Require a mounted target OS root, never the helper root')
subprocess.run(['findmnt', '--mountpoint', str(root)], check=True, stdout=subprocess.DEVNULL)
if output.exists() or output.is_relative_to(root) or not output.parent.is_dir():
    raise SystemExit('Require a new output directory outside the mounted target')
output.mkdir(mode=0o755)

def capture(name, command):
    with (output/name).open('wb') as stream:
        subprocess.run(['chroot', str(root), *command], stdout=stream, check=True)

def archive(name, paths):
    with (output/name).open('wb') as stream:
        subprocess.run(['chroot', str(root), 'tar', '--dereference', '-czf', '-',
                        '--null', '-T', '-'], input=b''.join(p+b'\0' for p in paths),
                       stdout=stream, check=True)

capture('packages.tsv', ['dpkg-query', '-W', '-f',
        '${binary:Package}\t${Version}\t${source:Package}\t${source:Version}\t${Architecture}\t${db:Status-Status}\n'])
packages = [line.split('\t') for line in (output/'packages.tsv').read_text().splitlines()]
installed = [row for row in packages if row[-1] == 'installed']
capture('apt-policy.txt', ['apt-cache', 'policy'])
capture('apt-package-metadata.txt', ['apt-cache', 'show', *[row[0] for row in installed]])
capture('toolchain.txt', ['sh', '-c', 'g++ --version; cmake --version; ninja --version; pkg-config --modversion Qt6Core'])
copyrights = subprocess.check_output(['chroot', str(root), 'find', '-L', '/usr/share/doc',
                                       '-maxdepth', '2', '-name', 'copyright', '-type', 'f', '-print0'])
paths = sorted(set(p.lstrip(b'/') for p in copyrights.split(b'\0') if p))
(output/'copyright-paths.txt').write_bytes(b'\n'.join(paths)+b'\n')
archive('package-copyrights.tar.gz', paths)
# Public repository definitions and signed index metadata only; never apt auth.conf.
apt_files = []
for directory in ('etc/apt/sources.list.d', 'var/lib/apt/lists'):
    base = root/directory
    if base.is_dir():
        for path in sorted(base.iterdir()):
            if path.is_file() and (path.suffix in ('.list', '.sources') or path.name.endswith(('InRelease', '_Release'))):
                apt_files.append(os.fsencode(str(path.relative_to(root))))
if (root/'etc/apt/sources.list').is_file():
    apt_files.append(b'etc/apt/sources.list')
archive('apt-repository-metadata.tar.gz', apt_files)
build_files = [b'etc/os-release']
for name in ('CMakeCache.txt', 'mixxx-build.txt', 'mixxx-ui-manifest.json', 'SOURCE-COMMIT.txt'):
    path = root/'usr/share/doc/deck-os'/name
    if path.is_file():
        build_files.append(os.fsencode(str(path.relative_to(root))))
archive('build-metadata.tar.gz', build_files)
summary = {'installed_packages': len(installed), 'copyright_files': len(paths),
           'apt_metadata_files': len(apt_files), 'scope': 'mounted target package records and notices',
           'source_downloads': 'not performed', 'license_clearance': 'not established',
           'coverage_limit': 'dpkg excludes /usr/local builds; Mixxx and Deck OS require separate source/notice review'}
(output/'SUMMARY.json').write_text(json.dumps(summary, indent=2)+'\n')
(output/'README.txt').write_text('Evidence inventory, not legal clearance. packages.tsv columns: binary package, version, source package, source version, architecture, dpkg status. Copyright files and apt metadata are copied as installed. Source archive availability, obligations, complete notices, non-dpkg software and firmware still require review. apt-cache metadata may include versions other than installed; match exact versions against packages.tsv. No package sources were downloaded.\n')
entries = []
for path in sorted(output.iterdir()):
    with path.open('rb') as stream:
        digest = hashlib.file_digest(stream, 'sha256').hexdigest()
    entries.append(f'{digest}  {path.name}\n')
(output/'SHA256SUMS').write_text(''.join(entries))
print(json.dumps(summary, indent=2))
print(f'Inventory: {output}')
PY
