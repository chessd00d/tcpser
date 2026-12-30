# KiloBaud-Modem r7 AT command chart

[README](../README.md) · [Full reference and example replies](AT-reference-r7.md) · [Profile storage](AT-profiles-r7.md) · [S-registers](AT-registers-r7.md)

This chart describes the r7 interpreter with the [supplied settings](../config/modem.conf), `-s 57600` and simulator mode (`-Z`). Type a command followed by Enter unless indicated. Examples assume text results (`Q0V1`). An `OK` acknowledges a command. It can mean three different things even in a single Windows initialisation string.

| Example | Reply | What changed? |
| --- | --- | --- |
| `AT&K3` | `OK` | **Implemented.** The serial driver accepted RTS/CTS. |
| `ATL0` | `OK` | **Stored only.** The volume setting is now zero. The emulator has no audio output. |
| `ATN1` | `OK` | **OK only.** No setting is retained and no negotiation takes place. |

**Simulated** means the modem supplies a result using local data or a TCP connection. **Partial** means the command has the specific limitations below. **Unsupported** denotes rejected forms. An unknown legacy token may be silently skipped, so an `OK` alone is a poor capability test.

## Calling and line control

| Command | Status | Observable behaviour |
| --- | --- | --- |
| `AT` | Implemented | Replies `OK` when idle with normal results enabled. |
| `A/` | Implemented | Repeats the previous command immediately. Omit the `AT` prefix and Enter. Can dial or write settings again. |
| `ATA` | Implemented | Answers a ringing TCP call. Idle gives `NO CARRIER`. |
| `ATD<number>`, `ATDT<number>`, `ATDP<number>` | Simulated | Accepts digits or text. Opens the configured local TCP service. A configured busy number can give `BUSY`. No tones or pulses. |
| `ATDL` | Implemented | Retries the last destination, even a busy one. Empty history gives `ERROR`. |
| `ATH`, `ATH0`, `ATH1` | Implemented | Hang up with `H0` or bare `H`. `H1` takes the line off hook. |
| `+++` | Implemented | Escape to command mode without dropping the call. Allow over one second of silence before and after, with no Enter. |
| `ATO`, `ATO0`, `ATO1` | Partial | Resume the call or report `NO CARRIER` when idle. `O1` does no retraining. |
| `AT&C0`, `AT&C1` | Implemented | Force carrier high or follow the connection. |
| `AT&D0`–`AT&D3` | Implemented | On DTR drop, ignore (0), escape a data call (1), hang up (2), or hang up and reload startup settings (3). |
| `AT&K0`, `AT&K3`, `AT&K4`, `AT&K6` | Implemented | Off, RTS/CTS, XON/XOFF or both. Prefer `&K3` for binary PPP. |
| `AT&K5` | Partial | Same as `&K4`. Transparent software flow control is absent. |

