// SPDX-License-Identifier: GPL-2.0-or-later
// KiloBaud-Modem r6. ARM guest only. PTY and controlled short-write tests.
#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include "settings.h"
#include "serial.h"
#include "status.h"
#include "ip232.h"
#include "debug.h"

static int forbid_open;
int __real_open(const char *, int, ...);
int __wrap_open(const char *name, int flags, ...) {
  assert(!forbid_open);
  if (flags & O_CREAT) {
    va_list args;
    va_start(args, flags);
    int mode = va_arg(args, int);
    va_end(args);
    return __real_open(name, flags, mode);
  }
  return __real_open(name, flags);
}

static unsigned char encoded[5000];
static int accepted, fail_at, interrupt;
ssize_t __real_write(int, const void *, size_t);
ssize_t __wrap_write(int fd, const void *data, size_t n) {
  if (fd != 9999) return __real_write(fd, data, n);
  if (interrupt) { interrupt = 0; errno = EINTR; return -1; }
  if (accepted == fail_at) { errno = EIO; return -1; }
  assert(n && accepted < (int)sizeof(encoded));
  encoded[accepted++] = *(const unsigned char *)data;
  return 1;
}

// Capture the status text before it would be sent to the DTE.
static char report[1024];
void mdm_write(modem_config *cfg, unsigned char *data, int len) {
  (void)cfg;
  size_t pos = strlen(report);
  assert(len >= 0 && pos + len < sizeof(report));
  memcpy(report + pos, data, len);
  report[pos+len] = 0;
}

static void tty_test(void) {
  int master = open("/dev/pts/ptmx", O_RDWR | O_NOCTTY);
  int unlock = 0;
  unsigned num;
  assert(master >= 0 && !ioctl(master, TIOCSPTLCK, &unlock));
  assert(!ioctl(master, TIOCGPTN, &num));
  for (int lock = 0; lock <= 1; lock++) {
    modem_config cfg = {0};
    dce_config *p = &cfg.dce_data;
    dce_init_config(p);
    p->exclusive = lock;
    p->port_speed = cfg.line_speed = 57600;
    cfg.flow_mode = 3;
    cfg.is_cmd_mode = 1;
    memcpy(cfg.crlf, "\r\n", 3);
    snprintf(p->tty, sizeof(p->tty), "/dev/pts/%u", num);
    int fd = ser_init_conn_ex(p->tty, p->port_speed, lock);
    assert(fd >= 0);
    p->ifd = p->ofd = fd;
    unsigned char data[] = {0, 255, 'a'}, buf[3];
    assert(write(master, data, 3) == 3);
    assert(dce_read_char_raw(p) == 0 && p->rx_bytes == 1);
    assert(dce_read(p, buf, 2) == 2 && !memcmp(buf, data+1, 2));
    assert(dce_write_char_raw(p, 0) == 1 && dce_write(p, data+1, 2) == 2);
    size_t received = 0;
    while (received < 3) {
      ssize_t n = read(master, buf+received, 3-received);
      assert(n > 0);
      received += n;
    }
    assert(!memcmp(buf, data, 3));
    report[0] = 0;
    forbid_open = 1;
    assert(!kb_status(&cfg));
    forbid_open = 0;
    assert(strstr(report, lock ? "PORT=TTY OWNER=EXCLUSIVE" : "PORT=TTY OWNER=SHARED"));
    assert(strstr(report, "DTE=57600 DCE=57600 IN=57600 OUT=57600"));
    assert(strstr(report, "FLOW=&K3 RTSCTS=1 IXON=0 IXOFF=0"));
    assert(strstr(report, "DCD=? DTR=? CTS=? MODE=COMMAND CONNECTED=0"));
    assert(strstr(report, "RX_BYTES=3 TX_BYTES=3"));
    puts(report);
    assert(!ser_close_conn(fd));
  }
  close(master);
  puts("TTY STATUS PASS");
}

static void virtual_test(void) {
  dce_config p = {0};
  dce_init_config(&p);
  p.ofd = 9999;
  unsigned char data[2100];
  memset(data, 255, sizeof(data));
  assert(!ip232_write(&p, data, sizeof(data)) && p.tx_bytes == 0);
  p.is_connected = 1;
  interrupt = 1; fail_at = -1;
  assert(ip232_write(&p, data, sizeof(data)) == sizeof(data));
  assert(p.tx_bytes == sizeof(data) && accepted == 2*sizeof(data));
  for (int i=0; i<accepted; ++i) assert(encoded[i] == 255);
  accepted = 0; fail_at = 3;
  assert(ip232_write(&p, data, 2) == 1 && p.tx_bytes == sizeof(data)+1);
  puts("IP232 COUNTERS PASS");
}

int main(void) {
  alarm(15);
  log_init();
  signal(SIGIO, SIG_IGN);
  tty_test();
  virtual_test();
  return 0;
}