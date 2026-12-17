// SPDX-License-Identifier: GPL-2.0
/*
 * MediaTek MT8167 AFE PCM platform driver (based on mainline mt8365-afe-pcm.c).
 */

#include <linux/dma-mapping.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <sound/soc.h>

#include "../common/mtk-afe-fe-dai.h"
#include "../common/mtk-afe-platform-driver.h"
#include "../common/mtk-base-afe.h"
#include "mt8167-afe-clk.h"
#include "mt8167-afe-common.h"

static const struct snd_pcm_hardware mt8167_afe_hardware = {
	.info = SNDRV_PCM_INFO_MMAP |
		SNDRV_PCM_INFO_INTERLEAVED |
		SNDRV_PCM_INFO_MMAP_VALID,
	.formats = SNDRV_PCM_FMTBIT_S16_LE |
		   SNDRV_PCM_FMTBIT_S32_LE,
	.period_bytes_min = 256,
	.period_bytes_max = 4 * 48 * 1024,
	.periods_min = 2,
	.periods_max = 256,
	.buffer_bytes_max = 8 * 48 * 1024,
	.fifo_size = 0,
};

static int mt8167_afe_fs(struct snd_pcm_substream *substream, unsigned int rate)
{
	switch (rate) {
	case 8000:  return 0;
	case 11025: return 1;
	case 12000: return 2;
	case 16000: return 4;
	case 22050: return 5;
	case 24000: return 6;
	case 32000: return 8;
	case 44100: return 9;
	case 48000: return 10;
	default:    return 10;
	}
}

static int mt8167_afe_fs_timing(struct snd_pcm_substream *substream, unsigned int rate)
{
	return mt8167_afe_fs(substream, rate);
}

static const struct snd_soc_dapm_route mt8167_afe_pcm_routes[] = {
	{ "I2S Playback", NULL, "DL1" },
	{ "AWB", NULL, "DL1" },
	{ "TDM_IN", NULL, "TDM_IN Capture" },
};

static const struct snd_soc_dai_ops mt8167_afe_fe_dai_ops = {
	.startup   = mtk_afe_fe_startup,
	.shutdown  = mtk_afe_fe_shutdown,
	.hw_params = mtk_afe_fe_hw_params,
	.hw_free   = mtk_afe_fe_hw_free,
	.prepare   = mtk_afe_fe_prepare,
	.trigger   = mtk_afe_fe_trigger,
};

static struct snd_soc_dai_driver mt8167_memif_dai_driver[] = {
	{
		.name = "DL1",
		.id = MT8167_AFE_MEMIF_DL1,
		.playback = {
			.stream_name = "DL1",
			.channels_min = 1,
			.channels_max = 2,
			.rates = SNDRV_PCM_RATE_8000_48000,
			.formats = SNDRV_PCM_FMTBIT_S16_LE | SNDRV_PCM_FMTBIT_S32_LE,
		},
		.ops = &mt8167_afe_fe_dai_ops,
	},
	{
		.name = "DL2",
		.id = MT8167_AFE_MEMIF_DL2,
		.playback = {
			.stream_name = "DL2",
			.channels_min = 1,
			.channels_max = 2,
			.rates = SNDRV_PCM_RATE_8000_48000,
			.formats = SNDRV_PCM_FMTBIT_S16_LE | SNDRV_PCM_FMTBIT_S32_LE,
		},
		.ops = &mt8167_afe_fe_dai_ops,
	},
	{
		.name = "AWB",
		.id = MT8167_AFE_MEMIF_AWB,
		.capture = {
			.stream_name = "AWB",
			.channels_min = 1,
			.channels_max = 2,
			.rates = SNDRV_PCM_RATE_8000_48000,
			.formats = SNDRV_PCM_FMTBIT_S16_LE | SNDRV_PCM_FMTBIT_S32_LE,
		},
		.ops = &mt8167_afe_fe_dai_ops,
	},
	{
		.name = "VUL",
		.id = MT8167_AFE_MEMIF_VUL,
		.capture = {
			.stream_name = "VUL",
			.channels_min = 1,
			.channels_max = 2,
			.rates = SNDRV_PCM_RATE_8000_48000,
			.formats = SNDRV_PCM_FMTBIT_S16_LE | SNDRV_PCM_FMTBIT_S32_LE,
		},
		.ops = &mt8167_afe_fe_dai_ops,
	},
	{
		.name = "TDM_IN",
		.id = MT8167_AFE_MEMIF_TDM_IN,
		.capture = {
			.stream_name = "TDM_IN",
			.channels_min = 2,
			.channels_max = 2,
			.rates = SNDRV_PCM_RATE_16000 | SNDRV_PCM_RATE_48000,
			.formats = SNDRV_PCM_FMTBIT_S16_LE | SNDRV_PCM_FMTBIT_S32_LE,
		},
		.ops = &mt8167_afe_fe_dai_ops,
	},
};

