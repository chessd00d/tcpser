// SPDX-License-Identifier: GPL-2.0-or-later
// KiloBaud-Modem, 2026-12-29
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>

#include "settings.h"
#include "status.h"

/* speed_t encodes a selector on Linux. Never print it as bits per second. */
static const char *speed_text(speed_t code) {
#define RATE(n) case B##n: return #n
  switch (code) {
    RATE(0); RATE(50); RATE(75); RATE(110); RATE(134); RATE(150);
    RATE(200); RATE(300); RATE(600); RATE(1200); RATE(1800);
    RATE(2400); RATE(4800); RATE(9600); RATE(19200); RATE(38400);
#ifdef B57600
    RATE(57600);
#endif
#ifdef B115200
    RATE(115200);
#endif
#ifdef B230400
    RATE(230400);
#endif
#ifdef B460800
    RATE(460800);
#endif
#ifdef B921600
    RATE(921600);
#endif
    default: return "?";
  }
#undef RATE
}

static const char *bit(int value) {
  return value ? "1" : "0";
}

static void show(modem_config *cfg, const char *text) {
  mdm_write(cfg, (unsigned char *)cfg->crlf, 2);
  mdm_write(cfg, (unsigned char *)text, strlen(text));
}

int kb_status(modem_config *cfg) {
  const dce_config *port = &cfg->dce_data;
  if (!port->diagnostics) return -1;

  /* Snapshot before any part of this reply contributes to TX. */
  uint64_t rx = port->rx_bytes, tx = port->tx_bytes;
  const char *owner, *dcd, *dtr, *cts;
  const char *in = "NA", *out = "NA", *hw = "NA", *xon = "NA", *xoff = "NA";
  if (port->is_ip232) {
    owner = "VIRTUAL";
    dcd = bit(port->ip232_dcd);
    dtr = bit(port->ip232_dtr);
    cts = "NA";
  } else {
    /* A second open may assert DTR. Only inspect the existing descriptor. */
    struct termios tio;
    int lines;
#ifdef __linux__
    owner = port->exclusive ? "EXCLUSIVE" : "SHARED";
#else
    owner = "SHARED";  // ownership.c uses a normal open on these systems
#endif
    in = out = hw = xon = xoff = dcd = dtr = cts = "?";
    if (tcgetattr(port->ifd, &tio) == 0) {
      in = speed_text(cfgetispeed(&tio));
      out = speed_text(cfgetospeed(&tio));
      hw = bit(tio.c_cflag & CRTSCTS);
      xon = bit(tio.c_iflag & IXON);
      xoff = bit(tio.c_iflag & IXOFF);
    }
    if (ioctl(port->ifd, TIOCMGET, &lines) == 0) {
      /* Match serial.c and the crossed null-modem control lines. */
      dcd = bit(lines & TIOCM_DTR);
      dtr = bit(lines & TIOCM_DSR);
      cts = bit(lines & TIOCM_CTS);
    }
  }

  char buf[128];
  show(cfg, "STATUS");
  kb_info(cfg, 0);
  kb_info(cfg, 4);
  snprintf(buf, sizeof(buf), "PORT=%s OWNER=%s", port->is_ip232 ? "IP232" : "TTY", owner);
  show(cfg, buf);
  snprintf(buf, sizeof(buf), "DTE=%d DCE=%d IN=%s OUT=%s",
           port->port_speed, cfg->line_speed, in, out);
  show(cfg, buf);
  snprintf(buf, sizeof(buf), "FLOW=&K%d RTSCTS=%s IXON=%s IXOFF=%s",
           cfg->flow_mode, hw, xon, xoff);
  show(cfg, buf);
  snprintf(buf, sizeof(buf), "DCD=%s DTR=%s CTS=%s MODE=%s CONNECTED=%d",
           dcd, dtr, cts, cfg->is_cmd_mode ? "COMMAND" : "DATA",
           cfg->conn_type != MDM_CONN_NONE);
  show(cfg, buf);
  snprintf(buf, sizeof(buf), "RX_BYTES=%" PRIu64 " TX_BYTES=%" PRIu64, rx, tx);
  show(cfg, buf);
  return 0;
}
