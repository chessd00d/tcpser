/* SPDX-License-Identifier: GPL-2.0-or-later
 * KiloBaud-Modem, 2026-12-29. Linux VM only, no physical serial ports.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>
#include "debug.h"
#include "ownership.h"
#include "serial.h"

#define CHECK(expr) do { if (!(expr)) { \
  fprintf(stderr, "OWNERSHIP FAIL line %d: %s (%s)\n", \
          __LINE__, #expr, strerror(errno)); exit(1); \
} } while (0)

static char path[64], alias[64];
static int inject;
int __real_tcsetattr(int, int, const struct termios *);
int __wrap_tcsetattr(int fd, int mode, const struct termios *t) {
  if (inject) {
    errno = EIO;
    return -1;
  }
  return __real_tcsetattr(fd, mode, t);
}

static void check_claim(int fd, int want) {
  int value = -1;
  CHECK(fd >= 0);
  CHECK(ioctl(fd, TIOCGEXCL, &value) == 0 && value == want);
}

static void reopen(void) {
  int fd = ser_init_conn_ex(alias, 57600, 1);
  check_claim(fd, 1);
  CHECK(ser_close_conn(fd) == 0);
}

/* Fork before opening the line, so the other process owns no shared fd. */
static void contender(int sig) {
  int ready[2], stop[2], status;
  char byte;
  CHECK(pipe(ready) == 0 && pipe(stop) == 0);
  pid_t pid = fork();
  CHECK(pid >= 0);
  if (!pid) {
    close(ready[0]);
    close(stop[1]);
    alarm(5);
    if (sig) CHECK(kb_ownership_signals() == 0);
    int fd = ser_init_conn(path, 57600);
    check_claim(fd, 1);
    CHECK(write(ready[1], "R", 1) == 1);
    CHECK(read(stop[0], &byte, 1) == 1);
    exit(0); /* Deliberately rely on atexit. */
  }
  close(ready[1]);
  close(stop[0]);
  CHECK(read(ready[0], &byte, 1) == 1 && byte == 'R');
  CHECK(ser_init_conn_ex(alias, 9600, 1) == -1 && errno == EBUSY);
  if (sig) CHECK(kill(pid, sig) == 0);
  else CHECK(write(stop[1], "S", 1) == 1);
  CHECK(waitpid(pid, &status, 0) == pid);
  CHECK(WIFEXITED(status) && WEXITSTATUS(status) == (sig ? 128 + sig : 0));
  close(stop[1]);
  close(ready[0]);
  reopen();
}

int main(void) {
  setbuf(stdout, NULL);
  log_init();
  log_set_level(LOG_FATAL);
  signal(SIGIO, SIG_IGN);
  int master = open("/dev/pts/ptmx", O_RDWR | O_NOCTTY);
  if (master < 0) master = open("/dev/ptmx", O_RDWR | O_NOCTTY);
  CHECK(master >= 0);
  unsigned int n;
  int unlock = 0;
  CHECK(ioctl(master, TIOCSPTLCK, &unlock) == 0);
  CHECK(ioctl(master, TIOCGPTN, &n) == 0);
  snprintf(path, sizeof(path), "/dev/pts/%u", n);
  snprintf(alias, sizeof(alias), "/tmp/kb-alias-%ld", (long)getpid());
  CHECK(symlink(path, alias) == 0);
  CHECK(ser_init_conn(path, 12345) == -1 && errno == EINVAL);

  /* Hold only the lock. No open slave, no kernel exclusive flag. */
  struct stat st;
  char file[96];
  CHECK(stat(path, &st) == 0);
  snprintf(file, sizeof(file), "/var/lock/kilobaud-tty-%u-%u",
           major(st.st_rdev), minor(st.st_rdev));
  int lock = open(file, O_RDWR | O_CREAT | O_NOFOLLOW, 0600);
  CHECK(lock >= 0 && flock(lock, LOCK_EX | LOCK_NB) == 0);
  CHECK(ser_init_conn_ex(alias, 9600, 1) == -1 && errno == EBUSY);
  CHECK(close(lock) == 0);
  int fd = ser_init_conn(path, 57600);
  check_claim(fd, 1);
  CHECK(ser_init_conn_ex(alias, 9600, 1) == -1 && errno == EBUSY);
  struct termios t;
  CHECK(tcgetattr(fd, &t) == 0 && cfgetospeed(&t) == B57600);
  CHECK(ser_close_conn(fd) == 0);
  reopen();
  puts("OWNERSHIP lock, alias, speed and explicit release OK");

  int raw = open(path, O_RDWR | O_NOCTTY | O_NONBLOCK);
  check_claim(raw, 0);
  CHECK(ser_init_conn_ex(alias, 9600, 1) == -1 && errno == EBUSY);
  fd = ser_init_conn_ex(path, 57600, 0);
  check_claim(fd, 0);
  CHECK(ser_close_conn(fd) == 0 && close(raw) == 0);
  puts("OWNERSHIP proc check and opt-out OK");

  inject = 1;
  CHECK(ser_init_conn(path, 57600) == -1 && errno == EIO);
  inject = 0;
  reopen();
  puts("OWNERSHIP setup failure cleanup OK");
  contender(0);
  contender(SIGTERM);
  contender(SIGINT);
  puts("OWNERSHIP contender, exit, SIGTERM and SIGINT recovery OK");
  CHECK(unlink(alias) == 0 && close(master) == 0);
  puts("OWNERSHIP PASS");
  return 0;
}
