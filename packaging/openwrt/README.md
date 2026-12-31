# OpenWrt packages

For the OpenWrt One, follow the [complete Ubuntu build example](../../README.md#build-for-an-openwrt-one). This is a standalone modem. It starts no services and makes no changes to PPP, networking or firewall settings.

## Select an SDK or APK

On the OpenWrt device, check the release, package architecture and existing installation.

```sh
cat /etc/openwrt_release
cat /etc/apk/arch
apk info -e tcpser
apk info -e kilobaud-internet
```

**If KiloBaud Internet requires `tcpser=1.1.6_beta1-r7`, keep that package.** It owns the path needed by the compatibility link. Never force an overwrite. The link cannot satisfy the ISP package dependency.

For OpenWrt **25.12.7**, use the exact architecture printed by the device. The example SDK targets below select the compiler and ABI. Never edit the architecture list to make a package install.

| APK architecture | Example SDK target |
| --- | --- |
| `aarch64_cortex-a53` | `mediatek/filogic` (OpenWrt One) |
| `aarch64_generic` | `armsr/armv8` |
| `aarch64_cortex-a72` | `bcm27xx/bcm2711` |
| `aarch64_cortex-a76` | `bcm27xx/bcm2712` |
| `arm_cortex-a7_neon-vfpv4` | `ipq40xx/generic` |
| `x86_64` | `x86/64` |
| `mips_24kc` | `ath79/generic` |
| `mipsel_24kc` | `ramips/mt7621` |

Choose the Linux x86-64 SDK from the [OpenWrt target directory](https://downloads.openwrt.org/releases/25.12.7/targets/) for your board. Compare the archive with the [recorded SDK checksums](sdk-25.12.7.sha256) or a verified OpenWrt release manifest. Extract the archive using `tar --zstd -xf` on a Linux filesystem. The [build guide](../../BUILDING.md#openwrt) covers reuse of an extracted SDK. A matching architecture alone cannot guarantee board or USB compatibility.

## Installation

The APK declares `libc` and `libgcc1`. It also requires `libatomic1` on the two MIPS targets above. APK resolves missing runtime libraries from the matching configured feeds. A physical USB serial port needs the driver for its chipset, such as `kmod-usb-serial-keyspan` for the Keyspan USA-19HS. A virtual IP232 connection needs no USB driver. No compiler or SDK belongs on the router for this procedure.

Use a clean standalone system. Back up settings and profiles first. Transfer the matching APK and its adjacent checksum file from `dist/` to `/tmp` on the device. For a locally built OpenWrt One package, run

```sh
cd /tmp
file=kilobaud-modem-0.2.0-r2-aarch64_cortex-a53.apk
sha256sum -c "$file.sha256" && apk --simulate add --allow-untrusted "./$file"
```

Local builds are unsigned. Only use the per-command trust exception for an APK you built or independently verified. Check the checksum and simulated transaction before continuing. Stop if another package would be removed or a file conflict reported.

```sh
apk add --allow-untrusted "./$file"
kilobaud-modem -V
readlink /usr/bin/tcpser
```

Expect `kilobaud-modem` as the link target. See [running the modem](../../README.md#try-a-local-modem). To remove a standalone installation, stop the modem, back up its files and inspect `apk --simulate del kilobaud-modem` before running `apk del kilobaud-modem`.

## Migrating settings

Stop the modem while idle. Back up the configuration, every profile file and the old package off-device. Note the line order and any custom `-f` or `profile_path`. The new APK supplies `/etc/kilobaud-modem/modem.conf`. This takes precedence in simulator mode over `/etc/tcpser/modem.conf`. The program never moves files automatically.

To retain the old layout, restore the original files and specify `-f /etc/tcpser/modem.conf`. To adopt the new layout, merge your settings into the new file. For the previous default path, copy each `profile-<line>.bin` to `/etc/kilobaud-modem/` preserving line numbers, ownership and mode 0600. Set `profile_path=/etc/kilobaud-modem/profile-{line}.bin`. Leave custom paths alone unless deliberately moving them. Check `ATI` and `AT&V` on an idle line and confirm both slots after restarting. Include the actual files in your firmware backup. See [saved profiles](../../docs/AT-profiles-r7.md).
