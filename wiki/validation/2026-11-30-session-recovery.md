# Session recovery and stopped startup contract

> Publication context: this text is retained from the private development record. Referenced source commits may belong to the original development history, which is not included here. Images, recordings, local logs, test profiles and binary artifacts are not supplied in this source preview. Reported observations remain scoped to the stated revision/environment and are not new public or physical-hardware verification.

Status: host shell checks passed; new Linux fault injection and physical hardware
validation **NOT RUN**. This report does not update an image's acceptance status.

## Existing policy and source evidence

`appliance/deck-os-session` makes one `systemd-cat ... deck-os-run` invocation.
After that command exits, including logging setup failure, it opens one recovery
terminal as the unprivileged `deck` user. Automatic retry budget is **zero**.
Manual restart is an explicit operator action, with journal capture retained.
There is no application systemd service, restart timer or hang watchdog. Retaining
this conservative policy avoids introducing an unmeasured watchdog that could
terminate a healthy audio process or restart playback during a set.

`appliance/deck-os-run` invokes the checked PoC launcher with two synthetic files;
`scripts/run-poc.py` supplies no Auto DJ/start-play command. Pinned Mixxx 2.5.6
(commit `3ebac449e7e5fe2a0186596657696e87ce8b0e56`) loads command-line tracks through
`CoreServices::initialize` (`src/coreservices.cpp:670`) and
`PlayerManager::slotLoadToDeck` (`src/mixer/playermanager.cpp:685`), which explicitly
passes `false` for play. `src/util/cmdlineargs.cpp:52` initializes start-Auto-DJ to
false; only the explicit command-line option enables it. This is a source-level
stopped-start contract, not a guarantee against a controller mapping or external
command deliberately requesting playback after startup. User audio routing,
controller configuration, library databases and source media remain unchanged.

## Reproducible host checks

```sh
python3 -m unittest discover -s tests -p test_session_recovery.py -v
python3 -m unittest discover -s tests -p test_poc.py -v
```

The session tests execute the actual shell script with its fixed state directory
redirected to a temporary directory. Temporary command stubs replace X11,
PulseAudio, journal capture, engine launch and terminal. No host service or audio
process is started. Three tests cover five scenarios:

- Engine exit statuses 0, 1 and simulated crash status 139 each cause exactly one
  launch and one recovery terminal; closing the terminal causes no script retry.
- Journal setup failure causes no engine invocation and one recovery terminal.
- Recovery terminal failure exits nonzero without another application launch.

The existing launcher test checks the exact two-file command and absence of
`--start-autodj`. Version rejection/timeout and state checks are separate launcher
contracts. A simulated exit code 139 is **not** a real Mixxx crash reproduction.

## Remaining gates

The shell retry bound applies to one session invocation, not to all possible
LightDM/X-server failure or relogin behavior. If the recovery terminal cannot
open, the session exits. That display-manager path requires Linux testing before
claiming appliance-wide loop prevention. Session termination signals, a hung
application, recovery with an unavailable sound device, and playback/controller
state after manual restart also require dedicated runtime validation. No automatic
hang recovery has been implemented or claimed; the broader release reliability
item remains open.

On a disposable candidate image, record the image checksum and source revision,
then verify stopped decks and disabled Auto DJ at boot. With speakers turned down,
exit Mixxx normally and confirm recovery without restart. On a separate run with
no writes or performance underway, terminate only the test Mixxx process and
observe the recovery terminal and journal. Check a deliberate manual restart
loads stopped decks and preserves audio routing. Record terminal/X-server failure
behavior separately. Do not fault-inject against a live set or source export USB.
Use the [hardware result template](hardware-result-template.md) for physical
results and attach journal excerpts without private paths or credentials.
