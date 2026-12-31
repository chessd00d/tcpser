# SPDX-License-Identifier: GPL-2.0-or-later
# Modified by KiloBaud-Modem 2026-12-30, 2026-12-31

.DEFAULT_GOAL := build
.DELETE_ON_ERROR:

# Keep an explicit CC (including one supplied by an SDK) ahead of make's built-in cc.
ifneq ($(filter default undefined,$(origin CC)),)
CC := $(CROSS_COMPILE)gcc
endif
DEBUG ?= 0
OPT ?= $(if $(filter 1,$(DEBUG)),0,2)
CFLAGS ?= -O$(OPT) -Wall
PREFIX ?= /usr/local
SYSCONFDIR ?= /etc
INSTALL ?= install
RM ?= rm -f

.PHONY: all build tcpser local-link help clean install uninstall openwrt FORCE
all build tcpser: kilobaud-modem

help:
	@printf '%s\n' \
	  'KiloBaud-Modem | GNU Make on Linux' \
	  '' \
	  '  make [build]     Build ./kilobaud-modem and its ./tcpser symlink' \
	  '                   Also: make all, make kilobaud-modem, make tcpser' \
	  '  make install     Install binary, link and missing modem.conf' \
	  '  make uninstall   Remove binary and matching link, keep settings' \
	  '  make clean       Remove local build products' \
	  '  make openwrt SDK=/path/to/sdk   Build an OpenWrt APK in dist/' \
	  '' \
	  'Build options' \
	  '  CC=gcc or CC=clang       Explicit compiler overrides CROSS_COMPILE' \
	  '  CROSS_COMPILE=prefix-    Use prefix-gcc for a Linux target' \
	  '  DEBUG=1                  Add debug symbols and default to -O0' \
	  '  OPT=0|1|2|3|s            Optimisation level (default 2, s for size)' \
	  '  CFLAGS replaces -O<level> -Wall. CPPFLAGS, LDFLAGS and LDLIBS apply.' \
	  '' \
	  'Install options' \
	  '  PREFIX=/usr/local        Install into PREFIX/bin' \
	  '  SYSCONFDIR=/etc          Install into SYSCONFDIR/kilobaud-modem' \
	  '  DESTDIR=/path/to/stage   Stage both paths under this directory' \
	  '' \
	  'Examples' \
	  '  make -j4 build CC=clang DEBUG=1' \
	  '  make build CROSS_COMPILE=aarch64-linux-gnu- OPT=s' \
	  '  make install PREFIX=/usr DESTDIR="$$PWD/stage"' \
	  '' \
	  'See BUILDING.md for prerequisites, cross builds and configuration paths.'

# Leave architecture, ABI and sysroot selection to the toolchain.
modules := bridge debug getcmd ip init modem_core nvt serial ip232 util \
           phone_book tcpser dce line controls profiles settings ownership status
objects := $(addprefix build/,$(addsuffix .o,$(modules)))
compile := $(CC) -std=gnu17 -pthread $(CPPFLAGS) $(CFLAGS) $(if $(filter 1,$(DEBUG)),-g)
link := $(CC) -pthread $(LDFLAGS)

# Update the stamp only when the effective commands or build epoch change.
# Quote single quotes embedded in user-supplied flags.
quote = '$(subst ','"'"',$(1))'
build/options: FORCE
	@mkdir -p build
	@printf '%s\n' $(call quote,$(compile)) $(call quote,$(link)) \
	  $(call quote,$(LDLIBS)) $(call quote,$(SOURCE_DATE_EPOCH)) > $@.tmp
	@if cmp -s $@.tmp $@; then $(RM) $@.tmp; else mv -f $@.tmp $@; fi

build/%.o: src/%.c Makefile build/options
	$(compile) -MMD -MP -c $< -o $@

# Repair a missing compatibility link even when the binary is up to date.
local-link:
	@if [ "$$(readlink tcpser 2>/dev/null)" != kilobaud-modem ]; then \
	  ln -sfn kilobaud-modem tcpser; \
	fi

kilobaud-modem: $(objects) | local-link
	$(link) -o $@ $^ $(LDLIBS)

-include $(objects:.o=.d)

clean:
	$(RM) kilobaud-modem tcpser $(objects) $(objects:.o=.d) build/options build/options.tmp

bindir := $(DESTDIR)$(PREFIX)/bin
confdir := $(DESTDIR)$(SYSCONFDIR)/kilobaud-modem

install: kilobaud-modem
	@bin="$(bindir)/kilobaud-modem"; compat="$(bindir)/tcpser"; \
	if [ -L "$$bin" ] || { [ -e "$$bin" ] && [ ! -f "$$bin" ]; }; then \
	  echo "Refusing to overwrite $$bin" >&2; exit 1; \
	fi; \
	if [ -e "$$compat" ] || [ -L "$$compat" ]; then \
	  if [ "$$(readlink "$$compat" 2>/dev/null)" != kilobaud-modem ]; then \
	    echo "Refusing to overwrite $$compat. Choose a different PREFIX." >&2; exit 1; \
	  fi; \
	fi
	mkdir -p "$(bindir)" "$(confdir)"
	$(INSTALL) -m 0755 kilobaud-modem "$(bindir)/kilobaud-modem"
	@if [ ! -L "$(bindir)/tcpser" ]; then ln -s kilobaud-modem "$(bindir)/tcpser"; fi
	@file="$(confdir)/modem.conf"; \
	if [ -e "$$file" ] || [ -L "$$file" ]; then \
	  printf 'Keeping existing %s\n' "$$file"; \
	else \
	  printf 'Creating %s\n' "$$file"; \
	  (umask 022; set -C; cat config/modem.conf > "$$file"); \
	fi

uninstall:
	@if [ "$$(readlink "$(bindir)/tcpser" 2>/dev/null)" = kilobaud-modem ]; then \
	  $(RM) "$(bindir)/tcpser"; \
	fi
	@if [ -f "$(bindir)/kilobaud-modem" ] && [ ! -L "$(bindir)/kilobaud-modem" ]; then \
	  $(RM) "$(bindir)/kilobaud-modem"; \
	fi

openwrt:
	@test -n "$(SDK)" || { echo 'Usage: make openwrt SDK=/path/to/sdk' >&2; exit 2; }
	sh packaging/openwrt/build.sh "$(SDK)"
