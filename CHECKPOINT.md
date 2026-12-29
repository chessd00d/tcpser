# KiloBaud-Modem | 29 December 2026

## Decision before implementation

Local branch `kilobaud` starts at go4retro/tcpser `fe7feff4862406b277e009d14c219f5d16cf1222`, 103 commits. Keep upstream history, Jim Brain's attribution and GPL-2.0-or-later. No publication. Keep the original OpenWrt r3 and r4 kits intact. Apply the three reviewed patches as individual commits.

1. Phase 1 starts with S95 and register validation. Check compound commands, response ordering and guarded escapes with serial data. Preserve the 57600 bit/s MVP, local-only dial destination and binary PPP path.
2. Phase 2 uses agents for configuration, profiles, identification, reset, DTR modes, speaker settings and reporting. Keep customisable parameters in separate configuration. Default identity is KiloBaud KB-56 from KiloBaud Internet Systems.
3. Test only in disconnected QEMU guests. Record build inputs, commands, results and limitations. Do not access hardware or deploy.
4. Defer Phases 3 and 4. No telephone exchange simulation, new dial services, sound, line rates or autobaud changes.