static const struct mtk_base_memif_data memif_data[MT8167_AFE_MEMIF_NUM] = {
	[MT8167_AFE_MEMIF_DL1] = {
		.name = "DL1",
		.id = MT8167_AFE_MEMIF_DL1,
		.reg_ofs_base = AFE_DL1_BASE,
		.reg_ofs_cur = AFE_DL1_CUR,
		.reg_ofs_end = AFE_DL1_END,
		.fs_reg = AFE_DAC_CON1,
		.fs_shift = 0,
		.fs_maskbit = 0xf,
		.mono_reg = AFE_DAC_CON1,
		.mono_shift = 21,
		.enable_reg = AFE_DAC_CON0,
		.enable_shift = 1,
		.hd_reg = AFE_MEMIF_MSB,
		.hd_shift = 0,
		.pbuf_reg = AFE_MEMIF_PBUF_SIZE,
		.pbuf_mask = 0x3,
		.pbuf_shift = 16,
	},
	[MT8167_AFE_MEMIF_DL2] = {
		.name = "DL2",
		.id = MT8167_AFE_MEMIF_DL2,
		.reg_ofs_base = AFE_DL2_BASE,
		.reg_ofs_cur = AFE_DL2_CUR,
		.reg_ofs_end = AFE_DL2_END,
		.fs_reg = AFE_DAC_CON1,
		.fs_shift = 4,
		.fs_maskbit = 0xf,
		.mono_reg = AFE_DAC_CON1,
		.mono_shift = 22,
		.enable_reg = AFE_DAC_CON0,
		.enable_shift = 2,
		.hd_reg = AFE_MEMIF_MSB,
		.hd_shift = 2,
		.pbuf_reg = AFE_MEMIF_PBUF_SIZE,
		.pbuf_mask = 0x3,
		.pbuf_shift = 18,
	},
	[MT8167_AFE_MEMIF_AWB] = {
		.name = "AWB",
		.id = MT8167_AFE_MEMIF_AWB,
		.reg_ofs_base = AFE_AWB_BASE,
		.reg_ofs_cur = AFE_AWB_CUR,
		.reg_ofs_end = AFE_AWB_END,
		.fs_reg = AFE_DAC_CON1,
		.fs_shift = 12,
		.fs_maskbit = 0xf,
		.mono_reg = AFE_DAC_CON1,
		.mono_shift = 24,
		.enable_reg = AFE_DAC_CON0,
		.enable_shift = 6,
		.hd_reg = AFE_MEMIF_MSB,
		.hd_shift = 6,
	},
	[MT8167_AFE_MEMIF_VUL] = {
		.name = "VUL",
		.id = MT8167_AFE_MEMIF_VUL,
		.reg_ofs_base = AFE_VUL_BASE,
		.reg_ofs_cur = AFE_VUL_CUR,
		.reg_ofs_end = AFE_VUL_END,
		.fs_reg = AFE_DAC_CON1,
		.fs_shift = 16,
		.fs_maskbit = 0xf,
		.mono_reg = AFE_DAC_CON1,
		.mono_shift = 27,
		.enable_reg = AFE_DAC_CON0,
		.enable_shift = 3,
		.hd_reg = AFE_MEMIF_MSB,
		.hd_shift = 8,
	},
	[MT8167_AFE_MEMIF_TDM_IN] = {
		.name = "TDM_IN",
		.id = MT8167_AFE_MEMIF_TDM_IN,
		.reg_ofs_base = AFE_HDMI_IN_2CH_BASE,
		.reg_ofs_cur = AFE_HDMI_IN_2CH_CUR,
		.reg_ofs_end = AFE_HDMI_IN_2CH_END,
		.fs_reg = -1,
		.mono_reg = AFE_HDMI_IN_2CH_CON0,
		.mono_shift = 1,
		.enable_reg = AFE_HDMI_IN_2CH_CON0,
		.enable_shift = 0,
		.hd_reg = AFE_MEMIF_MSB,
		.hd_shift = 12,
	},
};