Physical line control depends on the driver and cable. IP232 carries virtual DTR and carrier. Without `-Z`, dial strings can address real network hosts. See [dial syntax, empty numbers and legacy network mode](AT-basic-r7.md#dialling-and-redial).

## Display, identity and diagnostics

| Command | Status | Observable behaviour |
| --- | --- | --- |
| `ATE0`, `ATE1` | Implemented | Turn command echo off or on. |
| `ATQ0`, `ATQ1` | Implemented | Enable or suppress final results. `Q1` suppresses its own `OK`. |
| `ATQ2` | Partial | Behaves like `Q0`, including incoming calls. |
| `ATV0`, `ATV1` | Implemented | Numeric or text results. Success is `0` or `OK`. |
| `ATW0`–`ATW2` | Partial | Select rate source or extra connection details. Both reference rates are 57600. |
| `ATX0`–`ATX4` | Partial | `X0` omits rate information. Busy entries give `NO CARRIER` at 0–2 and `BUSY` at 3–4. No dial-tone detection. |
| `ATI`, `ATI0`–`ATI7`, `AT+GMI`, `AT+GMM`, `AT+GMR` | Simulated | Editable identity strings. Bare `I` uses slot 0. Use `tcpser -V` on the host for the build version. |
| `AT+GCI?`, `AT+GCI=?` | Simulated | Report the configured country or its one-item list. Default `B4` (UK). |
| `AT+IPR?`, `AT+IPR=?` | Implemented | Report the configured fixed rate or its one-item list. The reference line gives `57600`. |
| `AT+IFC?`, `AT+IFC=?`, `AT+IFC=2,2` | Partial | Read, list or set matched pairs. `0,0`, `1,1`, `2,2` select `&K0`, `&K4`, `&K3`. Reading `&K6` gives `ERROR`. |
| `AT+FCLASS` or `AT#CLS` with `?`, `=?` or `=0` | Partial | Data class 0 only. Queries report `0`. Selecting 0 simply acknowledges the existing mode. |
| `AT$STATUS` | Implemented | [Live line diagnostics](status.md). Disabled with `diagnostics=0`, which gives `ERROR`. |

## Settings, profiles and registers

| Command | Status | Observable behaviour |
| --- | --- | --- |
| `ATL0`–`ATL3`, `ATM0`–`ATM3` | Stored only | Volume and speaker mode appear in the settings. Both can be saved. |
| `AT&V`, `AT&V0` | Implemented | Display active settings and startup selection. Saved snapshots are omitted. |
| `AT&W0`, `AT&W1` | Implemented | **Can write a file.** Save active settings to slot 0 or 1. Excludes live ring count S1. |
| `AT&Y0`, `AT&Y1` | Implemented | **Can write a file.** Choose startup slot for the next start or `&D3` reset. |
| `ATZ`, `ATZ0`, `ATZ1` | Implemented | Hang up and recall a slot. Bare `ATZ` always selects slot 0. An empty slot recalls factory settings. |
| `AT&F`, `AT&F0`, `AT&F1` | Implemented | Recall the same factory baseline loaded at startup. Leaves saved profiles intact. |
| `ATS0`–`ATS5`, `ATS12` | Implemented | Auto-answer, ring count, escape character, terminator, line feed, backspace and escape guard time respectively. |
| `ATS6`–`ATS11`, `ATS13`–`ATS29` | Stored only | Byte values read back. For example, `ATS7=60` does not set the PPP timeout. |
| `ATS30` | Partial | Approximate idle timeout in units of ten seconds. Zero disables it. |
| `ATS95` | Partial | Bits 0, 2, 3 and 5 affect connection reports. Other bits only read back. Error correction and compression report `NONE`. |

For each register use `?` to read or `=0` through `=255` to write. For example, `ATS95=47S95?` gives `047` and `OK`. See the [bit table](AT-registers-r7.md#s95-bit-mask). Both profile slots and the startup selector share one file per line. The supplied `profile_path` in `/etc/tcpser/modem.conf` expands to `/etc/tcpser/profile-0.bin` on line zero. Empty `profile_path=` keeps them in memory until the process exits. See [what gets saved](AT-profiles-r7.md).

## Compatibility tokens and errors

| Command or example | Status | Observable behaviour |
| --- | --- | --- |
| `ATB0`, `ATB1`, `ATN0`, `ATN1`, `ATY0`, `ATY1` | OK only | No modulation, automatic rate selection or long-space disconnect. Values above 1 give `ERROR`. |
| `ATC`, `ATF`, `ATG`, `ATJ`, `ATK`, `ATP`, `ATR`, `ATT`, `ATU` | OK only | Standalone legacy tokens are ignored. `ATK` differs from `AT&K`. |
| `AT&A`, `&B`, `&E`, `&G`–`&J`, `&L`–`&U`, `&X` | OK only | Unimplemented ampersand tokens are skipped. Prefix each standalone token with `AT`. |
| `AT&Z0=123`, `AT&Z0?` | OK only | No number is saved or returned. Use the host phonebook option `-n`. |
| `AT%C1`, `AT\N3`, other legacy percent, backslash, colon and hyphen tokens | OK only | Syntactically complete tokens are normally skipped. No compression or correction is negotiated. |
| `ATL4`, `ATI8`, `AT&K2`, `ATS31?`, `ATS95=256`, `AT&W2` | Unsupported | `ERROR` for invalid values, registers or slots. |
| `AT+IPR=57600`, `AT+GCI=B4`, `AT+IFC=1,2`, `AT+FCLASS=1` | Unsupported | `ERROR` for rate or country changes, unequal flow modes, fax or voice. |

Send extended queries separately. Basic commands run left to right, so a later error can leave an earlier change in force. This chart summarises the [parser](../src/getcmd.c) and [handlers](../src/modem_core.c). The [test log](../results/vm.log) covers selected sequences. See [evidence and limits](AT-reference-r7.md#evidence-and-limits) for the distinction between scripted and physical tests.
