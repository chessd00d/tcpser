# Checking the modem with `AT$STATUS`

KiloBaud-Modem r6 adds a local command for inspecting a line without opening its serial port a second time. Another open can change carrier on a Keyspan. Use the terminal on the **client end of the cable** with the modem in command mode. Type `AT$STATUS` and press Enter. Do not send this command directly into PPP data.

The packaged factory settings in [modem.conf](../config/modem.conf) use `diagnostics=1`. Set `diagnostics=0` in `/etc/tcpser/modem.conf` and restart the modem after disconnecting to have the command return `ERROR`. The output includes public identity strings from `ati0` and `ati4`. Leave a string empty to omit the line. Keep secrets out of both strings. The report omits phone numbers, network destinations, device paths, credentials and traffic contents.

## Reading a reply

An illustrative idle IP232 reply with echo off and text results enabled follows. The counts vary with traffic.

```text
STATUS
KiloBaud KB-56
KiloBaud Internet Systems
PORT=IP232 OWNER=VIRTUAL
DTE=57600 DCE=57600 IN=NA OUT=NA
FLOW=&K3 RTSCTS=NA IXON=NA IXOFF=NA
DCD=0 DTR=1 CTS=NA MODE=COMMAND CONNECTED=0
RX_BYTES=142 TX_BYTES=226
OK
```

| Field | Meaning |
| --- | --- |
| PORT, OWNER | IP232 has a virtual endpoint. A Linux TTY reports EXCLUSIVE when opened with the ownership guard, otherwise SHARED. Other platforms use SHARED. This field does not count other users. |
| DTE, DCE | Configured terminal rate and simulated line rate in bit/s. Neither measures throughput. |
| IN, OUT | Input and output rates read from the existing TTY descriptor with `tcgetattr`. These are the driver's settings. |
| FLOW | The selected Hayes `&K` mode. 0 disables flow control, 3 selects RTS/CTS, 4 and 5 select XON/XOFF, and 6 enables both. |
| RTSCTS, IXON, IXOFF | Live driver flags for hardware flow control and the two software flow directions. |
| DCD | Carrier presented to the client. The null-modem cable carries it from the modem adapter's DTR output. |
| DTR | Client readiness seen on the modem adapter's DSR input. IP232 reports its virtual DTR and DCD states. |
| CTS | The modem adapter's CTS input, driven by client RTS on a full-handshake cable. An inactive CTS can delay the reply itself. |
| MODE, CONNECTED | Command mode can coexist with an active call after a guarded escape. A forced carrier under `AT&C0` can also be high with no call. |
| RX_BYTES, TX_BYTES | Per-line totals since process startup. RX counts decoded bytes received from the client. TX counts bytes accepted for transmission to it. Commands, echoes, results and data count. IP232 framing and control messages are excluded. |

`NA` marks unavailable hardware on IP232. A question mark means that the TTY read failed or its rate code is unknown. Signal values reflect the modem adapter's view of the cable. They cannot establish what arrives at the far end. Counters are sampled before the first reply line and may already include the request and its echo. A successful write alone cannot prove delivery.

## Command rules and VM checks

Use the normal matched Hayes prefix `AT` or `at`. The extension is case insensitive, so `at$sTaTuS` works. The parser reserves `$` for complete extension lines. Missing letters, spaces, arguments, a trailing question mark and mixed commands such as `ATQ1$STATUS` fail before any command on that line runs. `A/` repeats the last command and takes a new snapshot. `Q1` suppresses only the final result code. `V0` selects numeric results 0 and 4.

The disconnected ARM runner uses [probe.c](../tests/probe.c) with IP232. In the guest, `/probe main` checks the entire response, increasing byte counts, malformed commands, replay, Q/V, forced carrier and an escaped active call followed by `ATO`. Look for `STATUS PASS`. The `/probe restore` case checks the edited model. On a fresh modem with diagnostics disabled, `/probe disabled` expects rejection followed by a successful `AT` and prints `STATUS DISABLED PASS`. IP232 cannot verify physical line readback, exclusive hardware access or USB driver behaviour.
