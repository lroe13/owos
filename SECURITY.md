# Security policy

OwOS 0.0.1 is a development proof of concept. No production support window, security audit, response SLA or hardware certification is promised. Report issues against the current source revision or identify the exact older image and checksum affected.

## Reporting a vulnerability

Private vulnerability reporting is enabled. Use [Security → Report a vulnerability](https://github.com/lroe13/owos/security/advisories/new) to contact the maintainer privately. Do not post exploit details in a public issue.

Include the affected source/image revision, prerequisites, impact, minimal reproduction and a suggested mitigation if known. Use synthetic data. Do not send credentials, private music libraries, unredacted databases or third-party personal information. Coordinate any public technical disclosure with the maintainer; ordinary non-sensitive bugs can use the issue tracker.

## Relevant boundaries

- Treat audio files, removable filesystems, library exports and controller input as untrusted inputs. Parsing primarily comes from Mixxx and its dependencies; distinguish upstream defects from OwOS integration defects.
- Source media must remain read-only by default. Mount/unmount authorization, busy-source checks and unexpected removal require explicit validation; a visible Sources card is not proof of safe media handling.
- The appliance session runs as an unprivileged user. Release configuration disables SSH and locks account passwords. These defaults do not make physical access safe or constitute an OS hardening audit.
- Emulator serial auto-login is enabled only by the explicit emulator kernel token. Local serial, monitor, QMP and viewer access can control the guest; do not expose these endpoints to untrusted networks.
- Keep builder keys and temporary credentials out of images, source archives, logs and Git. Check both the source tree and packaged artifacts before distribution.

A checksum detects artifact changes when compared with a trusted value; it does not independently authenticate a publisher. See [image build and provenance](wiki/image-build.md) and [release readiness](wiki/release-todo.md).

If a defect belongs upstream, coordinate a report to the affected project's documented security process. Do not assume that filing a public OwOS issue privately notifies Mixxx or a dependency maintainer.
