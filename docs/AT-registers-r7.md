# S-register reference for KiloBaud KB-56

KiloBaud-Modem r6 and r7 · KiloBaud Internet Systems

For the standard **57600 bit/s, 8N1, RTS/CTS** connection, leave the register defaults in place. Windows can set `S7=60` and `S95=47` during dialling. The first value is stored for compatibility. The second adds connection details. Neither setting changes the serial speed, the service speed or PPP throughput.

## Read and change a value

Send commands in command mode. End each line with Enter, normally carriage return. Keep the `AT` prefix in the same case, either `AT` or `at`. Use the following forms for every register in the tables.

| Operation | Syntax | Example | Expected result with factory responses |
| --- | --- | --- | --- |
| Read the active value | `ATSn?` | `ATS12?` | `050` then `OK` at the factory setting |
| Set the active value | `ATSn=v` | `ATS95=47` | `OK` |
| Write and read on one line | `ATSn=vSn?` | `ATS95=47S95?` | `047` then `OK` |
| Inspect all active registers | `AT&V` | `AT&V` | The active profile including entries such as `S95:047` |

Use **decimal** register numbers and values. The accepted numbers are **0 through 30 and 95 only**. Values run from **0 through 255**. Leading zeros are fine. Readback uses at least three digits. The tables show the result of a fresh factory read, before a saved profile, initialisation string or caller changes anything.

- `ATS?`, `ATS7`, `ATS95=`, `ATS95=-1`, `ATS95=256`, `ATS31?` and `ATS96=0` give `ERROR` with `Q0V1`. There is no separate register selection command. Give the number on each access.
- A failed register assignment leaves that register unchanged. Commands on a compound line generally run from left to right. For example, `ATS7=60S95=256` changes S7 before the error. Use digits alone for each value. A following letter can begin another command.
- `V0` gives numeric final results, including `0` for success and `4` for an error. Register values keep their decimal padding. `Q1` suppresses final results and still permits requested readback. Use `ATQ0V1` to restore text results.

## Incoming calls, command characters and dialling

**Stored only** means a write, readback and profile save work. The simulator gives the value no further effect. Units for these entries describe the original modem convention.

| Read | Default | Conventional purpose and unit | KiloBaud behaviour |
| --- | --- | --- | --- |
| `ATS0?` | `000` | Rings before automatic answer | **Active for incoming calls.** Zero leaves answering to `ATA`. A positive value answers when the count reaches that many rings. Outgoing ISP calls use `ATD` independently. |
| `ATS1?` | `000` | Current ring count, rings | **Live.** Resets at the start of normal incoming ringing and increments on each ring. Writes are accepted and can affect auto-answer. Excluded from profile save and recall. |
| `ATS2?` | `043` | Online escape character, ASCII code | **Active.** 43 means `+`. Values 128 through 255 disable escape recognition. |
| `ATS3?` | `013` | Command terminator, ASCII code | **Active.** 13 is carriage return. Also supplies the first result framing byte. A change affects the reply to the command itself. |
| `ATS4?` | `010` | Response line feed, ASCII code | **Active.** 10 is line feed. Sets the second result framing byte. S3 still ends input. |
| `ATS5?` | `008` | Command editing character, ASCII code | **Active.** 8 is backspace. Deletes the last buffered character after the AT prefix. |
| `ATS6?` | `002` | Pause before blind dialling, seconds | **Stored only.** No dial-tone wait. |
| `ATS7?` | `050` | Wait for remote carrier, seconds | **Stored only.** Setting 60 does not set a network connection or PPP authentication timeout. |
| `ATS8?` | `002` | Pause for a dial-string comma, seconds | **Stored only.** No timed comma pause. |
| `ATS9?` | `006` | Carrier qualification time, tenths of a second | **Stored only.** No simulated delay before recognising carrier. |
| `ATS10?` | `014` | Delay after carrier loss, tenths of a second | **Stored only.** No grace period on disconnect. |
| `ATS11?` | `095` | Touch-tone duration, milliseconds | **Stored only.** No DTMF tones are generated. |
| `ATS12?` | `050` | Escape guard time, 20 ms per unit | **Active.** 50 gives one second of quiet on each side of the escape sequence. |

