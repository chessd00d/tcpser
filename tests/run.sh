#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Guest init only. Refuse ordinary invocation before touching the host.
if [ "$$" != 1 ] || [ "$0" != /kb-run ] || ! read -r guest </kb-guest.guard || [ "$guest" != kb-run ]; then
    echo "Refusing to run outside the disposable kb-run VM" >&2
    exit 64
fi
# RAM-only ARM guest. A dummy loopback IP232 link connects the caller.
export PATH=/usr/sbin:/usr/bin:/sbin:/bin
mount -t proc proc /proc || exit 1
grep -qw 'rdinit=/kb-run' /proc/cmdline || exit 64
mount -t sysfs sysfs /sys
mkdir -p /var/lock /tmp/run /tmp/lock /tmp/log /dev/pts /var/run/ubus /var/state
mount -t devpts -o ptmxmode=0666 devpts /dev/pts
echo aarch64_cortex-a53 >>/etc/apk/arch
ip link set lo up
(
set -e
ubusd >/tmp/ubusd.log 2>&1 &
sleep 1
procd -S >/tmp/procd.log 2>&1 &
sleep 2
apk --no-network --no-progress add --allow-untrusted --force-non-repository /test/socat*.apk /tcpser.apk
sha256sum /usr/bin/tcpser
tcpser -V | grep -F 'KiloBaud-Modem r7'
sh /kb-smoke /usr/bin/tcpser /probe /etc/tcpser/modem.conf
/ownership >/tmp/owner.log 2>&1 || { cat /tmp/owner.log; exit 20; }
cat /tmp/owner.log
grep -iq "could not be opened (.*busy" /tmp/owner.log
/ttycheck
config=/etc/tcpser/modem.conf
start() {
    if [ "$1" = default ]; then set --; else set -- -f "$1"; fi
    tcpser "$@" -s 57600 -p 127.0.0.1:6400 -v 127.0.0.1:25232 -Z 7701 -n 08450796699=BUSY -l 3 &
    modem=$!
    sleep 1
    kill -0 "$modem"
}
stop() {
    kill "$modem"
    wait "$modem" || :
}
for bad in 'country=GG' 'country=1' 'country=AAA' 's95=256' 's32=0' 'startup=2' 'unknown=0' 'flow=1' 'diagnostics=2' 'exclusive=-1' 'exclusive=2'; do
    echo "$bad" >/tmp/bad
    if tcpser -f /tmp/bad -v 127.0.0.1:25232 -Z 7701; then exit 11; fi
done
printf 's95=1\ns95=2\n' >/tmp/bad
if tcpser -f /tmp/bad -v 127.0.0.1:25232 -Z 7701; then exit 12; fi
printf 'profile_path=/tmp/bad\n' >/tmp/bad
if tcpser -f /tmp/bad -v 127.0.0.1:25232 -Z 7701; then exit 13; fi
echo 'INVALID SETTINGS PASS'
socat TCP4-LISTEN:7701,bind=127.0.0.1,reuseaddr,fork EXEC:/bin/cat &
echo_pid=$!
cp "$config" /tmp/factory
sed 's/^diagnostics=.*/diagnostics=0/;s/^exclusive=.*/exclusive=0/;s|^profile_path=.*|profile_path=|' "$config" >/tmp/disabled
start /tmp/disabled
/probe disabled
stop
start default
/probe main
stop
cmp /tmp/factory "$config"
sed 's/^ati0=.*/ati0=Edited KB-56/;s/^country=.*/country=af/' "$config" >/tmp/edited
start /tmp/edited
/probe restore
stop
printf 'broken' >/etc/tcpser/profile-0.bin
start "$config"
/probe corrupt
stop
kill "$echo_pid"
wait "$echo_pid" || :

# Dial a real asynchronous PPP peer through the installed ARM emulator.
# Only loopback and the short-lived PPP interfaces exist in this guest.
for mod in slhc crc-ccitt ppp_generic ppp_async; do insmod "$mod" || :; done
echo '* kilobaud-sim "" 10.66.7.10' >/tmp/sim.pap
chmod 600 /tmp/sim.pap
cat >/tmp/answer <<'SH'
#!/bin/sh
exec pppd local 57600 nodetach silent logfd 2 auth require-pap name kilobaud-sim pap-secrets /tmp/sim.pap 10.66.7.1:10.66.7.10 unit 710 nodefaultroute noipv6
SH
cat >/tmp/caller <<'SH'
#!/bin/sh
ip link set lo up
echo $$ >/tmp/client.pid
exec pppd local 57600 noauth noipdefault nodetach noipv6 ifname retro nodefaultroute user demo password dummy logfd 2
SH
chmod 700 /tmp/answer /tmp/caller
socat TCP4-LISTEN:7701,bind=127.0.0.1,reuseaddr,fork EXEC:/tmp/answer,pty,rawer,echo=0 >/tmp/server.log 2>&1 &
server=$!
sed "s|^profile_path=.*|profile_path=|" /tmp/factory >/tmp/ppp-settings
start /tmp/ppp-settings
socat 'EXEC:/probe ppp' 'EXEC:/kbns --net /tmp/caller,pty,rawer,echo=0' >/tmp/client.log 2>&1 &
sleep 9
cat /tmp/server.log /tmp/client.log
grep 'PAP peer authentication succeeded' /tmp/server.log
ip -4 addr show ppp710 | grep 'inet 10.66.7.1 peer 10.66.7.10/32'
ping -I ppp710 -c 3 -W 3 10.66.7.10 | grep '3 packets received'
kill -HUP "$(cat /tmp/client.pid)"
sleep 4
cat /tmp/server.log
if ip link show ppp710 2>/dev/null; then exit 41; fi
echo 'DIAL PAP IPCP PING CLEANUP PASS'
stop
kill "$server"
echo 'KILOBAUD VM PASS'
)
poweroff -f