static const struct mtk_base_irq_data irq_data[MT8167_AFE_IRQ_NUM] = {
	[MT8167_AFE_IRQ1] = {
		.id = MT8167_AFE_IRQ1,
		.irq_cnt_reg = AFE_IRQ_MCU_CNT1,
		.irq_cnt_shift = 0,
		.irq_cnt_maskbit = 0x3ffff,
		.irq_fs_reg = AFE_IRQ_MCU_CON,
		.irq_fs_shift = 4,
		.irq_fs_maskbit = 0xf,
		.irq_en_reg = AFE_IRQ_MCU_CON,
		.irq_en_shift = 0,
		.irq_clr_reg = AFE_IRQ_MCU_CLR,
		.irq_clr_shift = 0,
	},
	[MT8167_AFE_IRQ2] = {
		.id = MT8167_AFE_IRQ2,
		.irq_cnt_reg = AFE_IRQ_MCU_CNT2,
		.irq_cnt_shift = 0,
		.irq_cnt_maskbit = 0x3ffff,
		.irq_fs_reg = AFE_IRQ_MCU_CON,
		.irq_fs_shift = 8,
		.irq_fs_maskbit = 0xf,
		.irq_en_reg = AFE_IRQ_MCU_CON,
		.irq_en_shift = 1,
		.irq_clr_reg = AFE_IRQ_MCU_CLR,
		.irq_clr_shift = 1,
	},
	[MT8167_AFE_IRQ3] = {
		.id = MT8167_AFE_IRQ3,
		.irq_cnt_reg = AFE_IRQ_MCU_CNT1,
		.irq_cnt_shift = 20,
		.irq_cnt_maskbit = 0x3ffff,
		.irq_fs_reg = AFE_IRQ_MCU_CON,
		.irq_fs_shift = 16,
		.irq_fs_maskbit = 0xf,
		.irq_en_reg = AFE_IRQ_MCU_CON,
		.irq_en_shift = 2,
		.irq_clr_reg = AFE_IRQ_MCU_CLR,
		.irq_clr_shift = 2,
	},
	[MT8167_AFE_IRQ7] = {
		.id = MT8167_AFE_IRQ7,
		.irq_cnt_reg = AFE_IRQ_MCU_CNT7,
		.irq_cnt_shift = 0,
		.irq_cnt_maskbit = 0x3ffff,
		.irq_fs_reg = AFE_IRQ_MCU_CON,
		.irq_fs_shift = 24,
		.irq_fs_maskbit = 0xf,
		.irq_en_reg = AFE_IRQ_MCU_CON,
		.irq_en_shift = 14,
		.irq_clr_reg = AFE_IRQ_MCU_CLR,
		.irq_clr_shift = 6,
	},
	[MT8167_AFE_IRQ10] = {
		.id = MT8167_AFE_IRQ10,
		.irq_cnt_reg = AFE_IRQ_MCU_CNT10,
		.irq_cnt_shift = 0,
		.irq_cnt_maskbit = 0x3ffff,
		.irq_fs_reg = -1,
		.irq_en_reg = AFE_IRQ_MCU_CON2,
		.irq_en_shift = 4,
		.irq_clr_reg = AFE_IRQ_MCU_CLR,
		.irq_clr_shift = 9,
	},
};

static irqreturn_t mt8167_afe_irq_handler(int irq, void *dev_id)
{
	struct mtk_base_afe *afe = dev_id;
	unsigned int status = 0;
	int i;

	regmap_read(afe->regmap, AFE_IRQ_MCU_STATUS, &status);
	regmap_write(afe->regmap, AFE_IRQ_MCU_CLR, status);

	for (i = 0; i < MT8167_AFE_MEMIF_NUM; i++) {
		struct mtk_base_afe_memif *memif = &afe->memif[i];

		if (memif->substream && memif->irq_usage >= 0) {
			struct mtk_base_afe_irq *mirq = &afe->irqs[memif->irq_usage];

			if (status & (1U << mirq->irq_data->irq_clr_shift))
				snd_pcm_period_elapsed(memif->substream);
		}
	}
	return IRQ_HANDLED;
}

static int mt8167_afe_runtime_suspend(struct device *dev)
{
	struct mtk_base_afe *afe = dev_get_drvdata(dev);

	mt8167_afe_disable_clock(afe);
	return 0;
}

static int mt8167_afe_runtime_resume(struct device *dev)
{
	struct mtk_base_afe *afe = dev_get_drvdata(dev);

	return mt8167_afe_enable_clock(afe);
}

static const struct regmap_config mt8167_afe_regmap_config = {
	.reg_bits = 32,
	.reg_stride = 4,
	.val_bits = 32,
	.max_register = MAX_REGISTER,
	.cache_type = REGCACHE_NONE,
};

static const struct snd_soc_component_driver mt8167_afe_component = {
	.name = "mt8167-afe-pcm",
	.pcm_construct = mtk_afe_pcm_new,
	.pointer = mtk_afe_pcm_pointer,
	.dapm_routes = mt8167_afe_pcm_routes,
	.num_dapm_routes = ARRAY_SIZE(mt8167_afe_pcm_routes),
};

