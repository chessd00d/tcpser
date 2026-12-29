// SPDX-License-Identifier: GPL-2.0-or-later
// KiloBaud-Modem, 2026-12-29
#ifndef KB_STATUS_H
#define KB_STATUS_H

#include "modem_core.h"

/* Emit only the information lines. The parser owns the final result. */
int kb_status(modem_config *cfg);

#endif
