#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Pack the sparrow boot image: Android boot image header v0, kernel = Image.gz with the DTB
appended, ramdisk = optional firmware/trial initramfs, no second stage.

    pack.py Image.gz mt8167-lenovo-sparrow.dtb ramdisk.cpio.gz OUT.img

Header constants match Lenovo's stock boot_a.bin on CD-24501F:
  kernel_addr=0x40080000, ramdisk_addr=0x55000000, second_addr=0x40f00000,
  tags_addr=0x4e000000, page_size=2048, header_version=0, os_version=0x1004015a.
"""
import hashlib
import struct
import sys

BOOT_MAGIC = b"ANDROID!"
KERNEL_ADDR = 0x40080000
RAMDISK_ADDR = 0x55000000
SECOND_ADDR = 0x40F00000
TAGS_ADDR = 0x4E000000
PAGE_SIZE = 2048
OS_VERSION = 0x1004015A
BOARD_NAME = b""

# Keep bootopt= first (LK reads it); *_ignore_unused keep LK's display/rails on until drivers bind.
CMDLINE = (
    "bootopt=64S3,32N2,64N2 console=ttyS0,921600 earlycon consoleblank=0 "
    "clk_ignore_unused pd_ignore_unused regulator_ignore_unused loglevel=7 panic=5"
)
EXTRA_CMDLINE = ""

BOOT_PARTITION_SIZE = 32 * 1024 * 1024  # sparrow's boot_a / boot_b (0x2000000)


def pad(n):
    return (n + PAGE_SIZE - 1) // PAGE_SIZE * PAGE_SIZE


def image_id(kernel, ramdisk=b"", second=b""):
    h = hashlib.sha1()
    for blob in (kernel, ramdisk, second):
        h.update(blob)
        h.update(struct.pack("<I", len(blob)))
    return h.digest()


def header(kernel_size, ramdisk_size, digest):
    cmd = CMDLINE.encode()
    extra = EXTRA_CMDLINE.encode()
    assert len(cmd) <= 512, f"cmdline {len(cmd)} > 512"
    assert len(extra) <= 1024, f"extra_cmdline {len(extra)} > 1024"
    buf = bytearray(PAGE_SIZE)
    struct.pack_into(
        "<8sIIIIIIIIII16s512s32s1024s",
        buf,
        0,
        BOOT_MAGIC,
        kernel_size,
        KERNEL_ADDR,
        ramdisk_size,
        RAMDISK_ADDR,
        0,
        SECOND_ADDR,
        TAGS_ADDR,
        PAGE_SIZE,
        0,  # header_version = 0 (stock)
        OS_VERSION,
        BOARD_NAME,
        cmd,
        digest + b"\x00" * 12,
        extra,
    )
    return bytes(buf)


def main():
    if len(sys.argv) != 5:
        sys.exit(f"usage: {sys.argv[0]} Image.gz sparrow.dtb ramdisk.cpio.gz OUT.img")
    with open(sys.argv[1], "rb") as f:
        k = f.read()
    with open(sys.argv[2], "rb") as f:
        dtb = f.read()
    with open(sys.argv[3], "rb") as f:
        ramdisk = f.read()
    kernel = k + dtb
    out = bytearray(header(len(kernel), len(ramdisk), image_id(kernel, ramdisk)))
    out.extend(kernel)
    out.extend(b"\x00" * (pad(len(kernel)) - len(kernel)))
    out.extend(ramdisk)
    out.extend(b"\x00" * (pad(len(ramdisk)) - len(ramdisk)))
    if len(out) > BOOT_PARTITION_SIZE:
        sys.exit(f"image {len(out)} > boot partition {BOOT_PARTITION_SIZE}")
    with open(sys.argv[4], "wb") as f:
        f.write(out)
    print(f"packed {sys.argv[4]}: {len(out)} bytes (kernel+dtb {len(kernel)}, ramdisk {len(ramdisk)})")


if __name__ == "__main__":
    main()
