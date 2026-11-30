# Security policy

OwOS 0.0.1 is a development proof of concept. No production support window, security audit, response SLA or hardware certification is promised. Report issues against the current source revision or identify the exact older image and checksum affected.

## Reporting a vulnerability

GitHub private vulnerability reporting is planned to be enabled when the repository is created; it is not yet enabled in this local publication snapshot. Once enabled, use **Security → Report a vulnerability**. If that option is unavailable, ask a maintainer for a private reporting method without disclosing the exploit or sensitive details publicly. No private contact address is established by this document.

Include the affected source/image revision, prerequisites, impact, minimal reproduction and a suggested mitigation if known. Use synthetic data. Do not send credentials, private music libraries, unredacted databases or third-party personal information. Coordinate any public technical disclosure with the maintainer; ordinary non-sensitive bugs can use the issue tracker.

## Relevant boundaries

- Treat audio files, removable filesystems, library exports and controller input as untrusted inputs. Parsing primarily comes from Mixxx and its dependencies; distinguish upstream defects from OwOS integration defects.
- Source media must remain read-only by default. Mount/unmount authorization, busy-source checks and unexpected removal require explicit validation; a visible Sources card is not proof of safe media handling.
- The appliance session runs as an unprivileged user. Release configuration disables SSH and locks account passwords. These defaults do not make physical access safe or constitute an OS hardening audit.
- Emulator serial auto-login is enabled only by the explicit emulator kernel token. Local serial, monitor, QMP and viewer access can control the guest; do not expose these endpoints to untrusted networks.
- Keep builder keys and temporary credentials out of images, source archives, logs and Git. Check both the source tree and packaged artifacts before distribution.

A checksum detects artifact changes when compared with a trusted value; it does not independently authenticate a publisher. See [image build and provenance](wiki/image-build.md) and [release readiness](wiki/release-todo.md).

If a defect belongs upstream, coordinate a report to the affected project's documented security process. Do not assume that filing a public OwOS issue privately notifies Mixxx or a dependency maintainer.
