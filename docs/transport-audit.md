# Transport audit for the next reliability release

The initial working label was r7. That version number was used for Windows compatibility instead. The transport changes below remain proposals.

29 December 2026 · Phase 2.5 · design review only

**First priority is to preserve the stream through a stall while keeping hangup responsive.** In r5, a blocked output can stall a worker indefinitely. A short write can silently lose the remainder. Increasing a buffer or adding a blocking write loop alone leaves one or both problems unresolved.

The reference is the local `dist/KiloBaud-Modem-r5-vm.zip`, SHA-256 `9f9535cefed7065273f59bfaefac86e0a40a36c94c45ef0c9390ce14b8cc950d`. Function names below refer to that source. The separate ISP installer still targets r3. Recheck these findings against the final r6 tree before implementing r7. This review used local files only. All regression cases below are proposals.

## Evidence and limits

The [dual-Keyspan record](../../OpenWrt-ISP/hardware/2026-12-29-r5-dual/README.md) reports four successful r5 PPP calls at 57600 and a carrier change after a second open of the modem tty. Use the existing descriptor for observations. In the separate direct serial experiment all 442,368 bytes arrived. After a receiver stop request, up to 28 additional bytes became readable at 57600 and 80 at 115200. This includes bytes already in flight or buffered. The experiment bypassed the modem and PPP. These measurements neither bound other adapters nor establish the cause of Windows COM1 loss.

## Priority 0 · Preserve data and control

| Direction | r5 code under `src/` | Consequence |
| --- | --- | --- |
| Caller to service | `bridge.c:bridge_task` reads up to 256 bytes via `modem_core.c:mdm_read`. Both `mdm_parse_data` and `kb_flush_escape` ignore the result of `line.c:line_write`. The raw path ends in one `ip.c:ip_write` call to `write`. | A stalled TCP peer can block the same thread that processes DTR and escape timers. A short write or interruption can lose data, including deferred escape candidates. |
| Service to caller | `bridge.c:ip_thread` reads up to 256 bytes via `line_read`, then `parse_ip_data` calls `modem_core.c:mdm_write`. It discards the return from `dce.c:dce_write`. `serial.c:ser_write` calls `write` once. | A full tty queue under low CTS can trap the IP worker. The modem thread can then block sending a result to that same tty. A missing octet can invalidate a PPP frame. |
| Command and control output | Echo uses `dce_write_char_raw`. Results and data share the output descriptor. `ip232.c:ip232_set_control_lines` separately writes a two-byte control frame. `ip232_write` doubles FF and in r5 returns the last encoded write count or apparent success when disconnected. | Multiple writers can interleave replies, data and control. Retrying from a logical byte count can duplicate half of an encoded pair. |
| Read failures | `ip_thread` and `ip232_read` treat a nonpositive receive as closure. `bridge_task` ignores nonpositive `mdm_read` and can inspect readiness after a failed `select`. `tcpser.c:main` also ignores the select result. | Interruption can drop a healthy call, while persistent tty EOF can cause a tight loop. Command-mode NUL and IP232 control-only input can produce zero parser bytes on a healthy link. |

### Proposed transport contract

1. Give one owner per line responsibility for descriptor lifetime, ordered output and state transitions. Keep separate bounded queues for each direction, including exact encoded offsets. Reserve room for results and control. Pause source reads at a high-water mark with room for one worst-case encoded read and pending escape bytes. Resume below a lower mark. Account for kernel buffers too. At 57600 8N1, even 4096 bytes of backlog take about 0.71 s to drain.
2. Keep descriptors nonblocking and wait for writable readiness only while bytes remain. Advance by each positive write count. Retry interrupted operations against the original monotonic deadline. Leave the offset intact on would-block. Treat persistent zero-progress writes, broken pipes and terminal errors as explicit failures. The process already ignores SIGPIPE. Handle EPIPE at the writer. Limit work per wake so pressure cannot starve control events.
3. Preserve control and timer handling during stalls. Track guard time from DTE activity, independently of queue drains and unrelated notifications. Never interpret a pause forced by local backpressure as proof of a valid escape if unread input remains. Physical DTR is out of band. IP232 DTR shares its stream with data and cannot jump a backlog. Specify a bounded stall policy for this case and for permanently low CTS. Report a forced abort and bytes discarded. Avoid indefinite `tcdrain`.
4. Separate descriptor results from decoded length. A socket EOF, tty hangup, individual NUL byte and a complete IP232 control event need distinct outcomes. On select interruption rebuild the sets and recompute time remaining. Process every valid pipe event or explicitly coalesce wakeups against authoritative state. `util.c:readPipe/writePipe` currently do single calls. The bridge checks only byte zero of its IP and parent pipe reads.

### DTE counters

From the modem's perspective RX means octets received from the caller and TX means octets accepted by the caller-facing transport. Include AT input, echo and replies for port totals. Count raw input before `dce_read_char_raw` turns a byte into a return value. Include both raw echo and ordinary writes. Count IP232 FF pairs once, on completion, and exclude control frames. A short write after the first FF leaves one encoded byte pending. Count neither retries nor disconnected writes. Keep totals thread-safe and sample them before generating the status reply.

These totals cannot show what the PC consumed. Track queued, discarded, short-write, blocked-duration and high-water statistics separately. If call payload totals are added, exclude commands, genuine escapes and result text. Include rejected escape candidates once when released. PPP framing and the service banner are also stream data. Verify end-to-end delivery at the receiver.

## Priority 0 · Bound each call's lifetime

