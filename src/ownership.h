/* SPDX-License-Identifier: GPL-2.0-or-later
 * KiloBaud-Modem, 2026-12-29. Serial device ownership.
 */
#ifndef KB_OWNERSHIP_H
#define KB_OWNERSHIP_H

/* Once in main before creating worker threads. */
int kb_ownership_signals(void);
int kb_open_tty(const char *path, int exclusive);
int kb_close_tty(int fd);

#endif
