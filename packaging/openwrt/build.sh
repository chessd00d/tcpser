#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Offline build with an extracted, trusted OpenWrt 25.12.7 Linux SDK.
set -eu
die() { echo "kilobaud-modem: $*" >&2; exit 1; }
[ "$#" = 1 ] && [ -n "$1" ] || die "supply one SDK directory"
sdk=$(cd "$1" && pwd -P)
cd "$(dirname "$0")/../.."
cfg=$sdk/Config-build.in
[ -f "$cfg" ] || die "missing SDK Config-build.in"
value() {
    awk -v key="$1" '
        $1=="config" {wanted=($2==key)}
        wanted && $1=="default" && /"/ {
            sub(/^[^"]*"/,""); sub(/".*/,""); print; exit
        }' "$cfg"
}
arch=$(value TARGET_ARCH_PACKAGES)
opts=$(value TARGET_OPTIMIZATION)
case "$arch" in ''|*[!A-Za-z0-9_.-]*) die "invalid SDK architecture";; esac
[ -n "$opts" ] || die "missing target compiler flags"
set -- "$sdk"/staging_dir/toolchain-*/bin/*-openwrt-linux-*-gcc
[ "$#" = 1 ] && [ -x "$1" ] || die "expected one SDK compiler"
cc=$1
prefix=${cc%gcc}
apk=$sdk/staging_dir/host/bin/apk
[ -x "$apk" ] || die "missing SDK apk"
export STAGING_DIR="$sdk/staging_dir"
export PATH="${cc%/*}:$PATH"
export SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-1797811200}
export LC_ALL=C TZ=UTC
umask 022
pkg=kilobaud-modem
version=0.2.0-r2
name=$pkg-$version-$arch.apk
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
root=$tmp/root
mkdir -p "$tmp/work" "$root/usr/bin" "$root/etc/kilobaud-modem" "$root/lib/apk/packages" dist
cp Makefile "$tmp/work/"
cp -R src "$tmp/work/"
echo "OpenWrt $(value TARGET_BOARD)/$(value TARGET_SUBTARGET) $arch $opts"
"$cc" --version
"$apk" --version
# Do not accidentally reuse the native objects, host compiler or make overrides.
unset MAKEFLAGS MFLAGS MAKEOVERRIDES MAKELEVEL
make -C "$tmp/work" build CC="$cc" DEBUG=0 CPPFLAGS=-D_FORTIFY_SOURCE=2 \
    CFLAGS="$opts -Wall -fPIE -fstack-protector-strong" \
    LDFLAGS="-pie -Wl,-z,relro,-z,now" LDLIBS='-Wl,--as-needed -latomic'
bin=$root/usr/bin/kilobaud-modem
cp "$tmp/work/kilobaud-modem" "$bin"
ln -s kilobaud-modem "$root/usr/bin/tcpser"
"${prefix}strip" "$bin"
# The 64-bit byte counters require libatomic on some 32-bit CPUs.
"${prefix}readelf" -h -l -d "$bin" >"$tmp/elf"
cat "$tmp/elf"
deps='libc libgcc1 !tcpser'
if grep -Fq '[libatomic.so.1]' "$tmp/elf"; then deps="$deps libatomic1"; fi
chmod 0755 "$bin"
conf=/etc/kilobaud-modem/modem.conf
cp config/modem.conf "$root$conf"
chmod 0644 "$root$conf"
meta=$root/lib/apk/packages/$pkg
echo "$conf" >"$meta.conffiles"
hash=$(sha256sum "$root$conf")
echo "$conf ${hash%% *}" >"$meta.conffiles_static"
find "$root" -exec touch -h -d "@$SOURCE_DATE_EPOCH" '{}' ';'
# apk records the ownership of the staged files. Use the same fakeroot
# supplied by OpenWrt for ordinary, unprivileged builds.
export STAGING_DIR_HOST="$sdk/staging_dir/host"
set -- "$apk"
if [ "$(id -u)" != 0 ]; then
    set -- "$STAGING_DIR_HOST/bin/fakeroot" "$apk"
fi
"$@" mkpkg --info "name:$pkg" --info "version:$version" --info "arch:$arch" \
    --info "description:KiloBaud-Modem Hayes serial modem" \
    --info license:GPL-2.0-or-later --info "origin:$pkg" \
    --info url:https://github.com/chessd00d/tcpser \
    --info "depends:$deps" \
    --files "$root" --output "$tmp/$name"
"$apk" adbdump "$tmp/$name" >"$tmp/metadata"
awk '/^[[:space:]]*(user|group):/ { if ($2 != "root") exit 1; seen++ }
    END { if (!seen) exit 1 }' "$tmp/metadata" || die "expected root-owned files"
mv "$tmp/$name" "dist/$name"
cd dist
sha256sum "$name" >"$name.sha256"
cat "$name.sha256"