On the normal incoming call path, the first ring is immediate. Subsequent rings are nominally four seconds apart. With S0 at zero and the live counter untouched, the next ring cycle after ten unanswered rings closes the incoming connection and sends the remote caller the configured no-answer message. The default is `NO ANSWER`. S1 can retain the last count after this timeout. A normal hangup clears it. Leave S1 under modem control.

### Protect command access

**Keep S3, S4 and S5 at 13, 10 and 8.** Input uses seven-bit characters. A terminator above 127 is unreachable, and the editing character takes precedence if S3 equals S5. Zero can disrupt input or truncate formatted output. Even a valid replacement can make a dialler miss every response.

If you changed S3 to a reachable character, send `ATS3=13` followed by the **current** terminator. Then send `ATS4=10S5=8` with carriage return. If command entry is impossible, stop the service, check the factory file and back up the affected line's profile file. Follow [profile recovery](profiles.md#storage-and-recovery) before restarting. A saved slot can reapply the unwanted setting.

### Escape from online data mode

With the defaults, stop sending for a little over one second, send `+++` **without Enter**, then stay quiet for a little over one second. Expect `OK` with `Q0V1`. Carrier stays up. Use `ATO` to resume or `ATH` to hang up. Try this on a terminal session with a quiet peer. A running PPP client owns the port and can send traffic at any time.

The modem holds up to three candidate escape characters. An interrupted sequence such as `+++x` passes through as data. One or two candidates can wait for a separate one-second inter-character timeout. S12 controls the quiet intervals only. A very short guard, especially zero, risks accidental escapes. With `ATS2=255`, plan a working hangup method such as a DTR drop under `&D2`. Combining disabled escape recognition with `&D0` removes both of those local controls.

## Compatibility registers S13 through S29

These are **all stored only**. Older modem families assigned different meanings to these numbers. The examples show why a legacy script might refer to them. Each slot holds one independent byte. KiloBaud treats the bit fields as ordinary decimal values and does not synchronise them with the commands they once represented.

| Read | Default | Conventional purpose and unit | Effect in KiloBaud |
| --- | --- | --- | --- |
| `ATS13?` | `000` | Reserved or vendor options, byte | Stored only |
| `ATS14?` | `000` | General command options, bit mask | Stored only. Use `E`, `Q` and `V` directly. |
| `ATS15?` | `000` | Reserved or vendor options, byte | Stored only |
| `ATS16?` | `000` | Modem test modes, bit mask | Stored only. No loopback test starts. |
| `ATS17?` | `000` | Reserved or vendor options, byte | Stored only |
| `ATS18?` | `000` | Modem test duration, seconds | Stored only |
| `ATS19?` | `000` | Reserved or vendor options, byte | Stored only |
| `ATS20?` | `000` | Reserved or vendor options, byte | Stored only |
| `ATS21?` | `000` | Serial control options, bit mask | Stored only. Use `&C` and `&D` directly. |
| `ATS22?` | `000` | Speaker and result options, bit mask | Stored only. Use `L`, `M` and `X` directly. |
| `ATS23?` | `000` | Serial format and guard-tone options, bit mask | Stored only |
| `ATS24?` | `000` | Sleep inactivity interval, seconds | Stored only. No sleep mode. |
| `ATS25?` | `000` | DTR detection delay, often 10 ms per unit in asynchronous mode | Stored only. No adjustment of DTR sampling. |
| `ATS26?` | `000` | Synchronous RTS-to-CTS delay, 10 ms per unit | Stored only. Use `&K3` for hardware flow control. |
| `ATS27?` | `000` | Connection and synchronous mode options, bit mask | Stored only |
| `ATS28?` | `000` | Vendor or pulse-dial options, bit mask | Stored only |
| `ATS29?` | `000` | Hook-flash duration, often 10 ms per unit | Stored only. No telephone line flash. |

## Inactivity and connection reporting

