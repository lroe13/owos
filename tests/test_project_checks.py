"""Meaningful failures and exclusions for the offline documentation check."""
import importlib.util
from pathlib import Path
import tempfile
import unittest

SCRIPT = Path(__file__).resolve().parents[1] / 'scripts/check-project.py'
spec = importlib.util.spec_from_file_location('project_checks', SCRIPT)
checks = importlib.util.module_from_spec(spec)
spec.loader.exec_module(checks)


class DocumentationChecks(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.document = self.root / 'guide.md'

    def errors(self, content):
        self.document.write_text(content)
        return checks.markdown_errors(self.document, self.root)

    def test_missing_relative_target_reports_file_line_and_path(self):
        self.assertEqual(self.errors('Intro\n[broken](missing.md)'),
                         ['guide.md:2: missing local link: missing.md'])

    def test_real_inline_image_and_reference_targets_are_checked(self):
        (self.root / 'actual file.md').touch()
        self.assertEqual(self.errors('[ok](actual%20file.md#heading)\n'
                                     '[named]: <actual file.md>\n![bad](missing.svg)'),
                         ['guide.md:3: missing local link: missing.svg'])

    def test_code_examples_remote_and_anchor_links_are_ignored(self):
        self.assertEqual(self.errors('```md\n[example](missing.md)\n```\n'
                                     '`[example](missing.md)`\n[remote](https://example.invalid/a)\n'
                                     '[anchor](#heading)\n[mail](mailto:test@example.invalid)\n'
                                     '[host](/tmp/example.md)'), [])

    def test_symlink_outside_repository_is_rejected(self):
        (self.root / 'external').symlink_to(self.root.parent, target_is_directory=True)
        self.assertEqual(len(self.errors('[escape](external/)')), 1)


if __name__ == '__main__':
    unittest.main()
