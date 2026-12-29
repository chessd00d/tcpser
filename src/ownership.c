/* SPDX-License-Identifier: GPL-2.0-or-later
 * KiloBaud-Modem, 2026-12-29. Protect the line before a second open
 * can disturb DTR. Ownership follows the tty device number, not its name.
 */
#include "ownership.h"
#include <fcntl.h>
#include <unistd.h>

#define OPEN_FLAGS (O_RDWR | O_NOCTTY | O_NONBLOCK)

#ifdef __linux__
#include <dirent.h>
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>

struct claim {
  int fd, lock;
  pid_t owner;
  struct claim *next;
};
static struct claim *claims;
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static int registered;

/* Keep the empty inode in place. Unlinking it could split writers across
 * different inodes. The kernel drops the lock on last close, even on crash. */
static int lock_device(dev_t device) {
  char name[96];
  snprintf(name, sizeof(name), "/var/lock/kilobaud-tty-%u-%u",
           major(device), minor(device));
  int fd = open(name, O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW |
                      O_NONBLOCK | O_NOCTTY, 0600);
  if (fd < 0) return -1;
  struct stat st;
  if (fstat(fd, &st) == 0) {
    if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() || st.st_nlink != 1)
      errno = EPERM;
    else if (flock(fd, LOCK_EX | LOCK_NB) == 0)
      return fd;
  }
  int error = errno == EWOULDBLOCK ? EBUSY : errno;
  close(fd);
  errno = error;
  return -1;
}

/* Best effort for unrelated applications. A privileged process may bypass
 * TIOCEXCL. Scan again after claiming to narrow the check/open race. */
static int already_open(dev_t device, int our_fd) {
  DIR *proc = opendir("/proc");
  if (!proc) return 0;
  int found = 0;
  struct dirent *pid;
  while (!found && (pid = readdir(proc)) != NULL) {
    char *end;
    long id = strtol(pid->d_name, &end, 10);
    if (*end || id <= 0) continue;
    char path[64];
    snprintf(path, sizeof(path), "/proc/%ld/fd", id);
    DIR *fds = opendir(path);
    if (!fds) continue;
    struct dirent *entry;
    while ((entry = readdir(fds)) != NULL) {
      if (entry->d_name[0] == '.') continue;
      if (id == getpid() && atoi(entry->d_name) == our_fd) continue;
      struct stat st;
      if (fstatat(dirfd(fds), entry->d_name, &st, 0) == 0 &&
          S_ISCHR(st.st_mode) && st.st_rdev == device) {
        found = 1;
        break;
      }
    }
    closedir(fds);
  }
  closedir(proc);
  return found;
}

static int release(struct claim *c) {
  int error = 0;
  /* A forked child must never lift its parent's exclusivity. */
  if (c->owner == getpid() && ioctl(c->fd, TIOCNXCL) < 0) error = errno;
  if (close(c->fd) < 0 && !error) error = errno;
  if (close(c->lock) < 0 && !error) error = errno;
  free(c);
  if (!error) return 0;
  errno = error;
  return -1;
}

static void release_all(void) {
  pthread_mutex_lock(&mutex);
  while (claims) {
    struct claim *c = claims;
    claims = c->next;
    release(c);
  }
  pthread_mutex_unlock(&mutex);
}

int kb_close_tty(int fd) {
  pthread_mutex_lock(&mutex);
  struct claim **at = &claims;
  while (*at && (*at)->fd != fd) at = &(*at)->next;
  struct claim *c = *at;
  if (c) *at = c->next;
  int rc = c ? release(c) : close(fd);
  pthread_mutex_unlock(&mutex);
  return rc;
}

/* Caller holds mutex, including during setup and error cleanup. */
static int claim_tty(const char *path) {
  struct stat target, opened;
  if (stat(path, &target) < 0) return -1;
  if (!S_ISCHR(target.st_mode)) {
    errno = ENOTTY;
    return -1;
  }
  if (!registered) {
    if (atexit(release_all) != 0) {
      errno = ENOMEM;
      return -1;
    }
    registered = 1;
  }
  int lock = lock_device(target.st_rdev);
  if (lock < 0) return -1;
  int fd = -1, claimed = 0;
  if (already_open(target.st_rdev, -1)) {
    errno = EBUSY;
    goto fail;
  }
  fd = open(path, OPEN_FLAGS | O_CLOEXEC);
  if (fd < 0 || fstat(fd, &opened) < 0) goto fail;
  if (!S_ISCHR(opened.st_mode) || opened.st_rdev != target.st_rdev) {
    errno = ENODEV;
    goto fail;
  }
#ifdef TIOCGEXCL
  int existing = 0;
  if (ioctl(fd, TIOCGEXCL, &existing) == 0 && existing) {
    errno = EBUSY;
    goto fail;
  }
#endif
  if (ioctl(fd, TIOCEXCL) < 0) goto fail;
  claimed = 1;
  if (already_open(target.st_rdev, fd)) {
    errno = EBUSY;
    goto fail;
  }
  struct claim *c = malloc(sizeof(*c));
  if (!c) goto fail;
  *c = (struct claim){fd, lock, getpid(), claims};
  claims = c;
  return fd;

fail: {
    int error = errno;
    if (claimed) ioctl(fd, TIOCNXCL);
    if (fd >= 0) close(fd);
    close(lock);
    errno = error;
    return -1;
  }
}

int kb_open_tty(const char *path, int exclusive) {
  if (!exclusive) return open(path, OPEN_FLAGS | O_CLOEXEC);
  pthread_mutex_lock(&mutex);
  int fd = claim_tty(path);
  pthread_mutex_unlock(&mutex);
  return fd;
}

/* SIGTERM and SIGINT are consumed synchronously. No signal handler takes
 * locks, calls exit or touches stdio. All worker threads inherit the mask. */
static sigset_t stop_set;
static void *wait_for_stop(void *unused) {
  (void)unused;
  int sig;
  if (sigwait(&stop_set, &sig) != 0) exit(EXIT_FAILURE);
  exit(128 + sig);
}

int kb_ownership_signals(void) {
  sigemptyset(&stop_set);
  sigaddset(&stop_set, SIGINT);
  sigaddset(&stop_set, SIGTERM);
  sigset_t old;
  int error = pthread_sigmask(SIG_BLOCK, &stop_set, &old);
  if (!error) {
    pthread_t waiter;
    error = pthread_create(&waiter, NULL, wait_for_stop, NULL);
    if (!error) {
      pthread_detach(waiter);
      return 0;
    }
    pthread_sigmask(SIG_SETMASK, &old, NULL);
  }
  errno = error;
  return -1;
}

#else
/* Non-Linux systems retain the existing serial open/close behaviour. */
int kb_ownership_signals(void) { return 0; }
int kb_open_tty(const char *path, int exclusive) {
  (void)exclusive;
  return open(path, OPEN_FLAGS);
}
int kb_close_tty(int fd) { return close(fd); }
#endif
