# KiloBaud-Modem | 29 December 2026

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