static int mt8167_afe_pcm_dev_probe(struct platform_device *pdev)
{
	struct mtk_base_afe *afe;
	struct mt8167_afe_private *priv;
	int irq_id, ret, i;

	afe = devm_kzalloc(&pdev->dev, sizeof(*afe), GFP_KERNEL);
	if (!afe)
		return -ENOMEM;

	priv = devm_kzalloc(&pdev->dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	afe->dev = &pdev->dev;
	afe->platform_priv = priv;
	platform_set_drvdata(pdev, afe);

	afe->base_addr = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(afe->base_addr))
		return PTR_ERR(afe->base_addr);

	afe->regmap = devm_regmap_init_mmio(&pdev->dev, afe->base_addr,
					    &mt8167_afe_regmap_config);
	if (IS_ERR(afe->regmap))
		return PTR_ERR(afe->regmap);

	ret = mt8167_init_clock(afe);
	if (ret)
		return ret;

	afe->memif_size = MT8167_AFE_MEMIF_NUM;
	afe->memif = devm_kcalloc(&pdev->dev, afe->memif_size,
				  sizeof(*afe->memif), GFP_KERNEL);
	if (!afe->memif)
		return -ENOMEM;

	for (i = 0; i < afe->memif_size; i++) {
		afe->memif[i].data = &memif_data[i];
		afe->memif[i].irq_usage = -1;
	}
	afe->memif[MT8167_AFE_MEMIF_DL1].irq_usage = MT8167_AFE_IRQ1;
	afe->memif[MT8167_AFE_MEMIF_DL2].irq_usage = MT8167_AFE_IRQ7;
	afe->memif[MT8167_AFE_MEMIF_VUL].irq_usage = MT8167_AFE_IRQ2;
	afe->memif[MT8167_AFE_MEMIF_AWB].irq_usage = MT8167_AFE_IRQ3;
	afe->memif[MT8167_AFE_MEMIF_TDM_IN].irq_usage = MT8167_AFE_IRQ10;

	afe->irqs_size = MT8167_AFE_IRQ_NUM;
	afe->irqs = devm_kcalloc(&pdev->dev, afe->irqs_size,
				 sizeof(*afe->irqs), GFP_KERNEL);
	if (!afe->irqs)
		return -ENOMEM;

	for (i = 0; i < afe->irqs_size; i++)
		afe->irqs[i].irq_data = &irq_data[i];

	afe->mtk_afe_hardware = &mt8167_afe_hardware;
	afe->memif_fs = mt8167_afe_fs;
	afe->irq_fs = mt8167_afe_fs_timing;
	afe->runtime_resume = mt8167_afe_runtime_resume;
	afe->runtime_suspend = mt8167_afe_runtime_suspend;

	irq_id = platform_get_irq(pdev, 0);
	if (irq_id < 0)
		return irq_id;

	ret = devm_request_irq(&pdev->dev, irq_id, mt8167_afe_irq_handler,
			       IRQF_TRIGGER_NONE, "mt8167-afe-irq", afe);
	if (ret)
		return ret;

	INIT_LIST_HEAD(&afe->sub_dais);
	ret = mt8167_dai_i2s_register(afe);
	if (ret)
		return ret;

	ret = mt8167_dai_tdm_in_register(afe);
	if (ret)
		return ret;

	ret = mtk_afe_combine_sub_dai(afe);
	if (ret)
		return ret;

	pm_runtime_enable(&pdev->dev);
	return devm_snd_soc_register_component(&pdev->dev,
					       &mt8167_afe_component,
					       mt8167_memif_dai_driver,
					       ARRAY_SIZE(mt8167_memif_dai_driver));
}

static void mt8167_afe_pcm_dev_remove(struct platform_device *pdev)
{
	pm_runtime_disable(&pdev->dev);
}

static const struct dev_pm_ops mt8167_afe_pm_ops = {
	SET_RUNTIME_PM_OPS(mt8167_afe_runtime_suspend,
			   mt8167_afe_runtime_resume, NULL)
};

static const struct of_device_id mt8167_afe_pcm_dt_match[] = {
	{ .compatible = "mediatek,mt8167-afe-pcm", },
	{ }
};
MODULE_DEVICE_TABLE(of, mt8167_afe_pcm_dt_match);

static struct platform_driver mt8167_afe_pcm_driver = {
	.driver = {
		.name = "mt8167-afe-pcm",
		.of_match_table = mt8167_afe_pcm_dt_match,
		.pm = &mt8167_afe_pm_ops,
	},
	.probe = mt8167_afe_pcm_dev_probe,
	.remove = mt8167_afe_pcm_dev_remove,
};
module_platform_driver(mt8167_afe_pcm_driver);

MODULE_DESCRIPTION("MediaTek MT8167 AFE PCM Driver");
MODULE_LICENSE("GPL");
