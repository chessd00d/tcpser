// SPDX-License-Identifier: GPL-2.0-or-later
// KiloBaud-Modem, 2026-12-29
#ifndef KB_SETTINGS_H
#define KB_SETTINGS_H

#include "modem_core.h"

/* Load once per line before starting its bridge. The caller owns the final
 * result code for both information and configuration display commands. */
int kb_load_settings(modem_config *cfg, const char *path, int line);
const char *kb_country(modem_config *cfg);
int kb_info(modem_config *cfg, int num);
void kb_view(modem_config *cfg);

#endif
