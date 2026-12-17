#!/bin/bash
# SPDX-License-Identifier: MIT
#
# build.sh: build the TECHO5 mainline Linux 6.18.56 arm64 kernel for the Lenovo Smart Clock
# (sparrow, MT8167A) from kernel.org + patches/dts here, and pack boot-sparrow.img.
#
#   tools/linux/sparrow/kernel/build.sh
#
# Environment:
#   WORK           work directory (default ~/techo5-sparrow-kbuild)
#   OUT            output directory (default $WORK/out)
#   KTREE          optional pre-unpacked linux-6.18.56 tree (reused in place)
#   JOBS           make concurrency (default: nproc)
#   CROSS_COMPILE  default aarch64-linux-gnu-
set -euo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
WORK=${WORK:-$HOME/techo5-sparrow-kbuild}
OUT=${OUT:-$WORK/out}
JOBS=${JOBS:-$(nproc)}

KVER=6.18.56
KURL=https://cdn.kernel.org/pub/linux/kernel/v6.x/linux-$KVER.tar.xz
KSHA256=4633bbda2ab95eaf2a7af4041236451d6759c72e6946265531af4b3aacefbf89

export ARCH=arm64 CROSS_COMPILE=${CROSS_COMPILE:-aarch64-linux-gnu-}
export KBUILD_BUILD_USER=techo5 KBUILD_BUILD_HOST=sparrow-build
export KBUILD_BUILD_TIMESTAMP="2026-12-17 00:00:00 UTC" KBUILD_BUILD_VERSION=1
export LC_ALL=C TZ=UTC

mkdir -p "$WORK/cache" "$OUT"
WORK=$(cd "$WORK" && pwd) OUT=$(cd "$OUT" && pwd)
CACHE=$WORK/cache

fetch() { # fetch URL DEST SHA256
	if [ ! -f "$2" ] || ! echo "$3  $2" | sha256sum -c --quiet - 2>/dev/null; then
		mkdir -p "$(dirname "$2")"
		curl -sSfL -o "$2.part" "$1"
		mv "$2.part" "$2"
	fi
	echo "$3  $2" | sha256sum -c --quiet - || { echo "sha256 mismatch: $2" >&2; exit 1; }
}

# 1. Kernel source
if [ -n "${KTREE:-}" ]; then
	KTREE=$(cd "$KTREE" && pwd)
	grep -q "^SUBLEVEL = ${KVER##*.}$" "$KTREE/Makefile" || { echo "$KTREE is not linux-$KVER" >&2; exit 1; }
else
	fetch "$KURL" "$CACHE/linux-$KVER.tar.xz" "$KSHA256"
	KTREE=$WORK/linux-$KVER
	rm -rf "$KTREE"
	tar -C "$WORK" -xJf "$CACHE/linux-$KVER.tar.xz"
fi

# 2. Board DTS + Makefile entry
DTSDIR=$KTREE/arch/arm64/boot/dts/mediatek
cp "$HERE/dts/mt8167-lenovo-sparrow.dts" "$DTSDIR/"
if ! grep -q "mt8167-lenovo-sparrow.dtb" "$DTSDIR/Makefile"; then
	echo 'dtb-$(CONFIG_ARCH_MEDIATEK) += mt8167-lenovo-sparrow.dtb' >> "$DTSDIR/Makefile"
fi

cp "$HERE/src/sgm37603a_bl.c" "$KTREE/drivers/video/backlight/"
mkdir -p "$KTREE/sound/soc/mediatek/mt8167"
cp "$HERE/src/mt8167/"* "$KTREE/sound/soc/mediatek/mt8167/"
# 3. Apply any patches in patches/ (idempotent: skip only if reverse-apply succeeds)
for p in "$HERE/patches/"*.patch; do
	[ -e "$p" ] || continue
	if ! patch -d "$KTREE" -p1 -R -s -f --dry-run -i "$p" >/dev/null 2>&1; then
		patch -d "$KTREE" -p1 -N -s --no-backup-if-mismatch -i "$p"
	fi
done

# 4. Configure
cd "$KTREE"
export KCFLAGS="-fdebug-prefix-map=$KTREE=." KAFLAGS="-fdebug-prefix-map=$KTREE=."
cp "$HERE/sparrow.config" .config
make -s olddefconfig

# 5. Build Image.gz + DTB + modules
make -j"$JOBS" Image.gz mediatek/mt8167-lenovo-sparrow.dtb modules

# 6. Pack Android boot image (empty cpio.gz for Stage A1; firmware/trial ramdisk added in later stages)
EMPTY_CPIO=$WORK/empty.cpio.gz
printf '' | cpio -o -H newc 2>/dev/null | gzip -n > "$EMPTY_CPIO"

cp arch/arm64/boot/Image.gz "$OUT/Image.gz"
cp arch/arm64/boot/dts/mediatek/mt8167-lenovo-sparrow.dtb "$OUT/mt8167-lenovo-sparrow.dtb"
python3 "$HERE/pack.py" "$OUT/Image.gz" "$OUT/mt8167-lenovo-sparrow.dtb" "$EMPTY_CPIO" "$OUT/boot-sparrow.img"
echo "done: $OUT/boot-sparrow.img"
