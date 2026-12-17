// SPDX-License-Identifier: GPL-2.0
/*
 * MT8167 I2S BE DAI (DL1 -> TAS5805M speaker amp).
 */

#include <linux/regmap.h>
#include <sound/pcm_params.h>
#include <sound/soc.h>
#include "mt8167-afe-common.h"
#include "mt8167-afe-clk.h"

static unsigned int mt8167_i2s_rate_idx(unsigned int rate)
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

static int mt8167_i2s_hw_params(struct snd_pcm_substream *substream,
				struct snd_pcm_hw_params *params,
				struct snd_soc_dai *dai)
{
	struct mtk_base_afe *afe = snd_soc_dai_get_drvdata(dai);
	unsigned int rate = params_rate(params);
	unsigned int wlen = (params_width(params) > 16) ? BIT(1) : 0;
	unsigned int con1 = (mt8167_i2s_rate_idx(rate) << 8) | wlen | BIT(3);
	int ret;

	ret = mt8167_afe_set_apll_rate(afe, rate, MT8167_CLK_APLL12_DIV1,
				       MT8167_CLK_I2S1_M_SEL, rate * 256);
	if (ret)
		return ret;

	regmap_update_bits(afe->regmap, AFE_I2S_CON1, 0x0f0b, con1);
	return 0;
}

static int mt8167_i2s_trigger(struct snd_pcm_substream *substream, int cmd,
			      struct snd_soc_dai *dai)
{
	struct mtk_base_afe *afe = snd_soc_dai_get_drvdata(dai);

	switch (cmd) {
	case SNDRV_PCM_TRIGGER_START:
	case SNDRV_PCM_TRIGGER_RESUME:
		regmap_update_bits(afe->regmap, AFE_I2S_CON1, BIT(0), BIT(0));
		return 0;
	case SNDRV_PCM_TRIGGER_STOP:
	case SNDRV_PCM_TRIGGER_SUSPEND:
		regmap_update_bits(afe->regmap, AFE_I2S_CON1, BIT(0), 0);
		return 0;
	default:
		return -EINVAL;
	}
}

static const struct snd_soc_dai_ops mt8167_i2s_ops = {
	.hw_params = mt8167_i2s_hw_params,
	.trigger   = mt8167_i2s_trigger,
};

static struct snd_soc_dai_driver mt8167_i2s_dais[] = {
	{
		.name = "I2S",
		.id = MT8167_AFE_IO_I2S,
		.playback = {
			.stream_name = "I2S Playback",
			.channels_min = 1,
			.channels_max = 2,
			.rates = SNDRV_PCM_RATE_8000_48000,
			.formats = SNDRV_PCM_FMTBIT_S16_LE | SNDRV_PCM_FMTBIT_S32_LE,
		},
		.ops = &mt8167_i2s_ops,
	},
};

int mt8167_dai_i2s_register(struct mtk_base_afe *afe)
{
	struct mtk_base_afe_dai *dai;

	dai = devm_kzalloc(afe->dev, sizeof(*dai), GFP_KERNEL);
	if (!dai)
		return -ENOMEM;

	list_add(&dai->list, &afe->sub_dais);
	dai->dai_drivers = mt8167_i2s_dais;
	dai->num_dai_drivers = ARRAY_SIZE(mt8167_i2s_dais);
	return 0;
}
