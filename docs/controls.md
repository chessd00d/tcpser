# Phase 2 modem controls

KiloBaud-Modem, 29 December 2026. GPL-2.0-or-later.

Use the separate modem configuration for the initial values. During a call,
the following commands change the active state of one modem line. Use
`AT&V` to inspect it. Saving settings is an explicit profile operation.

| Command | Effect |
| --- | --- |
| `AT&C0` | Force carrier detect high even while idle. |
| `AT&C1` | Carrier detect follows the call. |
| `AT&D0` | Ignore a falling DTR edge. |
| `AT&D1` | Enter command mode on a falling edge during online data transfer. Retain carrier and the connection. Use `ATO` to resume. |
| `AT&D2` | Hang up on a falling edge and retain the active modem settings. |
| `AT&D3` | Hang up on a falling edge and reload the selected startup profile, including when already idle. |
| `AT&K0` | Disable flow control. |
| `AT&K3` | Select hardware RTS/CTS. Use this for the 57600 PPP profile. |
| `AT&K4`, `AT&K5` | Select XON/XOFF. Mode 5 retains tcpser's alias for mode 4 and lacks transparent XON/XOFF. |
| `AT&K6` | Combine RTS/CTS and XON/XOFF. |
| `ATL0` through `ATL3` | Store the speaker volume. |
| `ATM0` through `ATM3` | Store the speaker mode. The virtual modem remains silent. |

Omitted numeric arguments default to zero. An invalid setting returns
`ERROR` and leaves that setting unchanged. Earlier valid commands on the
same line may have taken effect. The modem only updates its recorded flow
mode after the driver accepts the change. Software flow control can
consume bytes in binary transfers. Keep the PPP reference line on `&K3`.

## VM verification procedure

Use an isolated IP232 client and a loopback echo endpoint in the VM.
Raise DTR with the two bytes `FF 01`, lower it with `FF 00`, and hold each
level for at least one second to allow the control watcher to sample it.
Use `ATE0Q0V1&C1` before a trial for readable results. Begin each DTR
trial with a fresh call, DTR raised and the desired mode selected.

1. With `&D0`, lower DTR. Check that data still echoes.
2. With `&D1`, lower DTR. Expect one `OK` and carrier still present. Raise
   DTR, issue `ATO` and check data still echoes on the same connection.
3. With `&D2`, change the active volume without saving it. Lower DTR,
   check for one `NO CARRIER`, then verify that `AT&V` retains the volume.
4. With `&D3`, repeat with a volume different from the startup profile.
   Verify that the profile volume returns. The restored quiet and numeric
   settings govern the disconnect result. Idle DTR drops produce no reply.
5. While idle, compare `AT&C0` and `AT&C1` using IP232 carrier indication.
   Replay `ATS7=60L0M1&K3N1X3` and check for one `OK`. Inspect `AT&V`,
   then try `ATL4`, `ATM4`, `AT&D4`, `AT&C2` and `AT&K2` individually.
   Each should return one `ERROR`.

These are expected outcomes. IP232 can exercise modem state and virtual
carrier changes. Its flow-control backend is a stub. Physical RTS/CTS,
null-modem wiring, UART buffering and the Windows driver remain outside
the VM test scope.
