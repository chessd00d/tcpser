# Building KiloBaud-Modem

The [README](README.md) gives a complete Ubuntu quick start, including the OpenWrt One SDK download. Run `make help` in the source directory for the available targets. Use a regular account on a Linux filesystem that supports executables and symbolic links.

## Ubuntu prerequisites

The following installs the packages for both native and OpenWrt builds on Ubuntu 24.04 LTS amd64.

```sh
sudo apt update
sudo apt install --no-install-recommends build-essential git ca-certificates curl zstd
```

| Task | What you need |
| --- | --- |
| Compile the native program from local source | `build-essential` supplies GCC, GNU Make and development headers. For a smaller C toolchain, the relevant packages are `gcc libc6-dev make`. |
| Fetch the source from GitHub | `git ca-certificates` |
| Download and extract the OpenWrt SDK | `curl ca-certificates zstd` and the standard `tar` utility |
| Build the APK | GNU Make and the matching OpenWrt SDK on x86-64 Linux. The SDK provides the target compiler, libraries, fakeroot and APK tools. |
| Select Clang | Optionally install `clang` with apt, then use `CC=clang`. |

The recipes use standard Ubuntu tools including Bash, POSIX sh, GNU coreutils, findutils, diffutils, awk, grep, sed and util-linux. On Ubuntu Base run apt as root if sudo is absent. Return to a regular account for the build. Keep `/tmp` writable and the loopback interface up for SDK fakeroot. An ordinary Ubuntu installation already does this.

## Native Linux

```sh
make help
make
./kilobaud-modem -V
readlink tcpser
```

`make`, `make build`, `make all`, `make kilobaud-modem` and `make tcpser` build the same executable and the relative link `tcpser -> kilobaud-modem`. Use a clean source directory because `./tcpser` is a build output. The compiler must support GNU C17 and POSIX threads. No serial adapter, router or PPP server is needed for compilation.

| Option | Meaning |
| --- | --- |
| `-j4` | Run up to four build jobs in parallel. |
| `CC=gcc` or `CC=clang` | Select the compiler driver. An explicit or exported `CC` takes priority over `CROSS_COMPILE`. |
| `OPT=0`, `1`, `2`, `3` or `s` | Set optimisation. The default is `2`. Use `s` for a smaller binary. |
| `DEBUG=1` | Add debug symbols and default to `OPT=0`. |
| `CROSS_COMPILE=prefix-` | Select `prefix-gcc`. Include the final hyphen. Install a matching toolchain first. |
| `CFLAGS`, `CPPFLAGS` | Replace the default `-O… -Wall` or supply preprocessor options. GNU C17 and pthread flags remain enabled. |
| `LDFLAGS`, `LDLIBS` | Supply linker flags and libraries. Libraries follow the objects. |

Examples from the source directory

```sh
make -j4 build CC=clang DEBUG=1
make build CC=gcc OPT=s
make build CROSS_COMPILE=aarch64-linux-gnu-
```

Repeat your options when running `make install` or Make may rebuild with defaults. For a manual cross build that reports unresolved `__atomic_load_8` or `__atomic_fetch_add_8`, install the target GCC atomic runtime and add `LDLIBS=-latomic`. For an OpenWrt APK use the SDK target below.

## Installation

`sudo make install` installs the binary and link under `/usr/local/bin` and creates a missing `/etc/kilobaud-modem/modem.conf`. It does not start the modem. It replaces an existing regular file named `kilobaud-modem` but refuses a symlink at that path or an unrelated installed `tcpser`. It preserves existing settings. Use a different `PREFIX` if necessary.

To inspect a staged installation without touching system files, run

```sh
stage=$(mktemp -d)
make install PREFIX=/usr DESTDIR="$stage"
"$stage/usr/bin/tcpser" -V
make uninstall PREFIX=/usr DESTDIR="$stage"
```

`PREFIX` controls the executable prefix, `SYSCONFDIR` controls the configuration prefix and `DESTDIR` prepends a staging root to both. These variables leave runtime lookup unchanged. Pass `-f /path/to/modem.conf` for a custom location. See [configuration](docs/configuration.md) and [profile storage](docs/AT-profiles-r7.md).

`sudo make uninstall` with the original path options removes the installed executable and matching compatibility link. Settings and saved profiles remain. `make clean` removes local build outputs and leaves APKs in `dist/`.

## OpenWrt

Choose the matching [OpenWrt target and SDK download](README.md#building-for-openwrt). Use a directory without spaces. Once the archive has been verified and extracted, the build needs no network access.

```sh
make openwrt SDK=/absolute/path/to/extracted-sdk
```

Outputs are `dist/kilobaud-modem-0.2.0-r2-<architecture>.apk` and a matching `.apk.sha256`. The build uses fresh objects each time and replaces previous output for the same target. Keep a record of the source revision, SDK checksum, host tools and `SOURCE_DATE_EPOCH` when comparing builds. The wrapper defaults to `1797811200`. No OpenWrt firmware image is built or flashed.
