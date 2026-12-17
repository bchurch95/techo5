// SPDX-License-Identifier: GPL-2.0
/*
 * MT8167 TDM-IN BE DAI (TLV320ADC3101 2-mic capture, 256fs MCLK, LEFT_J/IB_IF).
 */

#include <linux/regmap.h>
#include <sound/pcm_params.h>
#include <sound/soc.h>
#include "mt8167-afe-common.h"
#include "mt8167-afe-clk.h"

static int mt8167_tdm_in_hw_params(struct snd_pcm_substream *substream,
				   struct snd_pcm_hw_params *params,
				   struct snd_soc_dai *dai)
{
	struct mtk_base_afe *afe = snd_soc_dai_get_drvdata(dai);
	unsigned int rate = params_rate(params);
	unsigned int bck = rate * 64; /* 2ch x 32-bit slot */
	unsigned int mclk = rate * 256;
	int ret;

	ret = mt8167_afe_set_apll_rate(afe, rate, MT8167_CLK_APLL12_DIV5,
				       MT8167_CLK_I2S5_M_SEL, mclk);
	if (ret)
		return ret;

	ret = mt8167_afe_set_apll_rate(afe, rate, MT8167_CLK_APLL12_DIV5B,
				       MT8167_CLK_I2S5_M_SEL, bck);
	if (ret)
		return ret;

	/* Left-justified / inverted BCK, 32-bit slot, 2ch TDM-IN */
	regmap_write(afe->regmap, AFE_TDM_IN_CON1, 0x00023102);
	regmap_write(afe->regmap, AFE_CONN_TDMIN_CON, 0x00000000);
	return 0;
}

static int mt8167_tdm_in_trigger(struct snd_pcm_substream *substream, int cmd,
				 struct snd_soc_dai *dai)
{
	struct mtk_base_afe *afe = snd_soc_dai_get_drvdata(dai);

	switch (cmd) {
	case SNDRV_PCM_TRIGGER_START:
	case SNDRV_PCM_TRIGGER_RESUME:
		regmap_update_bits(afe->regmap, AFE_TDM_IN_CON1, BIT(0), BIT(0));
		return 0;
	case SNDRV_PCM_TRIGGER_STOP:
	case SNDRV_PCM_TRIGGER_SUSPEND:
		regmap_update_bits(afe->regmap, AFE_TDM_IN_CON1, BIT(0), 0);
		return 0;
	default:
		return -EINVAL;
	}
}

static const struct snd_soc_dai_ops mt8167_tdm_in_ops = {
	.hw_params = mt8167_tdm_in_hw_params,
	.trigger   = mt8167_tdm_in_trigger,
};

static struct snd_soc_dai_driver mt8167_tdm_in_dais[] = {
	{
		.name = "TDM_IN",
		.id = MT8167_AFE_IO_TDM_IN,
		.capture = {
			.stream_name = "TDM_IN Capture",
			.channels_min = 2,
			.channels_max = 2,
			.rates = SNDRV_PCM_RATE_16000 | SNDRV_PCM_RATE_48000,
			.formats = SNDRV_PCM_FMTBIT_S16_LE | SNDRV_PCM_FMTBIT_S32_LE,
		},
		.ops = &mt8167_tdm_in_ops,
	},
};

int mt8167_dai_tdm_in_register(struct mtk_base_afe *afe)
{
	struct mtk_base_afe_dai *dai;

	dai = devm_kzalloc(afe->dev, sizeof(*dai), GFP_KERNEL);
	if (!dai)
		return -ENOMEM;

	list_add(&dai->list, &afe->sub_dais);
	dai->dai_drivers = mt8167_tdm_in_dais;
	dai->num_dai_drivers = ARRAY_SIZE(mt8167_tdm_in_dais);
	return 0;
}
