# Serial port ownership on Linux

KiloBaud-Modem, 29 December 2026. GPL-2.0-or-later.

Keep `exclusive=1` in [modem.conf](../config/modem.conf) at
`/etc/tcpser/modem.conf`. It defaults to 1 even if omitted. Restart the
modem between calls to apply changes. This switch applies to local serial
devices. IP232 uses its own connection handling. Other operating systems
retain their original serial open and close behaviour.

If the modem reports a busy tty, stop the other process that owns the
line and retry. A second open can disturb DTR on real adapters, even
if the other program never writes a byte. Avoid probing an active
line with tools that open it. Use `/proc/<pid>/fd` to inspect the file
descriptors without opening the port. A leftover empty lock file is
normal. **Do not delete the file to unlock the port.** Deleting a locked
inode would let another process create an independent lock.

Setting `exclusive=0` skips the cooperative lock, existing-user checks
and Linux exclusive ioctl. This is an explicit compatibility option.
The kernel may still refuse the open. Shared use can change another
application's serial settings, discard its data or drop its call.

## How the claim works

1. Resolve the tty's device number with `stat` and take a nonblocking
   `flock` on `/var/lock/kilobaud-tty-<major>-<minor>` before opening
   the port. Symlinks to the same device use the same lock. The directory
   must exist and be writable by the service. Lock files are created with
   mode 0600. The service checks file type, owner and link count. A lock
   failure aborts setup.
2. Check visible process descriptors in `/proc` for the same character
   device. Refuse a visible existing user even if that program doesn't
   cooperate. This includes an earlier open by the same process.
3. Open the tty, verify its device number again and check any prior
   exclusive state where supported. Set `TIOCEXCL` and repeat the process
   scan, excluding only this new descriptor. Stop on contention or if
   `TIOCEXCL` fails. Only then configure termios and flush pending input.
4. Use `ser_close_conn(fd)` for explicit serial release. Setup failures
   unwind the claim. The modem registers an exit hook for outstanding
   claims. Before starting workers, it blocks SIGTERM and SIGINT and
   starts a thread using `sigwait`. That thread calls `exit(128 + signal)`
   in ordinary thread context. Expect exit code 143 for SIGTERM and 130
   for SIGINT. Release clears exclusivity with `TIOCNXCL`, closes the tty and
   closes the lock descriptor last.

The lock protects cooperating processes that share a lock directory.
The process scan is best effort. Permissions, PID namespaces, a missing
procfs or a race with another opener can limit detection. A privileged
process with CAP_SYS_ADMIN can bypass the kernel's open restriction.
Use a dedicated line. The kernel releases the advisory lock on the last
descriptor close, including after a crash. SIGKILL skips exit hooks.
If a tty survives an abrupt exit, for example a PTY with a live master,
its exclusive state can persist until the tty is torn down. Check the
remaining users before restarting. This feature does not implement
device discovery, reconnect or hotplug.

## Reproduce in the disconnected Linux guest

See [offline replay](reproduce.md) for the full build and test procedure.
The focused [test](../tests/ownership.c) links the actual serial and
ownership code. Its linker wrapper injects a single failure in
`tcsetattr` after acquiring the tty. The production binary has no wrapper.
The equivalent test build from the project root in the build guest uses
the compiler and flags from [build.sh](../tests/build.sh).

```sh
"$cc" $flags -Isrc -pie -Wl,--wrap=tcsetattr -o ownership \
  tests/ownership.c src/ownership.c src/serial.c src/debug.c -lpthread
```

Run the resulting test in the ARM guest with procfs and devpts mounted
and writable `/tmp` and `/var/lock`. It creates its own PTY master, slave
and temporary alias. It requires no USB devices or network. Check each
of the following before accepting the final `OWNERSHIP PASS` marker.

- A held lock alone blocks a contender. A second open by alias fails
  with EBUSY and leaves the original port at 57600. Explicit close allows
  reuse.
- A raw slave descriptor blocks normal setup through the process scan.
  With the compatibility option, the test opens the same slave and
  verifies that kernel exclusivity remains off.
- A forced setup error returns EIO and releases the lock and exclusive
  state so another open succeeds.
- A separate owner process wins the claim. A competing process receives
  EBUSY. After normal exit, SIGTERM and SIGINT the test reclaims the
  same slave with its master still open.

The PTY verifies ownership and error handling. Physical DTR behaviour
and USB adapter timing require separate hardware tests.
