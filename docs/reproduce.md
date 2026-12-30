# Optional OpenWrt integration lab for KiloBaud-Modem r7

For a standalone Linux build run `make check` as described in the [quick start](../README.md). The following integration suite requires additional lab assets. **Never run tests/build.sh or tests/run.sh directly on a host.** They are guest init programs that mount filesystems, change guest settings and power off the guest. Each checks PID 1, the expected init path, a marker in the generated initramfs and the kernel rdinit option.

## Repository and provenance

On 29 December 2026 the complete [tcpser repository](https://github.com/go4retro/tcpser) was cloned with `git clone --origin upstream --no-checkout https://github.com/go4retro/tcpser.git KiloBaud-Modem`. The local branch `kilobaud` started at `fe7feff4862406b277e009d14c219f5d16cf1222`. The pinned files were compared byte for byte with the local upstream source archive before editing. The first twelve local commits use the project identity KiloBaud Development. The public fork is [chessd00d/tcpser](https://github.com/chessd00d/tcpser).

The initial plan and GPL text were committed at `6702503`. The three original patches were applied with `git apply --index` and committed separately. Their SHA-256 digests are in the commit messages.

| Commit | Original file under the sibling OpenWrt-ISP directory |
| --- | --- |
| 5c949dc | package/patches/001-fix-serial-flow-control.patch |
| 69fcf54 | package/patches/002-simulator-dial-mode.patch |
| dd474d6 | lab/r4/003-accept-speaker-volume-zero.patch |

Use the checked-out fork directly. Do not apply the three patches again. The upstream licence is GPL-2.0-or-later. Preserve the original attribution, [licence](../COPYING), notices, changed source and build scripts together with the binary. Distribution packaging omits historical upstream executables.

## Offline replay

The harness uses a separate Windows OpenWrt-ISP lab as a sibling directory. This repository alone does not supply the guest images, OpenWrt toolchain, mkvm.py or namespace helper. It needs the prepared lab assets, which are separate from the source ZIP. Local replay used Python 3.12.16, QEMU for Windows, an x86-64 Linux build guest and an ARM Cortex-A53 OpenWrt 25.12.7 guest. See [asset hashes](../results/lab.sha256). Keep the QEMU DLLs and share directory alongside the executables.

For a clean lab, follow OpenWrt-ISP/REPRODUCE.md and lab/inputs.tsv from the existing project. The lab's `lab/replay.py compile` builds the compiler image via build/setup.py and build/mkvm.py. Its `lab/replay.py echo-test` prepares the ARM image with build/arm.py. Include the matching stock socat package in that image. The dedicated IP namespace helper is built by dual-keyspan/build-kbns.py. Retain any verified original assets. Recreating CPIOs with a different file inventory or order may change their hashes. This fork's harness only reads those sibling inputs.

Run the following from the KiloBaud-Modem checkout using PowerShell. Substitute the Python executable if necessary. Use a single run at a time. Leave assertions enabled.

```powershell
$py = 'python'
& $py -B tests/repeat.py
if ($LASTEXITCODE) { throw 'Repeat failed' }
Get-Content results/vm.log | Select-String 'PASS$'
```

For a single pass run tests/vm.py. Use `--build-only` for the cross-build guest or `--run-only` for the ARM guest with matching previously built inputs. Successful runs refresh the local results. Timing, guest PIDs and timestamps vary. Compare APK hashes and the assertions. The raw console logs under build/ include encoded artefacts and are excluded from Git.

- [VM driver](../tests/vm.py) adds the source and tests to temporary RAM images. Both guests use `-nodefaults -nic none`, no disks and no USB passthrough. All communication is guest-local. The build guest uses 1300 MiB and the ARM guest uses 512 MiB.
- [Build script](../tests/build.sh) uses OpenWrt GCC 14.3.0, musl, Cortex-A53, apk-tools 3.0.5 and a fixed build epoch. It builds from the fork Makefile with the SDK compiler and creates an unsigned development package. A full SDK feed build is outside this test. [Compiler and APK log](../results/build.log) · [Input hashes](../results/inputs.sha256).
- [ARM script](../tests/run.sh) permits a local Cortex-A53 package in the disposable ARM guest, never on the live router. Offline package-index warnings are expected. It exercises the installed binary and checks the config stays unchanged after profile writes.
- [IP232 client](../tests/probe.c) checks exact command responses, control signals and binary echo. It then acts as a virtual cable for a second pppd in an isolated network namespace. The dummy PAP rule and test addresses exist only in guest memory. The test checks authentication, IPCP, three ping replies and disappearance of ppp710 on hangup. The mock caller deliberately hangs up. A pppd child can report status 16 after its pseudo-terminal goes away. Verify the preceding LCP termination, interface cleanup and final pass markers.

## Issues found during development

The first S95 replay found inconsistent line framing between the two rate information lines. The implementation now frames each verbose result separately. An intermittent [missed DTR drop](../results/dtr-before.txt) was visible in a later trace. The virtual input decoder now records a falling edge even if DTR is raised again before the next poll. The bridge handles the drop during the serial read and wakes directly on IP232 connect. The physical watcher now compares with its last processed state. Physical results live in the separate ISP evidence repository.

The guest uses IP232 flow-control emulation. It cannot demonstrate physical serial timing, real RTS/CTS gating, Windows driver stability, or the cause of high-speed packet loss. These VM checks use no real PC dialler, cable or external endpoint. The separate r3/r4 ISP kits, firewall and Proxy ARP configuration remain unchanged.

## Phase 2.5 replay checks

[repeat.py](../tests/repeat.py) fails on any failed guest assertion or a mismatch in five compiled outputs or their source manifest. The runner retains the second console transcript. The ownership test exercises devpts exclusion, alias contention, refusal of an occupied line, error unwinding, opt-out and exit. It checks the log for a busy tty. The logger saves errno before formatting because timestamp generation can replace the system error. The TTY status test reads both exclusive and shared descriptors, forbids another open during reporting, and checks the counters. Its virtual writer also injects interruptions, short writes and a hard failure mid-escape. Windows diagnostic probes check data-only replies and the edited identity. See [status](status.md) and [ownership](ownership.md).

The first expanded test link omitted src/ip.c, required by the IP232 receive path. The corrected fixture links that dependency. Real serial results are recorded separately under OpenWrt-ISP/hardware/2026-12-29-r6-dual and OpenWrt-ISP/hardware/2026-12-29-r7-dual. The latter includes a real ATDL redial and both banner messages. The r7 VM checks can be found under WINDOWS DIAGNOSTICS, REDIAL and WINDOWS S95 AND RESULT ORDER. Expected errors include invalid country settings, malformed compound probes, unsupported classes, a rate setter and an empty redial history. The transport audit refers to the old r5 tree. In r6 virtual output counts fully framed octets and retries interruptions and short writes. Physical stall recovery and general queuing remain open.

## Package the verified build

Run `& $py tests/package.py` in a clean Git checkout after the full replay. The script verifies the source manifest, installed executable, test completion and APK digest. It creates `dist/KiloBaud-Modem-v0.1.0-r7.zip` and a separate SHA-256 file. The archive includes the compiler inputs, configuration, GPL text, guest scripts, results and unsigned APK. Retain the sibling lab to repeat the VM tests. After tests/repeat.py, [repeat.txt](../results/repeat.txt) summarises two independent runs of the final build. Repeat runs refresh this comparison. Package creation requires the recorded executable, APK and source manifest to match.

The public release number is `v0.1.0`. The tested executable reports `r7`, and the included OpenWrt package retains its build identifier `1.1.6_beta1-r7` for `aarch64_cortex-a53`. To verify a download on Linux, place the ZIP and its `.sha256` file together and run `sha256sum -c KiloBaud-Modem-v0.1.0-r7.zip.sha256`. To verify the contents after extraction, run `sha256sum -c SHA256SUMS` from inside the extracted `KiloBaud-Modem` directory.
