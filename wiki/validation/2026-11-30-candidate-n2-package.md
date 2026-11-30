# Candidate N2 package verification

> Publication context: this text is retained from the private development record. Referenced source commits may belong to the original development history, which is not included here. Images, recordings, local logs, test profiles and binary artifacts are not supplied in this source preview. Reported observations remain scoped to the stated revision/environment and are not new public or physical-hardware verification.

The local release directory `build/release-0.0.1-dev.20261130.2` was staged after
[the N2 boot and audio acceptance](2026-11-30-candidate-n2-boot.md). It is an
emulator-tested development proof of concept, not a production or hardware
certification. Nothing was published to an external release service.

| Record | Value |
| --- | --- |
| Version | `0.0.1-dev.20261130.2` |
| Embedded/source archive commit | `17f611650525ac87d75a7b4f2ad7a18c24c8e7d1` |
| Native binary build input | `546ddba4f455e7b7e941c3db85ceae2f36d788e7` |
| Raw bytes | `8589934592` |
| Raw SHA256 | `50f82742dd29a3ef6ce1486a36408d904dc3813b75f78db69bbebf31be29f69e` |
| Compressed filename | `deck-os.img.xz` |
| Compressed bytes | `1079689596` |
| Compressed SHA256 | `7f655b89235e7cd37535d374b94e2b6f1023d7993679c5a5588d1a967b5f6ab7` |

The source freeze preserves the tested application code and adds the image's
EEPROM-update service mask, documentation and tooling. The stage contains four
boot resources, exact-commit Deck OS source and notices, package/build records,
the supplied license inventory and the accepted validation report bytes from
revision `6ae62d9`. The inventory is supporting evidence, not whole-image
redistribution clearance.

The following command completed with exit status 0:

```bash
python3 scripts/image/verify-release.py build/release-0.0.1-dev.20261130.2 \
  --raw-image build/images/deck-os-v0.0.1-dev.20261130.2-arm64.img
```

It verified **26 checksums and 25 artifacts**, exact Git source-archive
provenance, archive/path/symlink guards, XZ integrity, and streamed the complete
8 GiB payload to confirm its size and SHA256 equal the manifest and the tested
external raw image. No second raw-image extraction was created. Logs are
`.cache/candidate-n2-stage.log` and `.cache/candidate-n2-verification.log`.

Packaging tools are versioned separately from image source: this compression
run used stager revision `d8409f8`. Revision `b14d3fa` then independently rescanned
the same frozen source with the strengthened PEM check: standalone private-key
headers and headers followed by actual newline/base64 payload are refused;
quoted header-only test fixtures are allowed. Nine staging tests passed. Use
`b14d3fa` or newer tooling to reproduce staging: the older stager inside the
frozen source rejects its own quoted regression fixture. This was a packaging
false positive, not key material in the image; the correction did not change
image bytes or the frozen source archive. This targeted guard is not a complete
secret audit.

The accepted older release and both candidate raw images remain unchanged.
Physical Pi, DDJ-400/GRV6, removable-media, headphone-routing and measured
latency gates remain open. Compression identity does not constitute a new
independent extracted-image boot or physical hardware test.
