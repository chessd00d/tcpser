#!/bin/sh
export PATH=/staging_dir/toolchain-aarch64_cortex-a53_gcc-14.3.0_musl/bin:/staging_dir/host/bin:/usr/bin:/bin:/usr/sbin:/sbin
export STAGING_DIR=/staging_dir SOURCE_DATE_EPOCH=1797811200
mount -t proc proc /proc
mount -t sysfs sysfs /sys
mknod /dev/zero c 1 5
mknod /dev/urandom c 1 9
(
set -e
cd /work
cc=aarch64-openwrt-linux-musl-gcc
"$cc" --version
apk --version
flags="-Os -pipe -mcpu=cortex-a53 -D_FORTIFY_SOURCE=2 -std=gnu17 -Wall -fPIE -fstack-protector-strong"
make CC="$cc" CFLAGS="$flags" LDFLAGS="-pie -Wl,-z,relro,-z,now -lpthread"
"$cc" $flags -pie -o probe tests/probe.c
aarch64-openwrt-linux-musl-strip tcpser
mkdir -p payload/usr/bin payload/etc/tcpser
cp tcpser payload/usr/bin/
cp config/modem.conf payload/etc/tcpser/
find payload -exec touch -d @1797811200 '{}' ';'
apk mkpkg --info name:tcpser --info version:1.1.6_beta1-r5 --info arch:aarch64_cortex-a53 --info "description:KiloBaud-Modem Hayes serial modem" --info license:GPL-2.0-or-later --info origin:tcpser --info url:https://github.com/go4retro/tcpser --info "depends:libc libgcc1" --files payload --output tcpser.apk
apk adbdump tcpser.apk
for f in tcpser.apk probe tcpser; do
    sha256sum "$f"
    echo BEGIN-$f
    base64 "$f"
    echo END-$f
done
)
poweroff -f
