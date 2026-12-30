# Saving and restoring modem profiles in r6 and r7

**Use `AT&V` to inspect the line. Use `AT&W1` to save the current settings in slot 1. Use `AT&Y1` if you also want the modem to start with that slot.** A dialler that sends `ATZ` will still load slot 0. A dialler that sends `AT&F` will load the factory settings.

This chapter covers the r6 implementation and the same profile commands in r7. The r6 hardware observations were repeated on r7 with the same results. The original OpenWrt r3 service has a separate configuration.

## Before typing anything

Disconnect PPP first. Use the terminal on the PC end of the cable at 57600 bit/s, 8 data bits, no parity, one stop bit and RTS/CTS for the standard KiloBaud setup. Send one command per line and press Enter. Leave the OpenWrt serial port under the modem's sole control. Opening that port a second time can change carrier.

Each modem line has one set of **live settings**, a **factory baseline**, **two saved slots** and a **startup selector**. A slot holds a snapshot. Changing a live setting leaves the snapshot alone. A slot which has never been saved uses the current factory baseline when recalled.

## Command reference

The table uses the usual Hayes-style purpose of each command. Individual modem dialects differ, especially in their choice of default slot and what they display. In KiloBaud an omitted number means zero.

| Command | Usual purpose | KiloBaud behaviour | Can write the profile file? |
| --- | --- | --- | --- |
| `AT&W`, `AT&W0`, `AT&W1` | Write a user profile | Copy live settings into slot 0 or 1 immediately. Leave the startup selector and other slot alone. | **Yes**, when the slot is new or changed |
| `AT&Y`, `AT&Y0`, `AT&Y1` | Choose the power-on profile | Select slot 0 or 1 for the next modem process start or a falling DTR reset under `&D3`. Live settings stay in effect. Selecting an empty slot is valid. | **Yes**, when the selection changes |
| `ATZ`, `ATZ0`, `ATZ1` | Reset and recall a user profile | Hang up an active simulated call, then load the requested slot into live settings. Bare `ATZ` always loads slot 0, including after `AT&Y1`. The selector stays unchanged. | No |
| `AT&F`, `AT&F0`, `AT&F1` | Recall factory defaults | Both numbers load the same factory baseline captured at process start. This command leaves the saved slots and selector intact. It does not initiate a hangup or reread the file. | No |
| `AT&V`, `AT&V0` | View configuration | Print the active settings, startup selector and register values. The display contains no separate listing of the two saved snapshots. | No |

### Replies and errors

With `Q0 V1`, a successful command ends in `OK`. Invalid slot numbers such as `AT&W2`, `AT&Y2`, `ATZ2` and `AT&F2` return `ERROR`. So does `AT&V1`. Numeric mode `V0` uses `0` for success and `4` for error. Quiet mode `Q1` suppresses the final result, though requested information such as the `AT&V` listing still appears.

The restored settings govern the final reply to `ATZ` or `AT&F`. A successful reset can therefore appear silent or change the line endings. If the command terminator is still Enter, `ATQ0V1` restores text results in the live settings. Changes to S3 can change the character required to end a command.

An inaccessible save directory, full filesystem or failed replacement can cause `ERROR` on a changed save. The previous saved record and selector remain in memory. A failed restore can also report an error if flow control or carrier cannot be applied. A hangup or some live changes may already have occurred. Inspect the line before retrying.

## What a slot contains

| Stored | Details |
| --- | --- |
| Command and result behaviour | Echo E, response enable Q, text or numeric results V, connection reporting W and progress level X. The record stores response enable as a single bit of information. |
| Serial signalling | Carrier control &C, DTR action &D and flow control &K. Restoring a slot reapplies flow and carrier settings. |
| Speaker settings | Volume L and mode M. The modem accepts these settings silently. |
| Registers | S0, S2 through S30 and S95. This includes the command and reply line endings. Some stored register values have no simulated physical effect. |

S1 is the live ring count. Recalling a slot leaves S1 alone, although hanging up can clear it. The startup selector is shared by the two slots. It is stored once in the same file.

Profiles exclude identification strings, country code, diagnostics and exclusive-access settings, serial device, speed, phone book, last dialled number, command history, call state, byte counters, PPP settings, credentials and network configuration. For the identity and other factory keys see [modem configuration](configuration.md).

### Reading the active profile

This excerpt comes from the [r6 restart log](../../OpenWrt-ISP/hardware/2026-12-29-r6-dual/banner4/output) after `ATZ1`. The intermediate register rows are omitted here.

```text
ACTIVE PROFILE
E0 L0 M3 Q0 V1 W0 X3
&C1 &D1 &K3 &Y0
S00:000 S01:000 S02:043 S03:013
...
S28:000 S29:000 S30:000 S95:047
OK
```

The line is using the settings just recalled from slot 1, with S95 set to 47. **`&Y0` tells you which slot will load next time.** It cannot tell you which slot was last recalled or whether the live values have since changed. Use `ATS95?` to read just S95. To compare both saved slots, record any unsaved live values first, then use `ATZ0` and `AT&V`, followed by `ATZ1` and `AT&V`, on an idle line. Each reset replaces the live values. The display alone cannot distinguish an empty slot from a saved copy of the factory settings.

## Where the settings live

The supplied [factory file](../config/modem.conf) is plain ASCII. The intended installed path is `/etc/tcpser/modem.conf`. An explicit `-f` selects a file. In simulator mode with `-Z` and no `-f`, the modem looks for the installed file. Without a selected file it uses built-in defaults and keeps profiles in memory.

```ini
profile_path=/etc/tcpser/profile-{line}.bin
startup=0
```

