# KiloBaud-Modem

> **AI disclosure** — We used OpenAI Codex to help engineer, test and document the KiloBaud changes to tcpser. [Original authors and licence](#licence-authors-and-history)

KiloBaud-Modem lets a retro computer dial a TCP service through a Hayes-style modem on Linux or OpenWrt. Use an RS-232 null-modem cable with a supported serial adapter, or an IP232 client for a virtual connection. No telephone line is required.

Jim Brain's [tcpser](https://github.com/go4retro/tcpser) provided the original serial-to-TCP emulator. This fork adds Windows dialler compatibility, fixes serial flow control, and supports a local simulated ISP, editable modem identity and two saved profiles per line. The executable is `kilobaud-modem`. Existing commands can use the `tcpser` symlink.

[AT command chart](docs/AT-chart-r7.md) · [Full command reference](docs/AT-reference-r7.md) · [Settings](docs/configuration.md) · [Build options](BUILDING.md) · [OpenWrt installation](packaging/openwrt/README.md)

## Build on Ubuntu

For a native build on Ubuntu 24.04 LTS, open a terminal and run the following as an ordinary user with sudo access.

```sh
sudo apt update
sudo apt install --no-install-recommends build-essential git ca-certificates
git clone --branch kilobaud https://github.com/chessd00d/tcpser.git
cd tcpser
make help
make -j"$(nproc)"
./kilobaud-modem -V
```

If you already have the source, skip the clone and change to the folder containing `Makefile`. Plain `make` also works. Both `./kilobaud-modem -V` and `./tcpser -V` should begin with

```text
KiloBaud-Modem v0.2.0
Based on tcpser 1.1.6_beta by Jim Brain and contributors
```

Run directly from that folder or use `sudo make install` to install under `/usr/local/bin`. The [build guide](BUILDING.md) covers Clang, optimisation, debugging, cross-compiling, staged installation and uninstalling.

## Build for an OpenWrt One

Use an **x86-64 Ubuntu PC** to build the APK. The router only needs the finished package, its runtime dependencies and the driver for your serial adapter. If you already have a matching APK, [skip to installation](packaging/openwrt/README.md#installation).

Start in the cloned source directory above. Install the two extra utilities, then download and verify the OpenWrt 25.12.7 mediatek/filogic SDK. Run the build as your regular user.

```sh
sudo apt install --no-install-recommends curl zstd
(
  set -eu
  sdkdir=$(mktemp -d "$HOME/openwrt-sdk.XXXXXX")
  archive=openwrt-sdk-25.12.7-mediatek-filogic_gcc-14.3.0_musl.Linux-x86_64.tar.zst
  curl -fL --retry 3 -o "$sdkdir/$archive" \
    "https://downloads.openwrt.org/releases/25.12.7/targets/mediatek/filogic/$archive"
  (cd "$sdkdir" && printf '%s  %s\n' de190954b4beff475f1b1a4dcd076ad55612a66ab3db4e01abada876ef8348bb "$archive" | sha256sum -c -)
  tar --zstd -xf "$sdkdir/$archive" -C "$sdkdir"
  printf 'SDK directory is %s\n' "$sdkdir/${archive%.tar.zst}"
  make openwrt SDK="$sdkdir/${archive%.tar.zst}"
  (cd dist && sha256sum -c kilobaud-modem-0.2.0-r2-aarch64_cortex-a53.apk.sha256)
)
```

The result is `dist/kilobaud-modem-0.2.0-r2-aarch64_cortex-a53.apk`. Keep the SDK directory for future builds. [Other architectures and package requirements](packaging/openwrt/README.md)

**Existing KiloBaud Internet users should keep r7.** The ISP package currently requires `tcpser=1.1.6_beta1-r7`. This standalone APK conflicts with it. The compatibility symlink preserves the command name only.

## Try a local modem

Start a local TCP service, such as a BBS, on port 7701. Run this command from the source directory with a virtual IP232 caller.

```sh
./kilobaud-modem -f config/modem.conf -p 127.0.0.1:6400 -v 127.0.0.1:25232 -s 57600 -Z 7701 -n 5550100=BUSY
```

Connect the IP232 client to `127.0.0.1:25232`. For a physical line replace `-v 127.0.0.1:25232` with `-d /dev/ttyUSB0`, using the correct port. Set both ends to **57,600 bit/s, 8N1, RTS/CTS**. Use a full-handshake cable for carrier detection and DTR hangup. The emulator has no automatic baud detection.

| Input | Expected response |
| --- | --- |
| `AT` | `OK` |
| `ATI` | `KiloBaud KB-56` with factory settings |
| `ATDT5550100` | `BUSY` |
| `ATDT5550101` | `CONNECT 57600` if the local service accepts |
| `+++` | Command mode after the required silence on each side |
| `ATO` or `ATH` | Resume or hang up from command mode |

`-Z` routes outgoing calls to the local backend. Keep the explicit loopback bindings. Without `-Z`, ordinary tcpser dial strings can select network destinations. Use trusted clients.

For local use set `profile_path=` in a private copy of [modem.conf](config/modem.conf) for RAM-only settings, or choose a writable private profile path. See [saving and restoring profiles](docs/AT-profiles-r7.md). For dial-up Internet, a separate PPP backend handles authentication, IP addressing and routing. This modem alone provides no Internet service.

## Licence, authors and history

KiloBaud-Modem continues tcpser under the **GNU General Public License version 2 or later** (`GPL-2.0-or-later`). See [COPYING](COPYING) and the [upstream licence statement](https://github.com/go4retro/tcpser/blob/fe7feff4862406b277e009d14c219f5d16cf1222/README.md#license).

Jim Brain wrote tcpser. Anthony Tolle added IP232 support. Gene Buckle contributed Telnet fixes and Chris Osborn contributed automatic parity detection and other fixes. Peter Collingbourne wrote the original Debian [manual page](man/kilobaud-modem.1). Thanks to all contributors in the [upstream history](https://github.com/go4retro/tcpser/tree/fe7feff4862406b277e009d14c219f5d16cf1222).
