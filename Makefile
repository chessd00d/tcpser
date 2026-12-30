# SPDX-License-Identifier: GPL-2.0-or-later
# Modified by KiloBaud-Modem 2026-12-30
SRC=src
SRCS = $(SRC)/bridge.c $(SRC)/debug.c $(SRC)/getcmd.c $(SRC)/ip.c $(SRC)/init.c $(SRC)/modem_core.c $(SRC)/nvt.c $(SRC)/serial.c $(SRC)/ip232.c $(SRC)/util.c $(SRC)/phone_book.c $(SRC)/tcpser.c $(SRC)/line.c $(SRC)/dce.c $(SRC)/controls.c $(SRC)/profiles.c $(SRC)/settings.c $(SRC)/ownership.c $(SRC)/status.c
OBJS = $(SRC)/bridge.o $(SRC)/debug.o $(SRC)/getcmd.o $(SRC)/ip.o $(SRC)/init.o $(SRC)/modem_core.o $(SRC)/nvt.o $(SRC)/serial.o $(SRC)/ip232.o $(SRC)/util.o $(SRC)/phone_book.o $(SRC)/tcpser.o $(SRC)/dce.o $(SRC)/line.o $(SRC)/controls.o $(SRC)/profiles.o $(SRC)/settings.o $(SRC)/ownership.o $(SRC)/status.o
CC ?= gcc
DEF =
CFLAGS = -O $(DEF) -Wall
LDFLAGS = -lpthread
DEPEND = makedepend $(DEF) $(CFLAGS)

all:	tcpser

.PHONY: all check clean depend

check: tcpser build/kb-probe
	sh tests/smoke.sh ./tcpser ./build/kb-probe config/modem.conf

build/kb-probe: tests/probe.c
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ $< $(LDFLAGS)

tcpser: $(OBJS)
	$(CC) $(OBJS) $(LDFLAGS) -g -o $@

depend: $(SRCS)
	$(DEPEND) $(SRCS)

clean:
	$(RM) tcpser build/kb-probe $(OBJS)


# DO NOT DELETE THIS LINE -- make depend depends on it.

