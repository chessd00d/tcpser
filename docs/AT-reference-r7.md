# KiloBaud KB-56 AT command reference for v0.2.0

**[Quick chart](AT-chart-r7.md)** groups commands by what they actually do, including commands that accept a setting without acting on it.

KiloBaud-Modem v0.2.0 retains the r7 interpreter. This guide covers local simulator mode (`-Z port`). Check the version with `kilobaud-modem -V` or the compatibility name `tcpser -V` on the server. The [editable identity strings](configuration.md) alone cannot identify a build.

| Find a command | What to look for |
| --- | --- |
| [Basic commands and result codes](AT-basic-r7.md) | Dialling, redial, disconnect, command mode, echo, result format, carrier and flow control |
| [Registers](AT-registers-r7.md) | S0–S30, S95, defaults, masks, timing and unused registers |
| [Saved and active profiles](AT-profiles-r7.md) | &W, &Y, Z, &F, &V, storage, recovery and backup |
| [Modem controls](controls.md) | DTR, carrier, hardware flow control and speaker settings |
| [Serial port ownership](ownership.md) | Exclusive use and busy ports on Linux |
| [Live status report](status.md) | Reading the driver state without another open |
| [Factory settings](configuration.md) | Editable identity, control modes and per-line settings |

**How to read an answer.** Functional commands change a real control or return information. Simulated commands describe a local service. Stored-only settings can be read back without changing the emulated line. Partial support covers only the actions listed. Ignored commands can still produce OK. Unsupported syntax normally returns ERROR. In the basic interpreter a failed compound command may already have changed earlier settings. A final OK alone proves very little. The modem is silent and does not negotiate analogue modulation, V.42 or V.42bis.

For these examples set `-s 57600` and use 8N1 with RTS/CTS at both ends. Without `-s` the program defaults to 38,400 bit/s. The rate is symmetric. The display below assumes verbose results, Q0 and default CR/LF. Send one line terminated by carriage return. Echo is enabled initially. A terminal is useful before dialling or after genuine hangup. Close it before Windows uses the same COM port. During active PPP the byte stream belongs to PPP.

## Identity and capability probes

These are complete, case-insensitive command lines. The examples omit echo and blank lines. Information is followed by OK under V1 Q0. V0 changes the final code to 0 or 4 for success or failure. Q1 suppresses the final code. The optional trailing question mark on GMI, GMM and GMR is accepted. An empty identity entry suppresses its information line.

| Command | Intended use | Actual result on the shipped profile |
| --- | --- | --- |
| `ATI`, `ATI0`, `AT+GMM` | Identify model | KiloBaud KB-56 from ati0 |
| `ATI1` | Vendor identification or checksum | KB-56 from ati1. No checksum calculation |
| `ATI2` | Vendor information or self-test | KiloBaud Internet Systems from ati2. No self-test |
| `ATI3`, `AT+GMR` | Firmware revision | KiloBaud KB-56 Firmware 1.00 from ati3. This is editable text |
| `ATI4`, `AT+GMI` | Manufacturer | KiloBaud Internet Systems from ati4 |
| `ATI5` | Additional identity | Hayes Compatible External Data Modem from ati5 |
| `ATI6` | Link data | Asynchronous serial data from ati6. Static text |
| `ATI7` | Model detail | KB-56 from ati7 |
| `ATI8` and higher | Vendor extension | ERROR |
| `AT+FCLASS?`, `AT#CLS?` | Read service class | 0, meaning data |
| `AT+FCLASS=?`, `AT#CLS=?` | List service classes | 0 only |
| `AT+FCLASS=0`, `AT#CLS=0` | Select data | OK, already selected. Other values including fax and voice give ERROR |
| `AT$STATUS` | Local diagnostic extension | [Status fields](status.md) and OK. With diagnostics=0 it returns ERROR. No second open, profile save or dial |

## Country, rate and flow control

The [Conexant command reference](https://www.arcelect.com/IML56_modem_AT_commands.pdf#page=35) describes the country command and [rate and flow syntax](https://www.arcelect.com/IML56_modem_AT_commands.pdf#page=55). KiloBaud implements a limited subset.

| Command | Expected purpose | Actual KiloBaud action and verbose data |
| --- | --- | --- |
| `AT+GCI?` | Country of installation | `+GCI: B4` by default. Simulated UK identity only |
| `AT+GCI=?` | Available country settings | `+GCI: (B4)` for the shipped configuration. A different country key changes both replies. Serial setters return ERROR |
| `AT+IPR?` | Configured terminal rate | `+IPR: 57600` for this MVP. Reads configured speed. Use AT$STATUS to compare the actual driver settings |
| `AT+IPR=?` | Supported terminal rates | `+IPR: (57600)` on this line. Any setter, including 0, returns ERROR and leaves the speed unchanged |
| `AT+IFC?` | Selected local flow control | `+IFC: 2,2` for &K3. &K0 gives 0,0. &K4 and &K5 give 1,1. &K6 combines hardware and software, so this query returns ERROR |
| `AT+IFC=?` | Capability list | `+IFC: (0,1,2),(0,1,2)`. Only matched pairs work |
| `AT+IFC=2,2` | Set hardware flow control | Same handler as &K3. Also accepts 0,0 for &K0 and 1,1 for &K4. Mixed, missing or out-of-range values return ERROR. Use 2,2 for serial PPP |

Set `country=B4` in `/etc/kilobaud-modem/modem.conf`. Exactly two hexadecimal digits are required. Lowercase is normalised. Duplicate or malformed keys fail startup. An omitted value line defaults to B4. These standalone extensions reject malformed suffixes. The dial parser accepts international numbers such as ATDT+441865123123. All simulator calls stay local.

## Windows and terminal examples

The following uses the initialisation sent by the Windows Standard 56000 bps Modem with low speaker volume and dial-tone waiting disabled. An interactive terminal can also issue these commands. The second command restores factory controls and then disables echo. Extended indications depend on S95 and W/X.

```text
AT
OK
AT&FE0V1&C1&D2S95=47S0=0
OK
ATS7=60L0M1&K3N1X3
OK
AT+GMM
KiloBaud KB-56
OK
ATS95?
047
OK
ATDT01865123123
+MCR: NONE
+MRR: 57600
+ER: NONE
+DR: NONE
CONNECT 57600
```

Any welcome banner comes from the connected service. Windows can hide it. In `-Z` mode calls use the configured loopback service.

On a terminal call, leave a quiet interval longer than one second at the factory S12 value, type `+++` without Enter and wait through another quiet interval. An OK indicates command mode. Use `AT$STATUS` to check CONNECTED=1. Use `ATO` to resume data, or `ATH` in command mode to hang up. Normal Windows disconnection drops DTR with &D2. Check that carrier falls before redialling. An empty `ATDL` history returns `ERROR`. Redial of an engaged number stays engaged, and a previous successful number is retained across DTR hangup.
