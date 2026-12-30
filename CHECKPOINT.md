# KiloBaud-Modem | 30 December 2026 UTC

## r7 publication candidate

Start with the [README](README.md) and [AT command chart](docs/AT-chart-r7.md). The local release archive requires the chart, detailed reference, original credits, manual page and [GPL text](COPYING). The [upstream README](docs/upstream-README.md) records the GPL version 2 or later grant. The base is `fe7feff` and the hardware-tested r7 commit is `146bcda`.

Two independent ARM guest builds passed the [integration tests](results/vm.log) with [matching hashes](results/repeat.txt). The executable matches the one tested on hardware. The unsigned development APK has a different digest because its project URL now points to the fork. Its package version remains `1.1.6_beta1-r7`. Use the hash to distinguish the builds. The guest runs exercised the loopback smoke script and checked that both VM init scripts refused normal invocation. The standalone desktop Linux `make check` target and the legacy platform makefiles still need independent platform checks.

For a local check see the [Linux instructions](README.md#build-and-check-on-linux). To recreate the development ZIP with the separate lab assets follow the [reproduction guide](docs/reproduce.md). The VM and hardware reports cover different tests. The [AT reference](docs/AT-reference-r7.md#evidence-and-limits) records which results came from a physical Windows caller.

The entries below are development records. Their deployment notes describe the state at the time of each test. For current instructions see the [README](README.md).

## Historical checkpoint | r7 Windows compatibility

**[AT command reference for r6 and r7](docs/AT-reference-r7.md)** includes the [basic interpreter](docs/AT-basic-r7.md), [S-registers](docs/AT-registers-r7.md), [profile storage and backup](docs/AT-profiles-r7.md) and [diagnostics](docs/status.md).

Use r7 for the next Windows dial-up test. R6 at b76a642 remains the hardware-tested fallback, with its original ZIP unchanged. R7 uses the next APK release number so the two builds can be distinguished. The proposed transport work is still pending. No production autobaud, additional services, memory dialling, V.42, V.42bis or line shaping. The simulator remains symmetric at 57600, 8N1 RTS/CTS.

New in r7 are the configurable +GCI identity, fixed +IPR reporting, +IFC controls, guarded compound rejection, safe empty ATDL and revised busy progress results. Redial stays within the same simulator endpoint. No number is written to the profile store. Q2 retains the upstream Q0 approximation. See [configuration](docs/configuration.md). Do not pass the r7 country key to the r6 parser.

Two guest builds and 17 runtime markers per run passed with identical inputs and outputs listed in [repeat.txt](results/repeat.txt). The same executable ad76ffebf88c91ef1baadd06ec19349ae7ae11fe4cc2c2072bb12d88d8932d5f passed the dual-Keyspan trial on the One in temporary namespaces. Four calls authenticated with PAP and negotiated IPv4, 16 of 16 echoes returned, both profile restart checks passed and DTR disconnected each call. The sibling ISP evidence is in hardware/2026-12-29-r7-dual. Only private 10.66.7.1 and 10.66.7.10 participated. Windows and Internet access remain separate acceptance tests.

The check at 00:01 UTC found r3 inactive and boot-enabled, both ttys released, hashes and routes unchanged. All test directories on the One were gone. The next session needs a single direct adapter and Windows motherboard COM1. Review recovery before deciding on persistence. No installer changes or live installation in this checkpoint.


## Phase 2.5 | r6

The annotated tag kilobaud-r5-hardware points at fa9db11, the same source as kilobaud-r5-vm. See the sibling OpenWrt-ISP tag kilobaud-r5-evidence for the separate dual-Keyspan evidence. R5 completed four isolated hardware calls and sixteen echo tests at 57600. Keep that historical baseline unchanged.

R6 implements [guarded serial ownership](docs/ownership.md), [in-band diagnostics](docs/status.md), and [data-only Windows probes](docs/commands.md). The configuration adds two flags in /etc/tcpser/modem.conf. The serial path retains 57600 8N1 RTS/CTS. The virtual transport counts logical bytes and handles interrupted and partial framing writes. The transport audit is a design review for the next increment. Do not infer general stalled-output recovery from this change.

The first candidate 3a76596 passed both VM runs. Hardware contention produced a misleading missing-file diagnostic. Capture errno before logging and verify busy output in the VM and on the One. See [recorded final hashes](results/repeat.txt), [commands](docs/reproduce.md) and [runtime log](results/vm.log). The VM tag covers two identical final builds and sixteen runtime markers each. Archived results include deliberately induced error messages. Tests ran with assertions enabled. The original candidate is not the final executable.

The hardware runs are recorded separately under OpenWrt-ISP/hardware/2026-12-29-r6-dual. No production installation is included. Next priorities are a real Windows dialler at 57600, bounded serial backpressure with responsive disconnect, driver-independent installation and backup/rollback. Continue to defer autobaud and Phases 3 and 4.

## Decision before implementation

Local branch `kilobaud` starts at go4retro/tcpser `fe7feff4862406b277e009d14c219f5d16cf1222`, 103 commits. Keep upstream history, Jim Brain's attribution and GPL-2.0-or-later. No publication. Keep the original OpenWrt r3 and r4 kits intact. Apply the three reviewed patches as individual commits.

1. Phase 1 starts with S95 and register validation. Check compound commands, response ordering and guarded escapes with serial data. Preserve the 57600 bit/s MVP, local-only dial destination and binary PPP path.
2. Phase 2 uses agents for configuration, profiles, identification, reset, DTR modes, speaker settings and reporting. Keep customisable parameters in separate configuration. Default identity is KiloBaud KB-56 from KiloBaud Internet Systems.
3. Test only in disconnected QEMU guests. Record build inputs, commands, results and limitations. Do not access hardware or deploy.
4. Defer Phases 3 and 4. No telephone exchange simulation, new dial services, sound, line rates or autobaud changes.

## Completed local checkpoint | r5 candidate

- Phase 1 started at `06ae745` with register validation and S95. Commit `762b70d` added escape buffering, single-result hangup and binary handling.
- Phase 2 integrated at `adbaa76`. Agents implemented [controls](docs/controls.md), [profiles](docs/profiles.md) and [configuration](docs/configuration.md). The default identity in [modem.conf](config/modem.conf) is KiloBaud KB-56 from KiloBaud Internet Systems. The installed file is `/etc/tcpser/modem.conf`. Per-line saved state defaults to `/etc/tcpser/profile-0.bin` for line zero.
- Final tested source at `b85bdd8` loads the installed settings in simulator mode and handles virtual DTR drops directly, including a short low/high pulse. The original missed event and correction are documented in [reproduction notes](docs/reproduce.md).
- Two clean disconnected builds produced the same unsigned AArch64 APK, SHA-256 `24206f8224f5c12744b52ee48fb9bf76c3b0567618f9dcae05a59fa6ca71369d`. Both [replays](results/repeat.txt) passed Windows command replay, all-byte echo, escape/return, DTR modes, identity editing, profile persistence, corrupt-profile fallback and PPP login through the modem with three ping replies and hangup cleanup. [Guest log](results/vm.log) · [Build log](results/build.log).
- The virtual cable uses IP232. No physical serial testing, Windows dialler retest, ISP migration, live deployment or external publication. Leave the existing r3 device and recovery kit intact. No work on Phase 3 or 4.
