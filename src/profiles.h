/* SPDX-License-Identifier: GPL-2.0-or-later
 * KiloBaud-Modem, 2026-12-29. Per-line Hayes settings.
 */
#ifndef KB_PROFILES_H
#define KB_PROFILES_H

#include "modem_core.h"

/* Called once by the bridge after opening the DCE, before parsing -i. */
int kb_profiles_start(modem_config *cfg);
int kb_profile_command(modem_config *cfg, int cmd, int num);
int kb_reset(modem_config *cfg);

#endif
