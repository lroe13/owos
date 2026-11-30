# Installed-package and source inventory

This is an evidence checkpoint, not legal clearance or a complete corresponding-source bundle. Collection ran on 2026-11-30 against an isolated qcow2 overlay of the accepted development image. It did not modify the accepted raw image, download source packages or publish artifacts.

## Capture and integrity

The collector is [collect-license-inventory.sh](../scripts/image/collect-license-inventory.sh). Its mounted-root and output requirements are described in [the native builder guide](native-build-tests.md). Inside the Linux helper:

```sh
sudo bash /work/deck-os/scripts/image/collect-license-inventory.sh \
  /mnt/deck /work/license-inventory-20261130
```

The output was transferred to `build/license-inventory/license-inventory-20261130/` (ignored build output). It contains 990 installed package rows, 990 copyright-file paths and 6 apt repository/index metadata files. All 10 files listed in `SHA256SUMS` passed verification after transfer. The checksum manifest itself has SHA256 `7bc244662e452a43dbc055bc5553df157530fd6cdf989e7981cbefc3881df340`.

`packages.tsv` records binary package, version, source package, source version, architecture and dpkg state. `package-copyrights.tar.gz` preserves the installed notice files. `apt-package-metadata.txt`, `apt-policy.txt` and `apt-repository-metadata.tar.gz` retain cached repository references and signed index metadata; they are not frozen repositories or source archives. Apt authentication files are excluded. `build-metadata.tar.gz` and `toolchain.txt` retain the target build configuration and version evidence.

## Partial distribution-input mapping

These rows are factual input identifiers from the existing image and inventory. They do not assign a license conclusion to any component.

| Input | Evidence/source identity | Remaining review |
| --- | --- | --- |
| Modified Mixxx | Upstream `3ebac449e7e5fe2a0186596657696e87ce8b0e56`, image source archive plus OwOS native overlay/manifest | Verify complete corresponding source, build inputs and required notices |
| OwOS code, skin and recipes | Accepted image embeds source freeze `b92599100a1b604f9b8747229ec53b53c4093c9f` | Confirm original-work licensing and contributor/asset provenance before public release |
| Raspberry Pi kernel packages | Source `linux`, version `1:6.12.25-1+rpt1` | Match installed binaries to exact source and required distribution material |
| Qt core | `libqt6core6`, source `qt6-base`, version `6.4.2+dfsg-10` | Review relevant linked modules, notices and source requirements |
| PortAudio | `libportaudio2`, source `portaudio19`, version `19.6.0-1.2` | Review package notices and distribution obligations |
| ALSA library | `libasound2`, source `alsa-lib`, version `1.2.8-1+rpt1` | Review exact Raspberry Pi package variant |
| FFTW / Rubber Band / libsndfile | Sources `fftw3` `3.3.10-1`, `rubberband` `3.1.2+dfsg0-1`, `libsndfile` `1.2.0-1+deb12u1` | Review linked-library notices and complete source availability |
| Wireless firmware present in base | `firmware-brcm80211`, source `firmware-nonfree`, version `1:20240709-2~bpo12+1+rpt3` | Explicit firmware redistribution review; do not infer permission from inclusion in the base image |
| Remaining OS packages and boot files | Full dpkg inventory and installed copyright archive | Review whole-image coverage, including files not attributed to dpkg |

Dpkg inventory excludes locally built software under `/usr/local`; copying 990 notices does not demonstrate complete coverage. Source package name/version fields identify candidates for obtaining source, but no claim is made that every exact source version remains downloadable. Signed apt index metadata describes the collection-time cache, not a long-term source-availability guarantee.

Before public binary distribution, resolve original-code licensing, source availability, third-party notice completeness, firmware permission and any whole-image obligations. Hardware compatibility and safety acceptance remain separate. No public-release gate is marked complete by this inventory alone.
