# Carrier, hangup, flow control and speaker settings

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
