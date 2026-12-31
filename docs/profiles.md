# Saving and restoring modem settings

KiloBaud-Modem, 29 December 2026 · GPL-2.0-or-later

Each line has a factory baseline, live settings and two saved slots. Factory settings come from the external configuration read at service startup. Changes to that file take effect at the next service start. The modem applies the selected saved slot before processing any command-line initialisation string. A slot that has never been saved uses the current factory baseline.

| Command | Effect |
| --- | --- |
| `AT&F`, `AT&F0`, `AT&F1` | Load the single configured factory baseline into the active modem. Both numbers select the same baseline in this version. Saved slots and startup selection survive. |
| `AT&W0`, `AT&W1` | Save the active settings into the specified slot. |
| `AT&Y0`, `AT&Y1` | Select the slot for the next service start or a DTR reset in `&D3` mode. Live settings stay in effect. |
| `ATZ`, `ATZ0`, `ATZ1` | Hang up an active call and reload the requested slot. Bare `ATZ` uses slot 0 even when `&Y1` is selected. |

An omitted numeric argument selects zero. Other slot numbers produce `ERROR` when responses are enabled. A restored profile's echo, quiet and verbose settings also apply to the final command response.

## What is saved

Slots hold echo, response enable, text or numeric results, W and X reporting, carrier control, DTR mode, flow control, speaker settings, S0, S2 through S30 and S95. S1 counts incoming rings and is excluded. Each restore updates the command line endings and physical flow and carrier settings. Profiles cannot change line speed, identification strings, dial targets or network policy. They contain no call data, passwords, serial handles or dial history.

## Storage and recovery

Give each line its own profile path in the external configuration. Its parent directory must exist and be writable by the modem service. An empty path keeps saves in RAM until exit. Back up each persistent file alongside the external configuration. The v0.2.0 template uses `/etc/kilobaud-modem/profile-{line}.bin`. An older file can still point to `/etc/tcpser/`. Check the [active configuration](configuration.md) and use `sysupgrade -l` to verify that the actual files are covered.

Only a changed `&W` or `&Y` writes the generated file. A write uses a private temporary file in the same directory, flushes its contents and atomically replaces the old file. A failed write returns an error and leaves the previous selection and saved settings in memory. An absent file starts with empty slots. Malformed or truncated data triggers a warning at warning log level and falls back to factory defaults in RAM. A later changed save replaces the invalid file. A read error other than a missing file fails line startup. To clear saved profiles, stop the service, move that line's generated file to a backup location and restart.

The 91-byte KBP1 format contains a four-byte signature, one startup selector, a two-bit presence mask in one byte, two 42-byte slots and an accidental-damage check byte. Keep the generated data separate from the editable configuration. Use the AT commands to edit these slots. The check byte does not authenticate the file.

See [profile storage and recovery](AT-profiles-r7.md) for a walkthrough and backup instructions.
