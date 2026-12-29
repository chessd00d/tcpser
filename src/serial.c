// Modified by KiloBaud-Modem, 2026-12-29. GPL-2.0-or-later. See CHECKPOINT.md.
#include <sys/file.h>
#include <unistd.h>
#include <termios.h>
#include <stdio.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include "dce.h"
#include "debug.h"

#include "serial.h"
#include "ownership.h"

int ser_get_bps_const(int speed) {
  int bps_rate = 0;

  LOG_ENTER();
  
  LOG(LOG_DEBUG,"Checking speed: %d",speed);

  switch (speed) {
#if defined (B921600)
    case 921600:
      bps_rate = B921600;
      break;
#endif /* B921600 */
#if defined (B460800)
    case 460800:
      bps_rate = B460800;
      break;
#endif /* B460800 */
#if defined (B230400)
    case 230400:
      bps_rate = B230400;
      break;
#endif /* B230400 */
#if defined (B115200)
    case 115200:
      bps_rate = B115200;
      break;
#endif /* B115200 */
#if defined (B57600)
    case 57600:
      bps_rate = B57600;
      break;
#endif /* B57600 */
#if defined (B38400)
    case 38400:
      bps_rate = B38400;
      break;
#endif /* B38400 */
#if defined (B19200)
    case 19200:
      bps_rate = B19200;
      break;
#endif /* B19200 */
#if defined (B9600)
    case 9600:
      bps_rate = B9600;
      break;
#endif /* B9600 */
#if defined (B4800)
    case 4800:
      bps_rate = B4800;
      break;
#endif /* B4800 */
#if defined (B2400)
    case 2400:
      bps_rate = B2400;
      break;
#endif /* B2400 */
#if defined (B1200)
    case 1200:
      bps_rate = B1200;
      break;
#endif /* B1200 */
#if defined (B600)
    case 600:
      bps_rate = B600;
      break;
#endif /* B600 */
#if defined (B300)
    case 300:
      bps_rate = B300;
      break;
#endif /* B300 */
#if defined (B150)
    case 150:
      bps_rate = B150;
      break;
#endif /* B150 */
#if defined (B134)
    case 134:
      bps_rate = B134;
      break;
#endif /* B134 */
#if defined (B110)
    case 110:
      bps_rate = B110;
      break;
#endif /* B110 */
#if defined (B75)
    case 75:
      bps_rate = B75;
      break;
#endif /* B75 */
#if defined (B50)
    case 50:
      bps_rate = B50;
      break;
#endif /* B50 */
#if defined (B0)
    case 0:
      bps_rate = B0;
      break;
#endif /* B0 */
    default:
      LOG(LOG_FATAL, "Unknown baud rate %d", speed);
      bps_rate = -1;
  }
  LOG_EXIT();
  return bps_rate;

}

int ser_init_conn(char *tty, int speed) {
  return ser_init_conn_ex(tty, speed, 1);
}

int ser_close_conn(int fd) {
  return kb_close_tty(fd);
}

int ser_init_conn_ex(const char *tty, int speed, int exclusive) {
  struct termios original, tio;
  int bps_rate = ser_get_bps_const(speed);
  if (bps_rate < 0) {
    errno = EINVAL;
    return -1;
  }

  LOG(LOG_INFO, "Opening serial device %s at speed %d", tty, speed);
  int fd = kb_open_tty(tty, exclusive);
  if (fd < 0) {
    int error = errno;
    ELOG(LOG_FATAL, "TTY %s could not be opened", tty);
    errno = error;
    return -1;
  }
  if (fcntl(fd, F_SETFL, FASYNC) < 0 || tcgetattr(fd, &original) < 0)
    goto fail;
  tio = original;
  tio.c_cflag = CS8 | CLOCAL | CREAD;
#ifndef WIN_RPI
  tio.c_cflag |= CRTSCTS;
#endif
  tio.c_iflag = IGNBRK;
  tio.c_oflag = 0;
  tio.c_lflag = 0;
  tio.c_cc[VMIN] = 1;
  tio.c_cc[VTIME] = 0;
  if (cfsetispeed(&tio, bps_rate) < 0 || cfsetospeed(&tio, bps_rate) < 0 ||
      tcsetattr(fd, TCSANOW, &tio) < 0) goto fail;
  if (tcflush(fd, TCIFLUSH) < 0) {
    int error = errno;
    tcsetattr(fd, TCSANOW, &original);
    errno = error;
    goto fail;
  }
  LOG(LOG_INFO, "Configured serial device %s at speed %d as fd %d", tty, speed, fd);
  return fd;

fail: {
    int error = errno;
    ser_close_conn(fd);
    errno = error;
    ELOG(LOG_FATAL, "Could not initialise serial device %s", tty);
    errno = error;
    return -1;
  }
}

int ser_set_flow_control(int fd, int status) {
  struct termios tio;
  if(0 != tcgetattr(fd, &tio)) {
    ELOG(LOG_FATAL, "Could not get serial port attributes");
    return -1;
  }
  tio.c_cflag = (tio.c_cflag & ~CRTSCTS) | (status & CRTSCTS);
  tio.c_iflag = (tio.c_iflag & ~(IXON | IXOFF)) | (status & (IXON | IXOFF));
  if (status & (IXON | IXOFF)) {
    tio.c_cc[VSTART] = 0x11;
    tio.c_cc[VSTOP] = 0x13;
  }
  if(0 != tcsetattr(fd, TCSANOW, &tio)) {
    ELOG(LOG_FATAL,"Could not set serial port attributes");
    return -1;
  }
  return 0;
}

int ser_get_control_lines(int fd) {
  int status;

  if(0 > ioctl(fd, TIOCMGET, &status)) {
    ELOG(LOG_FATAL, "Could not obtain serial port status");
    return -1;
  }

  return (DCE_CL_LE           // RS232 link is always up.
          | ((status & TIOCM_DSR) ? DCE_CL_DTR : 0)
          //| ((status & TIOCM_CTS) ? DCE_CL_RTS : 0)
         );
}

int ser_set_control_lines(int fd, int state) {
  int status;

  if(0 > ioctl(fd, TIOCMGET, &status)) {
    ELOG(LOG_FATAL, "Could not obtain serial port status");
    return -1;
  }

  status &= ~(TIOCM_DTR);
  //status &= ~(TIOCM_RTS | TIOCM_DTR);
  status |= (state & DCE_CL_DCD ? TIOCM_DTR : 0);
  //status |= (state & DCE_CL_CTS ? TIOCM_RTS : 0);
  if(0 > ioctl(fd, TIOCMSET, &status)) {
    ELOG(LOG_WARN, "Could not set serial port status");
    return -1;
  }
  return 0;
}

int ser_write(int fd, unsigned char* data, int len) {
  log_trace(TRACE_MODEM_OUT, data, len);
  return write(fd, data, len);
}

int ser_read(int fd, unsigned char* data, int len) {
  int res;

  res = read(fd, data, len);
  log_trace(TRACE_MODEM_IN, data, res);
  return res;
}
