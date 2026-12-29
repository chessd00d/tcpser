/* SPDX-License-Identifier: GPL-2.0-or-later
 * KiloBaud-Modem, 2026-12-29. Hayes line and speaker controls.
 */
#ifndef KILOBAUD_CONTROLS_H
#define KILOBAUD_CONTROLS_H

#include "modem_core.h"

int kb_control(modem_config *cfg, int cmd, int num);
int kb_set_flow(modem_config *cfg, int mode);
void kb_dtr_down(modem_config *cfg);

#endif