| Read | Default | Conventional purpose and unit | KiloBaud behaviour |
| --- | --- | --- | --- |
| `ATS30?` | `000` | Inactivity disconnect, 10 seconds per unit | **Partial.** Zero disables the timer. A nonzero value requests a disconnect after inactivity in online data mode. |
| `ATS95?` | `000` | Extended connection results, bit mask | **Partial.** Bits 0, 2, 3 and 5 affect reporting. All eight bits survive readback. |

**Leave S30 at zero for PPP.** For example, `ATS30=6` requests a nominal 60-second idle interval. The bridge gives escape timing priority and other events can restart its wait. The actual delay can be longer. Command mode suspends this timeout. The separate direct-connection mode can keep the underlying link open on a normal disconnect. Use a session timer at the PPP layer if a precise limit matters.

### S95 bit mask

Add the decimal masks for the options you want and write the total with `ATS95=v`. Bit 0 is the least significant bit. The information lines appear before the final connection result, in the order shown.

| Bit | Decimal mask | Meaning | Visible result when enabled |
| --- | --- | --- | --- |
| 0 | 1 | Show simulated line speed on CONNECT | Selects the modem-side rate, also selected by `W2`. |
| 1 | 2 | Append an error-correction suffix | Stored only. There is no negotiated ARQ suffix. |
| 2 | 4 | Modulation and line rate | `+MCR: NONE` then `+MRR: 57600` on the reference line |
| 3 | 8 | Error correction | `+ER: NONE` |
| 4 | 16 | Reserved | Stored only |
| 5 | 32 | Data compression | `+DR: NONE` |
| 6 | 64 | Reserved | Stored only |
| 7 | 128 | Reserved | Stored only |

The Windows initialisation value **47** is **1 + 2 + 4 + 8 + 32**. It reads back as `047`. Under `Q0V1W0X4` a successful simulator call gives the following lines, with blank framing lines omitted.

```text
+MCR: NONE
+MRR: 57600
+ER: NONE
+DR: NONE
CONNECT 57600
```

### How W, X, Q and V affect S95

- **W0** is the default. It uses the computer-side serial rate for `CONNECT` unless bit 0 selects the simulated line rate. **W1** adds masks 4, 8 and 32 for output only. **W2** selects the simulated line rate. S95 still selects information groups in W0 and W2. Changing W leaves the value returned by `ATS95?` intact.
- **X0** gives plain `CONNECT` in text mode. **X1 through X4** permit speed reporting and extended lines. The factory setting is X4. The reference service sets both rates to 57600 bit/s, so changing the rate source can produce identical text. A rate without a matching result code falls back to plain `CONNECT`.
- **Q1** suppresses connection results. **V0** suppresses the extended text and uses a numeric result, normally `18` at 57600 with X1 through X4 or `1` with X0. Use **Q0V1** for normal text output.
- For a dialler that expects a single `CONNECT 57600` line, use `ATQ0V1W0X4S95=0` in command mode. A later dialler initialisation string may change these settings. `ATO` can also produce connection information when resuming an active call.

## Factory settings, profiles and verification

Edit [the template](../config/modem.conf) or the installed `/etc/tcpser/modem.conf` using lowercase keys such as `s95=0`. Use each key once. Invalid numbers, values or duplicate keys stop configuration loading. Omitted S13 through S29 start at zero. Restart between calls after changing the file. `AT&F` recalls the factory settings loaded at startup. `AT&W0` and `AT&W1` save the active settings except S1. A saved startup profile and the caller's initialisation string can override factory values. Read [configuration](configuration.md) and [profiles](profiles.md) before overwriting a slot.

The [VM probe](../tests/probe.c) and [recorded run](../results/vm.log) cover Windows startup and the S95 result order, S0 and S7 readback, invalid register numbers, missing and excessive values, S95 at 255, profile recall, guarded escape at S12 equal to 10 and disabled escape at S2 equal to 255. The register tables also draw on the [parser](../src/getcmd.c), [modem handlers](../src/modem_core.c), [bridge timers](../src/bridge.c) and [profile code](../src/profiles.c). Incoming ring timing, every compatibility slot, unusual command delimiters, all S95 combinations and exact S30 timing have no exhaustive coverage in that probe. The VM exercises a simulated serial link. It cannot establish how a physical dialler handles every reply.
