# Modem identity and factory settings

The editable template is [config/modem.conf](../config/modem.conf). The OpenWrt path is `/etc/tcpser/modem.conf`. Pass `-f /etc/tcpser/modem.conf` to the modem process. The program reads this file once at startup. Restart the process between calls after editing. With `-Z` and no explicit path, the modem automatically loads the installed file if present. With neither an explicit nor an automatically selected file, it uses built-in settings without custom identification text or persistent profiles.

The r6 Linux ownership guard defaults to exclusive=1. Use exclusive=0 only for controlled shared access. diagnostics=1 enables AT$STATUS in command mode. diagnostics=0 rejects that one query. Both switches accept only 0 or 1 and stay outside saved user profiles. The standard identification commands reuse ati4, ati0 and ati3 for manufacturer, model and revision. Edit those entries once to change both sets of answers. See [ownership](ownership.md) and [status](status.md).

The OpenWrt service owns the physical device and fixed 57600 bit/s line speed. Leave the PC at 57600, 8N1 with RTS/CTS. This file controls the command interpreter and factory defaults. It cannot change the serial speed, network destination, credentials or PPP configuration.

## Change the identification

Edit the corresponding lines in the file. For example, to give two different responses for the model and manufacturer, use

```ini
ati0=KiloBaud KB-56
ati4=KiloBaud Internet Systems
```

`ATI` and `ATI0` return the first line's value. `ATI1` through `ATI7` each have their own text. Each is an independent label, including the firmware description and any text repeated in other responses. An empty or omitted value suppresses the information line. Higher indices return `ERROR`. The identity is always taken from the file, including when a saved profile is in use.

## Factory defaults

| Key | Values | Meaning |
| --- | --- | --- |
| country | Two hexadecimal digits, default B4 | r7 only. Selects the simulated +GCI identity. No regulatory or dialling effect. |
| `echo` | 0, 1 | E, command echo off or on |
| `quiet` | 0, 1 | Q, send or suppress result codes. Information requested by ATI and &V remains visible. |
| `verbose` | 0, 1 | V, numeric or text results |
| `w` | 0–2 | W, connection reporting |
| `x` | 0–4 | X, result code level |
| `carrier` | 0, 1 | &C, forced carrier or follow the call |
| `dtr` | 0–3 | &D, DTR behaviour. The supplied value 2 hangs up on DTR drop. |
| `flow` | 0, 3, 4, 5, 6 | &K, flow control. Use 3 for RTS/CTS with PPP. |
| `volume`, `speaker` | 0–3 each | L and M. Stored settings only. No audio is produced. |
| `s0`–`s30`, `s95` | 0–255 | Decimal S-register values. S1 is a live ring counter. Some registers only retain values. |
| `startup` | 0, 1 | Initial profile selector until a saved selector is loaded |
| `profile_path` | Absolute path or empty | Location of the separate, generated [profile store](profiles.md) |

Use `AT&V` to inspect the active settings and the &Y startup selector. `AT&F` recalls the factory defaults established at process startup. Changes made through AT commands do not rewrite the text file. A previously saved profile can override edited factory settings on startup. To adopt the new factory values for slot 0, use `AT&F`, inspect `AT&V`, then issue `AT&W0` and `AT&Y0` only if you intend to replace slot 0 and select it at startup.

The template uses `profile_path=/etc/tcpser/profile-{line}.bin`. Numbering starts at zero, giving `/etc/tcpser/profile-0.bin` on the first line. If a single literal absolute path is used, the first line uses it unchanged and further lines append `.1`, `.2` and so on. Each modem process starts counting at zero. Use distinct paths for separate processes. The parent directory must exist and be writable to save profiles. Leave `profile_path=` empty or omit it for RAM-only operation. Keep both the text configuration and any saved profiles in the router backup.

## File format

Use plain ASCII with LF or CRLF endings. Use one lowercase `key=value` per line. Blank lines and whole lines beginning with `#` are ignored. Leading and trailing spaces and tabs around keys and values are removed. Do not add quotes or inline comments. Values are literal text with no shell expansion. Identity values can contain up to 127 printable characters. The expanded profile path can contain up to 255 characters. Each input line can contain up to 511 bytes before LF, including any CR.

An unreadable file, unknown or repeated key, invalid number, invalid path template or overlong line stops startup. Review the reported file and line, correct the issue and restart while idle. Unspecified numeric settings keep their baseline values.