The program numbers lines from zero in process configuration order. The first line gets `/etc/tcpser/profile-0.bin`, the second gets `/etc/tcpser/profile-1.bin`. Each file holds **both** slots for that line. A single process serving one adapter on `/dev/ttyUSB1` still starts at line zero. Separate single-line processes need distinct paths.

Use an absolute path, with at most one `{line}` placeholder. Without a placeholder, line zero uses the exact path and later lines append `.1`, `.2` and so on. The expanded name must fit in 255 bytes. Choose a dedicated file, separate from the factory configuration, with an existing writable parent directory.

At startup the modem reads the factory settings, loads the line's profile file if present, then applies the selected slot. A valid file supplies its saved selector, overriding `startup=`. A command-line initialisation string supplied with `-i` runs afterwards. A PC dialler may then send further commands. Changing a factory value takes effect on the next process start and a saved slot can still override that value. Use `AT&F` after restart to see the updated factory baseline.

| Storage choice | Restart of the modem process | Reboot or power cycle |
| --- | --- | --- |
| Empty `profile_path=` or omitted key | Both slots and any changed selector disappear on exit | Starts fresh |
| Overnight trial using `/tmp/profile-{line}.bin` | The first line can reload `/tmp/profile-0.bin` if the same temporary filesystem and file still exist | OpenWrt clears this RAM-backed storage |
| Installed template using `/etc/tcpser/profile-{line}.bin` | Reloads the saved record | Normally survives a reboot on writable persistent storage. Firmware replacement and factory reset require separate planning. |

In the [recorded r6 trial](../../OpenWrt-ISP/hardware/2026-12-29-r6-dual/README.md), the modem recovered S95 values 3 and 47 from slots 0 and 1 after a process restart. The temporary file was 91 bytes with mode 0600. The trial used a private temporary mount that disappeared at teardown. This establishes restart behaviour only.

### When writes happen

Only a changed `&W` or `&Y` writes the generated record. The first save into an empty slot counts as a change even if all values match factory defaults. Repeating the same save or selector is a no-op. The comparison uses the in-memory record. If someone deletes the file while the modem runs, repeating an identical save may still leave it missing.

Each changed command acts immediately. `AT&W1&Y1` can cause two replacements and the first may succeed even if the second fails. Prefer separate commands when checking results. The modem writes a private temporary file in the same directory, synchronises the file, closes it and renames it over the previous record. The directory itself is not synchronised. Keep an independent backup for power loss and upgrades.

## Safe practice on a disposable line

Use an idle test instance with an empty `profile_path=`, `startup=0`, `s95=0`, normal text results and initially empty slots. These commands change live state. **The two marked saves below change RAM only in this example. On a configured persistent line they can replace stored settings immediately.**

| Enter in order | Expected effect |
| --- | --- |
| `AT&F` then `ATS95?` | Factory value `000` |
| `ATS95=47` | Change the live register |
| `AT&W1` | **Write slot 1** |
| `AT&Y1` | **Write startup selection 1** |
| `ATZ` then `ATS95?` | Empty slot 0 gives `000` |
| `ATZ1` then `ATS95?` | Saved slot 1 gives `047` |
| `AT&F` then `AT&V` | Factory register values with `&Y1` still selected |

Exit the disposable instance to discard its RAM-only slots. To return a normal idle line to the selected saved settings, read `&Y` in `AT&V` and use the matching `ATZ0` or `ATZ1`.

## Backup, reset and recovery on OpenWrt

1. **Identify the running version and paths.** The original [r3 launcher](../../OpenWrt-ISP/KiloBaud-Persistent/files/run) reads UCI settings from `/etc/config/tcpser`, including device and speed. Its installation pins the older binary. The r6/r7 profile mechanism belongs to the newer modem. Restarting the installed r3 service after a temporary test can bring back r3. UCI section `line1` and profile index zero are separate naming conventions.
2. **Back up before changing files.** Disconnect the caller and stop the process that owns the line. Copy the actual factory file and every generated profile file to a private off-device location. Include temporary files you want to retain before their mount disappears. Record the modem version, line order, launcher arguments and paths. Preserve the matching software package separately.
3. **Check firmware backup coverage.** The r3 [keep list](../../OpenWrt-ISP/KiloBaud-Persistent/files/keep) includes `/etc/tcpser/`. Inspect `sysupgrade -l` and the resulting backup archive for each actual file. Custom paths need their own coverage. Keep a separate copy of anything under `/tmp`. A configuration backup alone cannot ensure the same modem binary will run after an upgrade.
4. **Choose the reset you want.** For a temporary reset use `AT&F`. To clear both slots and the saved selector, stop the owner and move that line's binary file to a backup location outside its configured path. Restart the same modem with the same factory file. The factory `startup=` setting applies again. Other lines keep their own files.
5. **Restore with the owner stopped.** Put the matching factory file and each saved binary back at their original paths. Restore the correct service owner and private permissions, normally mode 0600 for generated files. Start the intended modem version. Check `AT&V`, the startup selector and a known register before letting a dialler initialise it.

A missing profile file gives empty slots. Invalid length, signature, fields or check byte cause a warning and a fallback to factory settings in memory. Preserve the suspect file before any changed save replaces it. A read failure such as permission denied can prevent startup. Treat the 91-byte `KBP1` file as generated data. Edit the factory text file or use the AT commands to change settings.

Implementation references are [profile storage](../src/profiles.c), [configuration and display](../src/settings.c), [command dispatch](../src/modem_core.c), [file selection](../src/init.c), [startup order](../src/bridge.c) and [DTR handling](../src/controls.c).
