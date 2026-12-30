# Basic AT commands in KiloBaud-Modem r6 and r7

For KiloBaud Internet, set your terminal to **57,600 bit/s, 8N1, hardware RTS/CTS**. Open the serial port at the computer end, type `AT` and press Enter. Expect `OK`. The following example assumes the supplied factory settings, an idle modem and a working local simulator endpoint. Command echo and blank lines are omitted.

```text
AT
OK
ATE0Q0V1&C1&D2&K3X4
OK
ATI
KiloBaud KB-56
OK
ATDT01865 123123
CONNECT 57600
```

`CONNECT` means the modem opened its data connection. A subsequent banner, PPP login and IP address assignment belong to the local service. A terminal alone cannot complete the PPP login.

## Entering commands

- Start a line with `AT` or `at`. The prefix letters must match case for parity detection. After the prefix, letter commands accept either case. The default terminator is carriage return. Backspace edits the command body. Up to 1,023 characters fit after `AT`. Overflow produces `ERROR` at the terminator.
- Put decimal options immediately after the command. An omitted numeric option normally means zero, even when the factory default is different. For instance, `ATE` turns echo off. An option outside an implemented range or overflowing a signed integer returns `ERROR`.
- Ordinary commands run left to right with one final result. `ATE0L4` leaves echo off and returns `ERROR`. Put `A`, `D` or `O` last because each finishes processing the line. Some extension syntaxes validate the whole line first.
- Type `A/` without `AT` or Enter to repeat the previous command line immediately. This can repeat a dial or a setting change. `ATDL` specifically recalls the previous destination.
- **Defaults below are the supplied factory values.** The [configuration file](configuration.md), [saved profiles](AT-profiles-r7.md) and startup commands can change them. The service sets the serial rate independently. The bare executable defaults to 38,400 bit/s without `-s`.

## A to Z at a glance

Each fragment in the first column follows `AT`. A successful setting normally returns `OK`. **Ignored** means the old parser consumes the command and usually returns `OK` without changing any corresponding state. Some command names vary by modem family.

