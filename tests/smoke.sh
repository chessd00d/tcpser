#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# No hardware or PPP. Run with make check as a regular user.
set -eu
modem=$1
probe=$2
config=$3
work=$(mktemp -d)
pid=
cleanup() {
    if [ -n "$pid" ]; then
        kill "$pid" 2>/dev/null || :
        wait "$pid" || :
    fi
    rm -f "$work/modem.conf"
    rmdir "$work"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM
sed 's/^profile_path=.*/profile_path=/' "$config" >"$work/modem.conf"
"$modem" -V | grep -F 'KiloBaud-Modem r7'
"$modem" -f "$work/modem.conf" -s 57600 -p 127.0.0.1:6400 -v 127.0.0.1:25232 -Z 7701 &
pid=$!
sleep 1
kill -0 "$pid"
"$probe" smoke
