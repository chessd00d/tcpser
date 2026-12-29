/* SPDX-License-Identifier: GPL-2.0-or-later
 * KiloBaud-Modem, 2026-12-29. Hayes controls derived from tcpser modem_core.c.
 * Credit to Jim Brain and tcpser contributors.
 */
#include "controls.h"
#include "debug.h"
#include "getcmd.h"
#include "profiles.h"

int kb_set_flow(modem_config *cfg, int mode) {
  int flags;
  switch (mode) {
    case 0: flags = 0; break;
    case 3: flags = MDM_FC_RTS; break;
    case 4:
    case 5: // Upstream compatibility alias, without transparent XON/XOFF.
      flags = MDM_FC_XON;
      break;
    case 6: flags = MDM_FC_RTS | MDM_FC_XON; break;
    default: return -1;
  }
  if (dce_set_flow_control(&cfg->dce_data, flags) != 0)
    return -1;
  cfg->flow_mode = mode;
  return 0;
}

// The command parser emits the single final result for the whole AT line.
int kb_control(modem_config *cfg, int cmd, int num) {
  if (num < 0)
    return -1;
  switch (cmd) {
    case AT_CMD_FLAG_EXT | 'C': {
      if (num > 1) return -1;
      int previous = cfg->force_dcd;
      cfg->force_dcd = (num == 0);
      if (mdm_set_control_lines(cfg) != 0) {
        cfg->force_dcd = previous;
        return -1;
      }
      return 0;
    }
    case AT_CMD_FLAG_EXT | 'D':
      if (num > 3) return -1;
      cfg->dtr_mode = num;
      return 0;
    case AT_CMD_FLAG_EXT | 'K':
      return kb_set_flow(cfg, num);
    case 'L':
      if (num > 3) return -1;
      cfg->speaker_volume = num;
      return 0;
    case 'M':
      if (num > 3) return -1;
      cfg->speaker_mode = num;
      return 0;
    default:
      return -1;
  }
}

// Invoked by the modem thread on a falling DTR edge, never by the watcher.
void kb_dtr_down(modem_config *cfg) {
  int connected = cfg->conn_type != MDM_CONN_NONE;
  switch (cfg->dtr_mode) {
    case 0:
      return;
    case 1:
      if (connected && !cfg->is_cmd_mode) {
        kb_flush_escape(cfg); // Forwards pending bytes and clears the guard.
        cfg->is_cmd_mode = TRUE;
        mdm_send_response(MDM_RESP_OK, cfg);
      }
      return;
    case 2:
      if (connected || cfg->is_off_hook || cfg->is_ringing)
        kb_hangup_silent(cfg);
      break;
    case 3:
      if (kb_reset(cfg) != 0)
        LOG(LOG_ERROR, "Could not restore startup settings on DTR drop");
      break;
    default:
      return;
  }
  // A partial command must not carry over to the next dialler.
  if (cfg->is_cmd_started)
    cfg->last_line_idx = 0;
  cfg->first_ch = 0;
  cfg->is_cmd_started = FALSE;
  cfg->cur_line_idx = 0;
  cfg->command_overflow = FALSE;
  if (connected)
    mdm_send_response(MDM_RESP_NO_CARRIER, cfg);
}