| Command | Conventional purpose | Behaviour in KiloBaud |
| --- | --- | --- |
| `A` | Answer | Answers a ringing TCP call. Idle gives `NO CARRIER`. A numeric suffix is ignored. |
| `B0`, `B1` | Select ITU or Bell signalling | Both accepted and ignored. Higher values give `ERROR`. |
| `C` | Transmitter carrier control | Ignored. Use `&C` for the carrier-detect pin. |
| `D`, `DT`, `DP`, `DL` | Dial or redial | See [dialling](#dialling-and-redial). |
| `E0`, `E1` | Local command echo | Off or on, default `E1`. The line changing echo uses the previous echo setting as you type it. |
| `F` | Legacy duplex selection | Ignored. |
| `G` | Vendor dependent | Ignored. |
| `H`, `H0`, `H1` | Hook control | `H0` hangs up with one `OK`, including when idle. `H1` goes off hook without dialling. |
| `I`, `I0`–`I7` | Identification and product information | Returns the configured text, then the final result. `I` selects slot 0. `I8` gives `ERROR`. |
| `J`, `K` | Vendor dependent | Ignored. Flow control uses `&K`. |
| `L0`–`L3` | Speaker volume | Stored only. Default `L2`. `L0` is valid, including in the Windows initialisation string. |
| `M0`–`M3` | Speaker operation | Stored only. Default `M1`. All modes remain silent. `L4` and `M4` give `ERROR`. |
| `N0`, `N1` | Fixed or automatic modulation selection | Accepted and ignored. Higher values give `ERROR`. Neither enables serial autobaud. |
| `O`, `O0`, `O1` | Return online, optionally retrain | Both modes resume an existing call with a connection result. No retraining occurs. Idle gives `NO CARRIER`. |
| `P`, `T` | Select pulse or tone dialling | Ignored as standalone options, including numeric suffixes. Dial prefixes are described below. |
| `Q0`, `Q1`, `Q2` | Result-code suppression | `Q0` enables replies by default. `Q1` suppresses results, including its own `OK`. `Q2` enables all results like `Q0`, including on incoming calls. |
| `R` | Reverse call roles on some modems | Ignored. A letter inside a dial string is part of the destination. |
| `S` | Register access | See the [register reference](AT-registers-r7.md). |
| `U` | Vendor dependent | Ignored. |
| `V0`, `V1` | Result format | Numeric or text. Default `V1`. The new format applies immediately to the command's own result. |
| `W0`–`W2` | Connection detail and rate selection | Default `W0`. See [connection reports](#connection-reports). |
| `X0`–`X4` | Call progress and connection detail | Default `X4`. The busy response varies by release. `X5` gives `ERROR`. |
| `Y0`, `Y1` | Long-space disconnect | Accepted and ignored. Higher values give `ERROR`. |
| `Z` | Reset and recall | See [profiles](AT-profiles-r7.md). |

The [identity table](AT-reference-r7.md#identity-and-capability-probes) lists the eight editable labels. An empty or absent slot omits its information line. The firmware label can differ from the installed package release.

## Dialling and redial

Use `ATDT01865123123` or `ATDP01865 123123`. The emulator accepts numbers and text. It interprets an initial `T`, `P` or `L` immediately after `D` as a modifier, ignoring case. Only one modifier is consumed. For a name beginning with one of those letters, add an explicit prefix. For instance, `ATDTPORTAL` passes `PORTAL`. A bare `ATDL` recalls the last destination. `ATDL123` supplies a new destination of `123`.

The dial parser skips leading spaces in the destination and takes the rest of the line, including embedded spaces, up to 255 characters. A longer destination gives `ERROR`. Commas, a wait-for-tone letter and trailing punctuation have no telephone timing or return-to-command effect. An empty `ATD`, `ATDT` or `ATDP` clears redial history and goes off hook silently. With no call, the next received data wakes the disconnect handler, which consumes that input and normally replies `OK`.

**Simulator mode** uses `-Z` to send outgoing calls to a single loopback service. It skips Telnet detection. Each nonempty destination reaches that service unless a configured busy number matches. Failure to open it gives `NO CARRIER` and leaves the simulator ready for another command. Different ordinary numbers do not select different rates.

A busy entry such as `-n 08450796699=BUSY` uses digits on the left. Matching drops spaces, parentheses, hyphens and dots from the dialled number. Leading zeroes matter. Other characters prevent a numeric busy match. A remembered number can be busy or unsuccessful because the modem remembers the attempt before connecting.

| Operation | r6 | r7 |
| --- | --- | --- |
| `ATDL` with empty history | Writes the line separator and takes the empty-dial path without an immediate final result. | Returns `ERROR` and stays in command mode. |
| `ATDL` with history under `-Z` | Prints the remembered destination before the call result, even with echo off. | Redials without printing the destination. |
| Configured busy number at `X0`, `X1` or `X2` | `BUSY` | `NO CARRIER` |
| Configured busy number at `X3` or `X4` | `BUSY` | `BUSY` |

**Legacy network mode** is active without `-Z`. A nonempty dial string can open a real TCP connection. Exact, case-sensitive phonebook matches supply the target. Unmatched strings become host names or IPv4 addresses with an optional port, default 23. Keep legacy names and targets within 127 characters. Both versions print the recalled target string on legacy redial. Keep `-Z` in the isolated ISP deployment.

## Answering, escaping and hanging up

An incoming TCP connection to the normal modem listener produces `RING`. With automatic answering off by default, type `ATA` to answer. In an otherwise idle session the first ring is immediate and subsequent rings are roughly four seconds apart. After ten unanswered rings the default listener sends `NO ANSWER` or the configured message to the **network caller** and closes the call. A caller reaching a fully occupied listener can receive a network-side busy message. These notices are separate from the serial result codes.

`ATA` on a ringing line enters data mode and reports the connection. On an already connected line it resumes data silently. `ATH1` during ringing takes the call off hook and remains in command mode. Use `ATA` for the normal answer sequence. Legacy direct connections configured with `-D` bypass normal ringing and may retain the underlying network connection across a local hangup.

To reach command mode from an active terminal session, pause transmission for at least one second, send `+++` rapidly **without Enter**, then pause again for at least one second. These are factory timings. A successful escape returns `OK` and keeps the call. Extra characters during the guard interval pass through with the attempted escape. An incomplete sequence can wait up to one second between characters. Use `ATO` to resume or `ATH` to hang up. During PPP, let the dialler disconnect through DTR.

## Connection reports

`W0` normally reports the terminal rate. `W1` adds modulation, line rate, error correction and compression lines in that order. The simulated line reports `NONE` for modulation, error correction and compression. `W2` selects the simulated line rate for the final connection result. Extended register settings can independently select that rate or request the extra lines. The MVP sets both rates to 57,600 bit/s. None of these controls changes the physical speed.

`X0` requests a plain `CONNECT`. `X1` through `X4` include a recognised speed. On a conventional modem `X2` typically adds dial-tone detection, `X3` busy detection and `X4` both. KiloBaud generates no dial tone and performs no tone detection. The r7 distinction for configured busy numbers is shown above. `Q1`, `V0` and `X0` each suppress the extra verbose connection lines. Requested information such as `ATI` remains visible with `Q1`. Echo control is independent.

### Numeric results

With `ATV0`, the modem sends decimal codes using the configured line separators. `ATV1` restores words. For example, `ATQ0V0` normally replies `0`, and a successful 57,600 bit/s call with `X4` replies `18`.

| Number | Text equivalent | When seen |
| ---: | --- | --- |
| 0 | `OK` | Successful command |
| 1 | `CONNECT` | `X0` or a rate without a selected result code |
| 2 | `RING` | Incoming call |
| 3 | `NO CARRIER` | Call loss, failed connection, answer or resume without a call, or r7 busy fallback |
| 4 | `ERROR` | Rejected command or parameter |
| 6 | `NO DIALTONE` | Defined only. No dial-tone detector. |
| 7 | `BUSY` | Configured simulator busy response |
| 8 | `NO ANSWER` | Defined only for the serial result table. The ring timeout sends text to the caller. |

| Rate in bit/s | Code | Rate in bit/s | Code |
| ---: | ---: | ---: | ---: |
| 600 | 9 | 38400 | 28 |
| 1200 | 5 | **57600** | **18** |
| 2400 | 10 | 115200 | 19 |
| 4800 | 11 | 230400 | 20 |
| 9600 | 12 | 460800 | 21 |
| 19200 | 14 | 921600 | 22 |

The text for code 9 is `CONNECT 0600`. The source defines codes 13, 24 and 25 for 14,400, 7,200 and 12,000 respectively, but the rate selector falls back to plain `CONNECT` for those rates and for 300. A defined result alone gives no assurance that the serial driver supports a rate.

## Carrier, DTR and flow control

| Command | Effect |
| --- | --- |
| `AT&C0` | Force carrier detect high, including when idle. |
| `AT&C1` | Default. Carrier follows the connection. Either carrier setting can give `ERROR` if the control-line update fails. |
| `AT&D0` | Ignore a falling DTR edge. |
| `AT&D1` | During connected data transfer enter command mode, send `OK` and retain carrier. |
| `AT&D2` | Default. Drop the call and retain current settings. A previously connected call reports `NO CARRIER`. |
| `AT&D3` | Drop the call and reload startup settings even on an idle DTR drop. Restored Q and V govern any disconnect result. |
| `AT&K0` | Disable flow control. |
| `AT&K3` | Default. Use hardware RTS/CTS for serial PPP. |
| `AT&K4`, `AT&K5` | Use software XON/XOFF. Mode 5 aliases 4 and lacks transparent escaping. |
| `AT&K6` | Combine hardware and software flow control. |

Other values give `ERROR`. Without a digit each selects zero. For a full-handshake null modem, the server adapter drives client carrier from its DTR output and senses client DTR on its DSR input. The optional `-I` switch inverts carrier polarity. A physical DTR pulse must last long enough for polling to observe it. A falling edge while idle under `&D2` or `&D3` produces no disconnect result.

The serial driver must accept a flow change before the modem records it. Software flow control may consume binary data. IP232 records the selection and carries virtual DTR and carrier events. It cannot demonstrate physical RTS/CTS.

## Remaining legacy extensions and unknown commands

The following groups lack operating handlers in both releases. Their conventional meanings vary by vendor. An isolated, syntactically complete token generally gets `OK`. These options have no active defaults.

| Forms | Typical use on other modems |
| --- | --- |
| `&A`, `&E`, `&U` | Additional results, error control or rate limits, depending on model |
| `&B`, `&N` | Terminal or line rate control |
| `&G`, `&P` | Guard tone and pulse dial timing |
| `&H`, `&I`, `&R`, `&S` | Transmit and receive flow control, RTS and DSR policy |
| `&J`, `&L` | Jack or line selection |
| `&M`, `&Q`, `&X` | Synchronous operation, communication mode and clock selection |
| `&O` | Vendor-specific option |
| `&T` | Modem tests and loopback |
| `&Z` | Stored dial number syntax only. `AT&Z0=123` normally gives `OK` without saving a number. `AT&Z0?` produces no number. Missing slot or missing assignment/query syntax gives `ERROR`. |
| `%`, `\`, `:`, `-` followed by a letter and optional digits | Vendor extensions such as `%C` compression, `%E` retraining or `\N` error correction. No corresponding negotiation occurs. |

The legacy parser usually skips an unhandled token, then continues with the next one. A longer unknown word can contain real commands. Avoid using it as a capability test. The standalone diagnostic extensions have separate rules. In particular, r7 rejects unknown plus and hash extensions before they can change preceding options, while preserving those characters inside a dial destination.

## Scope of the reference

These behaviours come from the [token parser](../src/getcmd.c), [command handlers](../src/modem_core.c), [controls](../src/controls.c), [bridge timers](../src/bridge.c), [phonebook](../src/phone_book.c) and [line connection code](../src/line.c). The r6 comparison uses commit `b76a642`. The [ARM guest probe](../tests/probe.c) covers selected paths, including the Windows startup sequence, escape and resume, DTR, carrier, r7 redial and busy reporting. Descriptions of lesser-used incoming and legacy commands follow the source and carry no claim of hardware validation.