- `serial.c:ser_init_conn` opens with O_NONBLOCK then uses unchecked `F_SETFL, FASYNC`, normally clearing nonblocking mode. Check descriptor flags, speed setters, flush and termios application. Read back the effective settings. Close on initialisation failure. `ip.c:ip_connect` leaks the socket after a failed connect, relevant when the local server is down. Also close on failed bind or listen. Use bounded connection establishment.
- `bridge.c:ctrl_thread` polls through `dce_check_control_lines` every 100 ms. Short DTR pulses can escape observation. A failed status query exits the process, affecting all lines. Retry EINTR. Separate unavailable control capability from actual removal. Treat tty hangup, EOF or terminal device errors as line loss even when DTR is ignored.
- `controls.c:kb_dtr_down` distinguishes ignore, command mode, hangup and reset. Preserve those semantics on a real DTR edge. `ip232_read` reports a falling edge on socket loss only if DTR was high. An absent or replaced virtual cable must end the old simulator session even under &D0 or &D1. Keep the separate direct-connection option in `mdm_disconnect` explicit.
- `ip_thread` can act on socket readability before its wake pipe. The modem thread can close or replace that descriptor. The existing disconnected check cannot distinguish a newly connected call from its predecessor. Use a call generation for events and buffered writes, or eliminate cross-thread descriptor access. Close once, lower carrier according to &C, cancel outstanding writes and clear parser state. Prevent old queued bytes reaching a new call, including data already accepted by the tty. Define an abort-only output flush policy and verify its limits. Do not wait for a blocked NO CARRIER reply before releasing PPP.

## Priority 1 · Integration and adapter portability

The [ISP installer](../../OpenWrt-ISP/KiloBaud-Persistent/install.sh) pins the r3 APK and executable hashes. On the One it selects `kmod-usb-serial-keyspan`. The [launcher](../../OpenWrt-ISP/KiloBaud-Persistent/files/run) accepts only ttyUSB0–99 and speed 57600. It waits for a character device, then calls `tcpser -Z 7701`. The [init service](../../OpenWrt-ISP/KiloBaud-Persistent/files/init) supervises modem and server separately with finite rapid-failure retries. A node can persist briefly during removal or return with another number. Avoid assuming that the first tty belongs to this line. Keep the fixed MVP rate, explicit device choice and one owner. For another adapter, provision its matching driver separately and validate its line capabilities. A ttyUSB name alone establishes none of them. Supporting ttyACM or native UART paths would require launcher review.

The physical contract is 8N1 with crossed TX/RX, common ground, RTS to peer CTS, and each DTR feeding peer DSR and DCD. `ser_get_control_lines` uses local DSR as caller DTR. `ser_set_control_lines` drives local DTR as carrier and rewrites the full signal mask. Prefer a targeted DTR update where supported to avoid disturbing driver-managed RTS. `kb_set_flow` requests CRTSCTS for &K3. CTS state alone cannot prove that transmission pauses. Software flow modes can consume XON/XOFF. Keep the binary PPP trial at &K3 with 8-bit data. IP232 accepts flow settings without implementing hardware gating.

The server binds loopback, forks at most one socat child and starts [pppd](../../OpenWrt-ISP/KiloBaud-Persistent/files/peer) through a raw PTY. Physical flow control ends at the modem. TCP connect can succeed before the next PPP child is ready. Verify child exit and redial, including a queued second connection. Keep `-Z` bypassing Telnet detection for initial FF or 1A. Preserve ordering of CONNECT, the optional PPP welcome and binary traffic. Outside simulator mode, cover fragmented Telnet commands in `parse_ip_data`, encoded output in `line_write` and short file writes in `util.c:writeFile` separately.

## Proposed offline ARM VM regressions

Extend [the existing no-NIC guest](../tests/run.sh) and [probe](../tests/probe.c). Keep fault injection in a test build only. Replay the same ordinary cases against the release build. Record binary and configuration hashes, seed, guest version, queue bounds, deadlines, counts and first differing byte. Use synthetic credentials.

| Case | Method and pass condition |
| --- | --- |
| Stream integrity | Send a deterministic all-octet sequence in both directions, then simultaneously. Include first-byte FF and 1A, repeated FF, PPP flags, escapes, XON/XOFF and false plus sequences. Split around 1, 255, 256 and 1024 bytes. Compare full received streams after draining. |
| Partial progress | Wrap reads, writes and waits for selected descriptors only. Force one-byte writes, interruptions, would-block, split FF pairs, zero progress and terminal errors. Recoverable paths preserve every byte. Fatal paths close once with a recorded reason. |
| Sustained pressure | Stop each loopback peer reading in turn until measured saturation, then both. Resume and verify exact output. Record queue peaks, CPU ticks, RSS and descriptor counts from procfs. Require bounded queues, no spin and responsive control. Repeat with a held sink through hangup. |
| Lifecycle | Inject DTR changes, carrier loss, tty errors, peer EOF and reset during queued output. Repeat refused calls and rapid redial with unique call markers. Check all &D modes, a second independent line, stable descriptor counts, one final indication where applicable and zero stale bytes. |
| PPP | Reuse the namespace caller and asynchronous pppd pair. Match the launcher's one-child limit and optional banner. Check PAP, IPCP, bidirectional pings and a byte-checked transfer. Interrupt under load, verify child, interface and peer route removal, then redial. |

PTY or mocked ioctl tests can exercise state transitions. Only a later, separately authorised physical test can verify CTS gating, real DTR pulse timing, USB buffering, carrier behaviour and unplug recovery for a particular adapter and cable.
