# Appliance log retention

This policy is a source change after the accepted `b925991` image. It requires a new image installation/build and Linux validation; it does not alter the existing published artifact or retroactively change its evidence. The full installer installs the journald policy. Copying only a newer session launcher into an older image is not a complete policy upgrade.

The session runs `deck-os-run` through `systemd-cat`, which connects the process's stdout and stderr to the system journal under `deck-os-session`. On exit or capture failure the existing recovery terminal still opens; no restart loop is added. No audio callback is changed. Older `/var/lib/deck-os/log/session.log` files remain untouched, but the session no longer appends to them. See the upstream [systemd-cat contract](https://www.freedesktop.org/software/systemd/man/latest/systemd-cat.html).

The image's vendor drop-in is `/usr/lib/systemd/journald.conf.d/40-deck-os.conf`. It requests persistent storage, 32 MiB total use with 4 MiB journal files and eight retained files; runtime fallback requests 8 MiB total, 1 MiB files and eight files. It reserves free space and requests seven-day retention. These are journald retention policies, not strict byte or disk-free guarantees: active files, rotation granularity, other disk users and operator overrides matter. Rate limiting can discard messages and its effective burst can be multiplied by available space. Forwarding to syslog, console, kernel and wall is disabled to avoid additional copies through those journal paths. This is an image-wide journal policy. Operators can override it in `/etc/systemd/journald.conf.d/`. See [journald configuration](https://www.freedesktop.org/software/systemd/man/latest/journald.conf.html).

Retrieve the current session locally with:

```sh
journalctl -b -t deck-os-session --no-pager
journalctl -b -t deck-os-session -f
```

Persistent journals split by user permit the regular `deck` user to read its own entries. System-wide and early-boot fallback entries may require an operator's administrative access. No new privileged group or sudo entitlement is granted. For a captured manual restart, use `systemd-cat -t deck-os-session deck-os-run`.

Mixxx also retains its native engine log at `/var/lib/deck-os/mixxx/mixxx.log`. The pinned `src/util/logging.cpp` rotates ten archived files at startup and stops file logging at its default 100,000,000-byte threshold, with final-message/individual-message overshoot possible. That separate upstream policy is unchanged; do not describe the entire application log footprint as 32 MiB. Neither journald transport nor upstream file logging establishes nonblocking or real-time behavior under storage pressure.

Temporary-root installation checks cover policy deployment, repeat installation and preservation of old logs/operator overrides. Before accepting a new candidate, boot Linux, inspect the effective drop-ins, verify session/engine log retrieval and recovery after application exit, and exercise sustained log generation while observing journal usage and audio behavior. No live journald or storage-pressure test has been performed by the host fixture tests.
