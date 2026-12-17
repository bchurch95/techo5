# Mainline kernel for the Lenovo Smart Clock 1st gen (`sparrow`)

Staged Linux `6.18.56` (`arm64` with `CONFIG_COMPAT=y` for the existing 32-bit armv7 Alpine rootfs) port for the Lenovo Smart Clock (`CD-24501F`, MediaTek MT8167A).

## Building

```bash
tools/linux/sparrow/kernel/build.sh
```

Outputs in `~/techo5-sparrow-kbuild/out/` (override with `OUT=`):
- `Image.gz`
- `mt8167-lenovo-sparrow.dtb`
- `boot-sparrow.img` (Android boot image v0, `Image.gz` + appended DTB)

## Stages
- **Stage A1 (current):** Base boot — 4× A35 CPUs, 1 GiB RAM, `uart0` console, `mmc0` eMMC, `gpio-keys` (Vol+ / mic mute), MUSB device mode, `CONFIG_COMPAT=y`.
- **Stage A2:** Display (`mtk-drm` + ST7701S + SGM37603A backlight) & Touch (FT6336U).
- **Stage A3:** Wi-Fi/BT (`MT7668` on `mmc2` + `btmtksdio`).
- **Stage A4:** Audio (`mt8167-afe-pcm` based on `mt8365-afe-pcm` + `tas5805m` + `tlv320adc3101`).
