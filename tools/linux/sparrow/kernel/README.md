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
- **Stage A1 (compiled):** Base boot — 4× A35 CPUs, 1 GiB RAM, `uart0` console, `mmc0` eMMC, `gpio-keys` (Vol+ / mic mute), MUSB device mode, `CONFIG_COMPAT=y`.
- **Stage A2 (compiled):** Display (`mtk-drm` + `lenovo,sparrow-st7701s` 480×800 + `sgm37603a_bl` backlight) & Touch (`FT6336U` via `edt-ft5x06`).
- **Stage A3 (compiled):** Wi-Fi/BT (`mmc2` SDIO + `sdio_fixed_3v3` GPIO 2 + `btmtksdio.ko`). Note: out-of-tree `mt76x8_wlan.ko` requires either Amazon's `mt76x8` tarball with `techo5-template/mt7668/build-modules.sh` or rebasing its `6.18` patches onto Lenovo's `gen4-mt7668` snapshot.
- **Stage A4 (compiled):** Audio (`mt8167-afe-pcm` based on `mt8365-afe-pcm` + `tas5805m` with `tas5805m_dsp_sparrow.bin` + `tlv320adc3101`).
