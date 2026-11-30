# Appliance session overlay

This milestone 0.0.1 development appliance runs the pinned Mixxx 2.5.6 engine with the OwOS native interface and its versioned application overlay. It is not an unmodified desktop binary: build the bounded UI adapters in `integration/mixxx` before installing. The audio engine remains upstream. The interface targets 800×480 at scale 1, with Performance, Browser, Sources and staged Utility pages. Four native engine decks appear as selectable pairs; this does not establish GRV6 compatibility.

LightDM logs into the dedicated, unprivileged `deck` account. Openbox supplies a black background, fullscreen window management and local recovery, without a desktop panel. Mixxx starts with two original synthetic fixtures loaded and stopped. The performance page has the approved five navigation buttons and no touch CUE/PLAY controls.

## Provisioning contract

The image builder installs the patched Mixxx application to `/usr/local`, plus LightDM, Openbox, Xorg, X11 utilities, xterm, Python 3, PulseAudio, ALSA utilities and D-Bus support. It creates `deck` in the `audio`, `video`, `input` and `render` groups with a locked password. From the Linux image-building environment, run:

```sh
bash /work/deck-os/scripts/image/install-appliance.sh /mnt/deck /work/deck-os
```

The first argument is the prepared target root, never `/`; the second is the repository. The installer writes within that target, does not start its services and does not format or mount storage. It requires the locked `deck` account. It installs the skin beneath `/usr/local/share/mixxx/skins`, selects `[Config] ResizableSkin DeckOS` for fresh profiles, and keeps the complete upstream resource tree, including the Deere search chevron used by the theme. Launcher/fixtures live under `/opt/deck-os`; writable runtime state lives under `/var/lib/deck-os`.

Fresh provisioning sets the appliance identity, resets the base machine ID for first boot, enables graphical startup and masks SSH services. No default password, SSH key or remote shell is supplied; root remains locked. After account provisioning, the known firstboot wizard `init=` token is removed and `userconfig.service` is masked. Board firmware, root PARTUUID and other kernel arguments are preserved. Existing profiles and media are not replaced by fresh-profile initialization.

The seed database contains the upstream `directories` table pointing to `/opt/deck-os/fixtures`. Mixxx performs its own schema migration. This avoids the initial directory chooser without scanning a personal home directory. Automatic metadata export and startup library rescanning are disabled. Source media remains separate from writable runtime state.

## Audio and local recovery

With `deckos.emulator=1` in the kernel command line, the session requests software OpenGL; physical Pi sessions retain normal GPU selection. PulseAudio chooses an available output for startup. This fallback is not DDJ-400 routing validation. On physical hardware, configure Main channels 1–2 and Headphones channels 3–4 through Mixxx Sound Hardware, then follow the hardware validation procedure. Startup never automatically plays either fixture or changes physical hardware volume.

Press **Ctrl+Alt+T** for an unprivileged terminal. **Alt+Tab** switches windows and **Alt+F4** closes the focused window. If Mixxx exits, a recovery terminal provides the session log path and `deck-os-run` restart command rather than repeatedly relaunching a failing process. Logs and preferences persist under `/var/lib/deck-os`. The account receives no sudo entitlement. Administrative recovery requires an operator-provisioned account or offline image access on a trusted machine.

The development Sources adapter uses asynchronous QtDBus calls to UDisks2 for discovery, explicit read-only FAT/exFAT mounting through Open, and guarded unmount. Availability and authorization depend on the active target session; private-bus fixtures are not physical USB acceptance. It never requests formatting, automatic mounting, metadata export or Rekordbox database modification. The immutable earlier image has its older adapter until a separately validated candidate replaces it. Utility stages supported settings until APPLY; its software controls do not replace physical audio-device setup.

## Validation scope

The earlier packaged ARM64 image produced real Mixxx output containing both synthetic fixture tones; see `wiki/validation/2026-11-30-final-image-audio.md`. Patched helper builds subsequently rendered the native pages, and native search filtering was observed. The earlier audio result must not be presented as a complete validation of subsequent UI changes or a newly packaged image.

Physical Raspberry Pi startup/display/touch behavior, DDJ-400 controls and Main/Cue routing, GRV6 compatibility, removable-media ejection, sustained load and measured audio latency remain separate hardware gates. Consult `wiki/image-build.md`, the validation reports and hardware procedures for the current artifact and evidence. This is a development proof of concept, not a hardware-certified release.
