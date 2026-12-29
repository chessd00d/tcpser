# Reproduce the KiloBaud-Modem r5 candidate

## Repository and provenance

On 29 December 2026 the complete [tcpser repository](https://github.com/go4retro/tcpser) was cloned with `git clone --origin upstream --no-checkout https://github.com/go4retro/tcpser.git KiloBaud-Modem`. The local branch `kilobaud` started at `fe7feff4862406b277e009d14c219f5d16cf1222`. The pinned files were compared byte for byte with the local upstream source archive before editing. The upstream push URL is disabled in this copy. No external fork, push or release was made. The local commit identity is KiloBaud Development with an invalid placeholder address.

The initial plan and GPL text were committed at `6702503`. The three original patches were applied with `git apply --index` and committed separately. Their SHA-256 digests are in the commit messages.

| Commit | Original file under the sibling OpenWrt-ISP directory |
| --- | --- |
| 5c949dc | package/patches/001-fix-serial-flow-control.patch |
| 69fcf54 | package/patches/002-simulator-dial-mode.patch |
| dd474d6 | lab/r4/003-accept-speaker-volume-zero.patch |

Use the checked-out fork directly. Do not apply the three patches again. The upstream licence is GPL-2.0-or-later. Preserve the original attribution, [licence](../COPYING), notices, changed source and build scripts together with the binary. Distribution packaging omits historical upstream executables.

## Offline replay

The harness uses the existing Windows OpenWrt-ISP lab as a sibling directory. It needs the prepared lab assets, which are separate from the source ZIP. Local replay used Python 3.12.16, QEMU for Windows, an x86-64 Linux build guest and an ARM Cortex-A53 OpenWrt 25.12.7 guest. See [asset hashes](../results/lab.sha256). Keep the QEMU DLLs and share directory alongside the executables.

For a clean lab, follow OpenWrt-ISP/REPRODUCE.md and lab/inputs.tsv from the existing project. The lab's `lab/replay.py compile` builds the compiler image via build/setup.py and build/mkvm.py. Its `lab/replay.py echo-test` prepares the ARM image with build/arm.py. Include the matching stock socat package in that image. The dedicated IP namespace helper is built by dual-keyspan/build-kbns.py. Retain any verified original assets. Recreating CPIOs with a different file inventory or order may change their hashes. This fork's harness only reads those sibling inputs.

Run the following from the KiloBaud-Modem checkout using PowerShell. Substitute the Python executable if necessary. Use a single run at a time. Leave assertions enabled.

```powershell
$py = "$env:USERPROFILE\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe"
& $py tests/vm.py
if ($LASTEXITCODE) { throw 'VM run failed' }
$first = (Get-FileHash build/tcpser.apk).Hash
& $py tests/vm.py
if ($LASTEXITCODE -or $first -ne (Get-FileHash build/tcpser.apk).Hash) { throw 'Repeat failed' }
Get-Content results/vm.log | Select-String 'PASS$'
```

Use `--build-only` for the cross-build guest or `--run-only` for the ARM guest with matching previously built inputs. Successful runs refresh the local results. Timing, guest PIDs and timestamps vary. Compare APK hashes and the assertions. The raw console logs under build/ include encoded artefacts and are excluded from Git.

- [VM driver](../tests/vm.py) adds the source and tests to temporary RAM images. Both guests use `-nodefaults -nic none`, no disks and no USB passthrough. All communication is guest-local. The build guest uses 1300 MiB and the ARM guest uses 512 MiB.
- [Build script](../tests/build.sh) uses OpenWrt GCC 14.3.0, musl, Cortex-A53, apk-tools 3.0.5 and a fixed build epoch. It builds from the fork Makefile with the SDK compiler and creates an unsigned development package. A full SDK feed build is outside this test. [Compiler and APK log](../results/build.log) · [Input hashes](../results/inputs.sha256).
- [ARM script](../tests/run.sh) permits a local Cortex-A53 package in the disposable ARM guest, never on the live router. Offline package-index warnings are expected. It exercises the installed binary and checks the config stays unchanged after profile writes.
- [IP232 client](../tests/probe.c) checks exact command responses, control signals and binary echo. It then acts as a virtual cable for a second pppd in an isolated network namespace. The dummy PAP rule and test addresses exist only in guest memory. The test checks authentication, IPCP, three ping replies and disappearance of ppp710 on hangup. The mock caller deliberately hangs up. A pppd child can report status 16 after its pseudo-terminal goes away. Verify the preceding LCP termination, interface cleanup and final pass markers.

## Issues found during development

The first S95 replay found inconsistent line framing between the two rate information lines. The implementation now frames each verbose result separately. An intermittent [missed DTR drop](../results/dtr-before.txt) was visible in a later trace. The virtual input decoder now records a falling edge even if DTR is raised again before the next poll. The bridge handles the drop during the serial read and wakes directly on IP232 connect. The physical watcher now compares with its last processed state. The physical path has not been exercised.

The guest uses IP232 flow-control emulation. It cannot demonstrate physical serial timing, real RTS/CTS gating, Windows driver stability, or the cause of high-speed packet loss. No live One, serial cable, external network or real Windows dialler was used. The separate r3/r4 ISP kits, firewall and Proxy ARP configuration remain unchanged.

## Package the verified build

Run `& $py tests/package.py` after the full replay. The script verifies the source manifest, installed executable, test completion and APK digest. It creates `dist/KiloBaud-Modem-r5-vm.zip` and a separate SHA-256 file. The archive includes the compiler inputs, configuration, GPL text, guest scripts, results and unsigned APK. Retain the sibling lab to repeat the VM tests. The archive is a development snapshot, without live deployment instructions. On the original checkout, [repeat.txt](../results/repeat.txt) summarises two independent runs of the final build. Replaying the VM refreshes the current logs while preserving this historical comparison.
