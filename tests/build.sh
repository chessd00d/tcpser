#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Guest init only. Refuse ordinary invocation before touching the host.
if [ "$$" != 1 ] || [ "$0" != /kb-build ] || ! read -r guest </kb-guest.guard || [ "$guest" != kb-build ]; then
    echo "Refusing to run outside the disposable kb-build VM" >&2
    exit 64
fi
export PATH=/staging_dir/toolchain-aarch64_cortex-a53_gcc-14.3.0_musl/bin:/staging_dir/host/bin:/usr/bin:/bin:/usr/sbin:/sbin
export STAGING_DIR=/staging_dir SOURCE_DATE_EPOCH=1797811200
mount -t proc proc /proc || exit 1
grep -qw 'rdinit=/kb-build' /proc/cmdline || exit 64
mount -t sysfs sysfs /sys
mknod /dev/zero c 1 5
mknod /dev/urandom c 1 9
(
set -e
cd /work
for script in /kb-build /kb-run; do
    rc=0
    sh "$script" || rc=$?
    test "$rc" = 64
done
echo 'GUEST GUARDS PASS'
cc=aarch64-openwrt-linux-musl-gcc
"$cc" --version
apk --version
flags="-Os -pipe -mcpu=cortex-a53 -D_FORTIFY_SOURCE=2 -std=gnu17 -Wall -fPIE -fstack-protector-strong"
make CC="$cc" CFLAGS="$flags" LDFLAGS="-pie -Wl,-z,relro,-z,now -lpthread"
"$cc" $flags -pie -o probe tests/probe.c
"$cc" $flags -Isrc -pie -Wl,--wrap=tcsetattr -o ownership tests/ownership.c src/ownership.c src/serial.c src/debug.c -lpthread
"$cc" $flags -Isrc -pie -ffunction-sections -fdata-sections -Wl,--gc-sections,--wrap=write,--wrap=open -o ttycheck tests/status-tty.c src/ownership.c src/serial.c src/debug.c src/status.c src/settings.c src/dce.c src/ip232.c src/ip.c -lpthread
aarch64-openwrt-linux-musl-strip tcpser
mkdir -p payload/usr/bin payload/etc/tcpser
cp tcpser payload/usr/bin/
cp config/modem.conf payload/etc/tcpser/
find payload -exec touch -d @1797811200 '{}' ';'
apk mkpkg --info name:tcpser --info version:1.1.6_beta1-r7 --info arch:aarch64_cortex-a53 --info "description:KiloBaud-Modem Hayes serial modem" --info license:GPL-2.0-or-later --info origin:tcpser --info url:https://github.com/chessd00d/tcpser --info "depends:libc libgcc1" --files payload --output tcpser.apk
apk adbdump tcpser.apk
for f in tcpser.apk probe tcpser ownership ttycheck; do
    sha256sum "$f"
    echo BEGIN-$f
    base64 "$f"
    echo END-$f
done
)
poweroff -f
