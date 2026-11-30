"""Target-root installer checks using a temporary fixture and mocked ownership."""
from pathlib import Path
import importlib.util
import os
import subprocess
import tempfile
import unittest
from unittest.mock import patch

REPO = Path(__file__).resolve().parents[1]
SCRIPT = (REPO / 'scripts/image/install-appliance.sh').read_text().split("<<'PY'\n", 1)[1].rsplit('\nPY', 1)[0]
spec = importlib.util.spec_from_file_location('profile_patch', REPO / 'scripts/image/patch-poc-profile.py')
profile_patch = importlib.util.module_from_spec(spec)
spec.loader.exec_module(profile_patch)


class InstallerTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name).resolve()
        for name in ('etc/ssh', 'usr/local/bin', 'boot/firmware', 'var/lib/dbus'):
            (self.root / name).mkdir(parents=True, exist_ok=True)
        (self.root / 'etc/hostname').write_text('raspberrypi\n')
        (self.root / 'etc/hosts').write_text('127.0.0.1 localhost\n127.0.1.1 raspberrypi\n')
        (self.root / 'etc/machine-id').write_text('base-machine-id\n')
        (self.root / 'var/lib/dbus/machine-id').write_text('base-machine-id\n')
        (self.root / 'etc/ssh/ssh_host_ed25519_key').write_text('fixture key\n')
        (self.root / 'etc/os-release').write_text('ID=debian\n')
        (self.root / 'etc/passwd').write_text('deck:x:1000:1000:Deck:/home/deck:/bin/bash\n')
        (self.root / 'etc/shadow').write_text('root:!:0::::::\ndeck:!:0::::::\n')
        (self.root / 'usr/local/bin/mixxx').touch()
        (self.root / 'boot/firmware/cmdline.txt').write_text('root=PARTUUID=abc-02 rootwait init=/usr/lib/raspberrypi-sys-mods/firstboot\n')

    def run_install(self):
        with patch('sys.argv', ['installer', str(self.root), str(REPO)]), patch('os.geteuid', return_value=0), patch('os.chown'):
            exec(compile(SCRIPT, 'install-appliance.sh embedded Python', 'exec'), {'__name__': '__main__'})

    def test_installs_target_preserves_root_argument_and_can_repeat(self):
        self.run_install()
        self.assertEqual((self.root / 'boot/firmware/cmdline.txt').read_text(), 'root=PARTUUID=abc-02 rootwait\n')
        self.assertEqual((self.root / 'etc/systemd/system/ssh.service').readlink(), Path('/dev/null'))
        self.assertTrue((self.root / 'var/lib/deck-os/mixxx/mixxxdb.sqlite').is_file())
        self.run_install()

    def test_masks_stock_automatic_eeprom_updater_without_changing_vendor_unit(self):
        vendor = self.root / 'lib/systemd/system/rpi-eeprom-update.service'
        vendor.parent.mkdir(parents=True)
        content = '[Service]\nExecStart=/usr/bin/rpi-eeprom-update -s -a\n'
        vendor.write_text(content)
        self.run_install()
        mask = self.root / 'etc/systemd/system/rpi-eeprom-update.service'
        self.assertEqual(mask.readlink(), Path('/dev/null'))
        self.assertEqual(vendor.read_text(), content)
        self.run_install()
        self.assertEqual(mask.readlink(), Path('/dev/null'))

    def test_journal_policy_install_preserves_existing_logs_and_operator_override(self):
        logs = self.root / 'var/lib/deck-os/log'
        logs.mkdir(parents=True)
        previous = logs / 'session.log'
        previous.write_bytes(b'previous session evidence\n')
        override = self.root / 'etc/systemd/journald.conf.d/90-operator.conf'
        override.parent.mkdir(parents=True)
        override.write_text('[Journal]\nSystemMaxUse=16M\n')
        self.run_install()
        policy = self.root / 'usr/lib/systemd/journald.conf.d/40-deck-os.conf'
        self.assertEqual(policy.read_bytes(), (REPO / 'appliance/journald.conf').read_bytes())
        self.run_install()
        self.assertEqual(previous.read_bytes(), b'previous session evidence\n')
        self.assertEqual(override.read_text(), '[Journal]\nSystemMaxUse=16M\n')

    def test_identity_initialized_once_and_operator_state_survives_rerun(self):
        self.run_install()
        self.assertEqual((self.root / 'etc/hostname').read_text(), 'deck-os\n')
        self.assertIn('127.0.1.1\tdeck-os', (self.root / 'etc/hosts').read_text())
        self.assertEqual((self.root / 'etc/machine-id').read_text(), '')
        self.assertFalse((self.root / 'etc/ssh/ssh_host_ed25519_key').exists())
        self.assertEqual((self.root / 'var/lib/dbus/machine-id').readlink(), Path('../../../etc/machine-id'))
        (self.root / 'etc/machine-id').write_text('unique-first-boot-id\n')
        (self.root / 'etc/ssh/ssh_host_ed25519_key').write_text('new operator key\n')
        (self.root / 'etc/hostname').write_text('operator-host\n')
        self.run_install()
        self.assertEqual((self.root / 'etc/machine-id').read_text(), 'unique-first-boot-id\n')
        self.assertEqual((self.root / 'etc/ssh/ssh_host_ed25519_key').read_text(), 'new operator key\n')
        self.assertEqual((self.root / 'etc/hostname').read_text(), 'operator-host\n')

    def test_fresh_profile_skips_menu_prompt_and_preserves_operator_settings(self):
        self.run_install()
        config = self.root / 'var/lib/deck-os/mixxx/mixxx.cfg'
        self.assertIn('show_menubar_hint 0\n', config.read_text())
        self.assertIn('hide_menubar 1\n', config.read_text())
        self.assertIn('ResizableSkin DeckOS\n', config.read_text())
        self.assertIn('[Controls]\nLoadWhenDeckPlaying 0\n', config.read_text())
        self.assertIn('[Waveform]\nbeatGridAlpha 100\n', config.read_text())
        self.assertEqual((self.root / 'usr/local/share/mixxx/skins/DeckOS/skin.xml').read_bytes(),
                         (REPO / 'ui/skins/DeckOS/skin.xml').read_bytes())
        config.write_text('[Config]\nshow_menubar_hint 1\nhide_menubar 1\n[Waveform]\nbeatGridAlpha 42\n')
        self.run_install()
        self.assertEqual(config.read_text(), '[Config]\nshow_menubar_hint 1\nhide_menubar 1\n[Waveform]\nbeatGridAlpha 42\n')

    def test_unmarked_previously_booted_image_is_not_reidentified(self):
        (self.root / 'boot/firmware/cmdline.txt').write_text('root=PARTUUID=abc-02 rootwait\n')
        with self.assertRaises(SystemExit):
            self.run_install()
        self.assertEqual((self.root / 'etc/machine-id').read_text(), 'base-machine-id\n')
        self.assertFalse((self.root / 'usr/local/bin/deck-os-session').exists())

    def test_serial_autologin_generator_requires_exact_emulator_token(self):
        commands = self.root / 'commands'
        commands.mkdir()
        cat = commands / 'cat'
        cat.write_text('#!/bin/sh\nif [ "${1:-}" = /proc/cmdline ]; then /bin/cat "$TEST_CMDLINE"; else /bin/cat "$@"; fi\n')
        cat.chmod(0o755)
        cmdline = self.root / 'test-cmdline'
        environment = dict(os.environ, PATH=str(commands) + os.pathsep + os.environ['PATH'], TEST_CMDLINE=str(cmdline))
        for index, token in enumerate(('root=x', 'deckos.emulator=10', 'root=x deckos.emulator=1 quiet')):
            with self.subTest(token=token):
                cmdline.write_text(token + '\n')
                output = self.root / f'generator-{index}'
                output.mkdir()
                subprocess.run(['sh', str(REPO / 'appliance/deck-os-emulator-console'), str(output)], env=environment, check=True)
                dropin = output / 'serial-getty@ttyAMA1.service.d/deck-os-autologin.conf'
                self.assertEqual(dropin.exists(), index == 2)
                if dropin.exists():
                    self.assertIn('--autologin deck', dropin.read_text())

    def test_unlocked_account_is_refused_before_installation(self):
        (self.root / 'etc/shadow').write_text('root:!:0::::::\ndeck::0::::::\n')
        with self.assertRaises(SystemExit):
            self.run_install()
        self.assertFalse((self.root / 'usr/local/bin/deck-os-session').exists())

    def test_patch_upgrades_only_pristine_profile_and_preserves_database(self):
        self.run_install()
        state = self.root / 'var/lib/deck-os/mixxx'
        config = state / 'mixxx.cfg'
        database = state / 'mixxxdb.sqlite'
        original_database = database.read_bytes()
        for seed in (profile_patch.OLD_CONFIG, profile_patch.MENU_CONFIG, profile_patch.PERFORMANCE_CONFIG,
                     profile_patch.PRIOR_CONFIG, profile_patch.INVALID_ALPHA_CONFIG, profile_patch.NEW_CONFIG):
            with self.subTest(seed=seed):
                config.write_text(seed)
                with patch('os.geteuid', return_value=0), patch('os.chown'):
                    profile_patch.patch(self.root, REPO)
                self.assertEqual(config.read_text(), profile_patch.NEW_CONFIG)
                self.assertEqual(database.read_bytes(), original_database)
        config.write_text(profile_patch.NEW_CONFIG.replace('beatGridAlpha 100', 'beatGridAlpha 42'))
        with patch('os.geteuid', return_value=0), self.assertRaises(ValueError):
            profile_patch.patch(self.root, REPO)
        self.assertEqual(config.read_text(), profile_patch.NEW_CONFIG.replace('beatGridAlpha 100', 'beatGridAlpha 42'))

    def test_patch_adds_missing_policy_and_preserves_operator_override(self):
        self.run_install()
        policy = self.root / 'usr/lib/systemd/journald.conf.d/40-deck-os.conf'
        policy.unlink()  # An earlier image has launchers but no retention policy.
        override = self.root / 'etc/systemd/journald.conf.d/90-operator.conf'
        override.parent.mkdir(parents=True)
        override.write_text('[Journal]\nSystemMaxUse=16M\n')
        with patch('os.geteuid', return_value=0), patch('os.chown'):
            profile_patch.patch(self.root, REPO)
        self.assertEqual(policy.read_bytes(), (REPO / 'appliance/journald.conf').read_bytes())
        self.assertEqual(override.read_text(), '[Journal]\nSystemMaxUse=16M\n')

    def test_patch_refuses_modified_or_symlinked_policy_before_launcher_changes(self):
        self.run_install()
        policy = self.root / 'usr/lib/systemd/journald.conf.d/40-deck-os.conf'
        launcher = self.root / 'usr/local/bin/deck-os-session'
        launcher.write_text('original session')
        policy.write_text('[Journal]\nStorage=volatile\n')
        with patch('os.geteuid', return_value=0), self.assertRaisesRegex(ValueError, 'policy differs'):
            profile_patch.patch(self.root, REPO)
        self.assertEqual(launcher.read_text(), 'original session')
        self.assertEqual(policy.read_text(), '[Journal]\nStorage=volatile\n')
        policy.unlink()
        outside = self.root / 'operator-journal-policy'
        outside.write_text('preserve this')
        policy.symlink_to(outside)
        with patch('os.geteuid', return_value=0), self.assertRaisesRegex(ValueError, 'symlink'):
            profile_patch.patch(self.root, REPO)
        self.assertEqual(launcher.read_text(), 'original session')
        self.assertEqual(outside.read_text(), 'preserve this')

    def test_patch_rejects_skin_symlink_before_replacing_launchers(self):
        self.run_install()
        skin = self.root / 'usr/local/share/mixxx/skins/DeckOS/skin.xml'
        skin.unlink()
        external = self.root / 'operator-skin.xml'
        external.write_text('operator content')
        skin.symlink_to(external)
        launcher = self.root / 'usr/local/bin/deck-os-run'
        launcher.write_text('unchanged launcher')
        with patch('os.geteuid', return_value=0), self.assertRaises(ValueError):
            profile_patch.patch(self.root, REPO)
        self.assertEqual(launcher.read_text(), 'unchanged launcher')
        self.assertEqual(external.read_text(), 'operator content')


if __name__ == '__main__':
    unittest.main()
