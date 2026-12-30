# KiloBaud-Modem

> **AI disclosure** — We used OpenAI Codex to help engineer, test and document the KiloBaud changes to tcpser. The [original project and its contributors](#licence-authors-and-history) are credited below.

**[AT command chart for r7](docs/AT-chart-r7.md)** · [Full command reference](docs/AT-reference-r7.md) · [Factory settings](config/modem.conf) · [Licence](COPYING)

A Hayes-style serial modem emulator derived from [Jim Brain's tcpser](https://github.com/go4retro/tcpser). Connect a vintage computer or a Windows dialler to a local TCP service, including a PPP server, using AT commands over RS-232. An IP232 client can take the place of the serial cable.

## Why we forked tcpser

We wanted an old computer to be able to dial an ISP again using its own modem driver, phone number and PPP software. Jim Brain's tcpser already gave us a way to connect serial programs to TCP services such as a BBS. Our work focuses on the parts a dialler depends on, from the first `AT` to a clean hangup and a second call.

For example, the Windows Standard 56000 bps Modem used to stop before dialling because its quietest speaker setting, `L0`, returned `ERROR`. KiloBaud accepts the setting and remembers it. The speaker stays silent. By contrast, `&K3` really enables hardware flow control on a supported serial device. The [command chart](docs/AT-chart-r7.md) explains what each reply means.

Our first public release is **[KiloBaud-Modem v0.1.0 (r7)](https://github.com/chessd00d/tcpser/releases/tag/v0.1.0)**. The executable remains `tcpser` and reports engineering revision r7. The reference serial connection is **57,600 bit/s in both directions, 8N1, RTS/CTS and DTR**. Set the same serial speed at both ends. The name KB-56 is configurable. No telephone line, modem tones, V.42 error correction or V.42bis compression are emulated.

## How a call works

```text
Computer and dialler  <-- RS-232 null modem -->  KiloBaud-Modem
                                                     |
                                              loopback TCP (-Z)
                                                     |
                                    local service, e.g. a BBS or
                                    socat -> pseudo-terminal -> pppd
```

In our OpenWrt One setup the modem owns the USB serial port. With `-Z`, a simulated number selects the same local service on every call unless it matches a busy entry. No telephone number is called. When the backend accepts the connection, the modem reports `CONNECT` and passes bytes between the two ends. The PPP server handles authentication and IP addresses. A BBS can instead present a text login directly to a terminal program.

The goal is reliable operation with ordinary serial hardware and existing diallers. The Linux serial path uses the operating system's tty driver. There is no Keyspan-specific protocol in the emulator. For physical PPP, check that the adapter, driver and cable carry the control signals as well as data. We tested an OpenWrt One with a Keyspan USA-19HS and a Windows 11 caller on motherboard COM1 at 57,600 bit/s. Other adapters and vintage PCs need their own checks.

## Build and check on Linux

From the checked-out source directory, use a regular account with a C compiler supporting GNU C17, GNU Make, POSIX threads and a POSIX shell.

```sh
make
./tcpser -V
make check
```

The check starts one temporary modem with a RAM-only profile and loopback listeners on 6400 and 25232. Keep both ports free. The client sends Windows modem initialisation strings and checks S95, country, rate and flow-control reports, an invalid command and recovery. Look for `LOCAL SMOKE PASS`. The test does not open a real serial port, dial a destination, install anything or need root. Run `make clean` to remove the executable, probe and object files.

**Do not run `tests/build.sh` or `tests/run.sh` on your computer.** They are init programs for disposable VM images and include a guest power-off command. Read the [optional OpenWrt integration guide](docs/reproduce.md) before using the VM harness. The full integration lab requires separate assets. The local smoke test is independent of those assets.

## Try a local modem

For a virtual IP232 caller, leave a TCP service listening on 127.0.0.1 port 7701 and run the following from the source directory.

```sh
./tcpser -f config/modem.conf -p 127.0.0.1:6400 -v 127.0.0.1:25232 -s 57600 -Z 7701 -n 5550100=BUSY
```

Connect the IP232 client to 127.0.0.1 port 25232. For a physical line replace `-v 127.0.0.1:25232` with `-d /dev/ttyUSB0`, using your actual RS-232 adapter. Close other programs that use the port. A computer-to-computer cable should cross transmit and receive and carry the modem control signals. Check [port ownership](docs/ownership.md) and [line controls](docs/controls.md).

| Caller input | Expected behaviour with the example above |
| --- | --- |
| `AT` | `OK` |
| `ATI0` | KiloBaud KB-56 followed by `OK` |
| `AT+IPR?` | Reports the configured rate of 57600 |
| `ATDT5550100` | `BUSY` |
| `ATDT5550101` | Connects to the local backend if it answers |
| `+++` | With the required silence on each side, returns to command mode during a call |
| `ATO` or `ATH` | Resumes the data stream or hangs up from command mode |

The `-Z` simulator option sends outgoing calls to the chosen loopback port. It does not set the listening addresses. Keep the explicit loopback bindings for local use. Ordinary tcpser operation without `-Z` can reach network destinations. Use only trusted clients.

## What changed from upstream

- Fixed serial flow-control changes that could disturb the selected baud rate. Added Windows-compatible `L0`, S95 result formatting, identification and diagnostic probes.
- Added an isolated simulator destination, busy-number mapping and last-number redial. Improved escape handling and DTR behaviour for binary calls.
- Added an editable identity, two per-line saved profiles, Linux port ownership and `AT$STATUS` diagnostics. See the [r6 and r7 AT reference](docs/AT-reference-r7.md) for exact behaviour, limitations and accepted commands that have no operational effect.
- Added repeatable checks for Windows command sequences, serial ownership, IP232, modem settings and a dial-to-PPP exchange. See the [integration results](results/vm.log) and [repeat-build hashes](results/repeat.txt).

## Configuration and scope

Use [config/modem.conf](config/modem.conf) as the starting point. The development OpenWrt package installs it at `/etc/tcpser/modem.conf`. Use `-f` to select another file. For local testing set `profile_path=` to keep profiles in memory. The example default writes line zero to `/etc/tcpser/profile-0.bin` when settings are saved. Select a writable private location if you want persistent profiles. See [factory settings](docs/configuration.md) and [save, restore and backup](docs/AT-profiles-r7.md).

KiloBaud Internet is a separate ISP project. This repository supplies the emulator. A dial-up Internet service also needs a backend such as a TCP-to-PTY relay and pppd, plus suitable addressing and routing. The emulator retains ownership of the serial device throughout a call.

The tested deployment is OpenWrt on Linux. Higher baud rates are experimental. Automatic baud detection is absent. The [transport review](docs/transport-audit.md) records open work on stalls and short writes. The legacy Solaris and IP232 utility makefiles have not been validated on their original platforms. The Windows 11 tests used Windows as the caller.

## Licence, authors and history

KiloBaud-Modem continues tcpser under the **GNU General Public License, version 2 or later** (`GPL-2.0-or-later`). See the [full GPL version 2 text](COPYING) and [upstream licence statement](docs/upstream-README.md#license). The original notices and commit history are retained.

| Contributor | Work credited by upstream |
| --- | --- |
| Jim Brain | Original tcpser author |
| Anthony Tolle | IP232 support |
| [Gene Buckle (geneb)](https://github.com/geneb/tcpser) | Telnet fixes |
| [Chris Osborn (fozztexx)](https://github.com/FozzTexx/tcpser) | Automatic parity detection and numerous fixes |
| Peter Collingbourne | Original [manual page](man/tcpser.1) for Debian |

Thanks also to everyone in the upstream Git history. The fork starts at [go4retro/tcpser commit fe7feff](https://github.com/go4retro/tcpser/tree/fe7feff4862406b277e009d14c219f5d16cf1222). The [original README](docs/upstream-README.md) and [change history](CHANGES) describe that project. The [development checkpoint](CHECKPOINT.md) records the KiloBaud changes and tests through 30 December 2026. Legacy Windows executables remain in Git history and are excluded from the current source tree.
