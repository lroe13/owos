# Hardware and compatibility
Owner has Pi 4, DDJ-400 and GRV6 target, and 800×480 7-inch display. Exact Pi RAM, display interface/touch driver, controller firmware, storage and PSU are not specified. Confirm locally. Pi 5 is optional fallback, not an upfront purchase requirement.

| Item | Planning assumption | Validation |
|---|---|---|
| Pi 4 ARM64 | candidate baseline | build/run, thermal and sustained load |
| DDJ-400 | existing Mixxx mapping reported | exact upstream mapping, MIDI, jog, LEDs, master and cue output |
| DDJ-GRV6 | preliminary/community mapping reported, completeness unknown | Linux USB enumeration, audio endpoints, firmware, four decks, layer switching, jogs, controls and LEDs |
| 800×480 display | native landscape target | display interface, touch calibration, GPU renderer, refresh rate |
| USB media | legacy and Plus formats differ | real exported fixtures, filesystems, cue semantics, unplug/eject |

Check USB power budget and hub needs using actual devices and vendor documentation. Use stable power and cooling during benchmarks. Capture `lsusb`, audio device enumeration, OS/kernel, engine version, sample rate/buffer and controller firmware in test reports. Do not assume proprietary Groove Circuit or Smart Rotary behavior can be reproduced fully. Map supported equivalents and document gaps.

Research starting points (not verified in this packaging step): https://mixxx.org/ ; https://github.com/mixxxdj/mixxx ; https://manual.mixxx.org/ ; https://djpi.app/ ; https://github.com/ghztomash/StandaloneMixxx ; https://github.com/usr-ein/TriMixxx . Check availability, maintenance, licensing and exact version before reuse.
