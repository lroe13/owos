#!/usr/bin/env python3
"""Fast, offline repository checks; no engine build or hardware claims."""
import ast
from pathlib import Path
import re
import subprocess
import sys
from urllib.parse import unquote, urlsplit
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
LINK = re.compile(r'\]\(\s*(<[^>]+>|[^\s)]+)(?:\s+[^)]*)?\)')
REFERENCE = re.compile(r'^\s{0,3}\[[^\]]+\]:\s*(<[^>]+>|\S+)', re.MULTILINE)


def prose(markdown: str) -> str:
    """Remove fenced and inline code examples before checking real links."""
    lines = []
    fence = None
    for line in markdown.splitlines():
        marker = re.match(r'^\s{0,3}(`{3,}|~{3,})', line)
        if marker:
            token = marker.group(1)
            if fence is None:
                fence = token
            elif token[0] == fence[0] and len(token) >= len(fence):
                fence = None
            lines.append('')
        elif fence is None:
            lines.append(re.sub(r'(`+).*?\1', '', line))
        else:
            lines.append('')
    return '\n'.join(lines)


def markdown_errors(document: Path, root: Path) -> list[str]:
    text = prose(document.read_text())
    errors = []
    for match in list(LINK.finditer(text)) + list(REFERENCE.finditer(text)):
        target = match.group(1).strip('<>')
        parts = urlsplit(target)
        if parts.scheme or parts.netloc or not parts.path:
            continue
        # Absolute OS paths and template placeholders are illustrative, not repo links.
        if parts.path.startswith('/') or any(token in target for token in ('${', '{{')):
            continue
        path = (document.parent / unquote(parts.path)).resolve()
        if not path.is_relative_to(root.resolve()) or not path.exists():
            line = text.count('\n', 0, match.start()) + 1
            errors.append(f'{document.relative_to(root)}:{line}: missing local link: {target}')
    return errors


def tracked_files(root: Path) -> list[Path]:
    data = subprocess.check_output(['git', '-C', str(root), 'ls-files', '-z'])
    return [root / name.decode() for name in data.split(b'\0') if name]


def static_checks(root: Path) -> list[str]:
    errors = []
    counts = {'python': 0, 'shell': 0, 'xml': 0, 'markdown': 0}
    for path in tracked_files(root):
        if not path.is_file():
            errors.append(f'Missing tracked file: {path.relative_to(root)}')
            continue
        try:
            if path.suffix == '.py':
                ast.parse(path.read_text(), filename=str(path))
                counts['python'] += 1
            elif path.suffix in ('.xml', '.svg'):
                ET.parse(path)
                counts['xml'] += 1
            elif path.suffix == '.md':
                errors.extend(markdown_errors(path, root))
                counts['markdown'] += 1
            # Appliance launchers have no suffix, so inspect their interpreter line.
            if path.suffix == '.sh' or path.parent == root / 'appliance':
                first_line = path.read_bytes().split(b'\n', 1)[0]
                if path.suffix == '.sh' or first_line in (b'#!/bin/sh', b'#!/usr/bin/env bash'):
                    shell = 'sh' if first_line == b'#!/bin/sh' else 'bash'
                    result = subprocess.run([shell, '-n', str(path)], capture_output=True, text=True)
                    if result.returncode:
                        errors.append(result.stderr.strip())
                    counts['shell'] += 1
        except (OSError, SyntaxError, ET.ParseError, ValueError) as error:
            errors.append(f'{path.relative_to(root)}: {error}')
    print('Static checks: ' + ', '.join(f'{count} {kind}' for kind, count in counts.items()), flush=True)
    return errors


def main() -> int:
    errors = static_checks(ROOT)
    for error in errors:
        print(error, file=sys.stderr)
    failed = bool(errors)
    for label, command in (
            ('Python unit tests, including overlay ownership',
             [sys.executable, '-m', 'unittest', 'discover', '-s', 'tests', '-v']),
            ('Installer and profile fixtures', [sys.executable, 'appliance/test-install.py', '-v'])):
        print(f'\n{label}', flush=True)
        failed |= subprocess.run(command, cwd=ROOT).returncode != 0
    print('\nProject checks ' + ('FAILED' if failed else 'PASSED'), flush=True)
    return int(failed)


if __name__ == '__main__':
    raise SystemExit(main())
