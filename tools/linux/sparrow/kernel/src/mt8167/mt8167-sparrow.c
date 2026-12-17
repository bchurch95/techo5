// SPDX-License-Identifier: GPL-2.0
/*
 * ASoC machine driver for Lenovo Smart Clock (CD-24501F / sparrow):
 *   - Speaker: DL1 -> I2S -> TI TAS5805M (I2C-2 @ 0x2c)
 *   - Mics:    TDM_IN -> TI TLV320ADC3101 (I2C-1 @ 0x1b)
 *   - EchoRef: AWB <- DL1 loopback
 */

#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <sound/soc.h>
#include <sound/pcm_params.h>

SND_SOC_DAILINK_DEFS(dl1,
	DAILINK_COMP_ARRAY(COMP_CPU("DL1")),
	DAILINK_COMP_ARRAY(COMP_DUMMY()),
	DAILINK_COMP_ARRAY(COMP_EMPTY()));

SND_SOC_DAILINK_DEFS(awb,
	DAILINK_COMP_ARRAY(COMP_CPU("AWB")),
	DAILINK_COMP_ARRAY(COMP_DUMMY()),
	DAILINK_COMP_ARRAY(COMP_EMPTY()));

SND_SOC_DAILINK_DEFS(tdm_in,
	DAILINK_COMP_ARRAY(COMP_CPU("TDM_IN")),
	DAILINK_COMP_ARRAY(COMP_DUMMY()),
	DAILINK_COMP_ARRAY(COMP_EMPTY()));

SND_SOC_DAILINK_DEFS(i2s_be,
	DAILINK_COMP_ARRAY(COMP_CPU("I2S")),
	DAILINK_COMP_ARRAY(COMP_CODEC(NULL, "tas5805m-amplifier")),
	DAILINK_COMP_ARRAY(COMP_EMPTY()));

SND_SOC_DAILINK_DEFS(tdm_in_be,
	DAILINK_COMP_ARRAY(COMP_CPU("TDM_IN")),
	DAILINK_COMP_ARRAY(COMP_CODEC(NULL, "tlv320adc3xxx-codec")),
	DAILINK_COMP_ARRAY(COMP_EMPTY()));

static struct snd_soc_dai_link mt8167_sparrow_dai_links[] = {
	{
		.name = "DL1_FE",
		.stream_name = "DL1 Playback",
		.trigger = { SND_SOC_DPCM_TRIGGER_POST, SND_SOC_DPCM_TRIGGER_POST },
		.dynamic = 1,
		.playback_only = true,
		SND_SOC_DAILINK_REG(dl1),
	},
	{
		.name = "AWB_FE",
		.stream_name = "AWB EchoRef",
		.trigger = { SND_SOC_DPCM_TRIGGER_POST, SND_SOC_DPCM_TRIGGER_POST },
		.dynamic = 1,
		.capture_only = true,
		SND_SOC_DAILINK_REG(awb),
	},
	{
		.name = "TDM_IN_FE",
		.stream_name = "TDM_IN Capture",
		.trigger = { SND_SOC_DPCM_TRIGGER_POST, SND_SOC_DPCM_TRIGGER_POST },
		.dynamic = 1,
		.capture_only = true,
		SND_SOC_DAILINK_REG(tdm_in),
	},
	{
		.name = "I2S_TAS5805M",
		.dai_fmt = SND_SOC_DAIFMT_I2S | SND_SOC_DAIFMT_NB_NF |
			   SND_SOC_DAIFMT_CBC_CFC,
		.no_pcm = 1,
		.playback_only = true,
		SND_SOC_DAILINK_REG(i2s_be),
	},
	{
		.name = "TDM_IN_ADC3101",
		.dai_fmt = SND_SOC_DAIFMT_LEFT_J | SND_SOC_DAIFMT_IB_IF |
			   SND_SOC_DAIFMT_CBC_CFC,
		.no_pcm = 1,
		.capture_only = true,
		SND_SOC_DAILINK_REG(tdm_in_be),
	},
};

static struct snd_soc_card mt8167_sparrow_card = {
	.name = "mt8167-sparrow",
	.owner = THIS_MODULE,
	.dai_link = mt8167_sparrow_dai_links,
	.num_links = ARRAY_SIZE(mt8167_sparrow_dai_links),
};

static int mt8167_sparrow_probe(struct platform_device *pdev)
{
	struct snd_soc_card *card = &mt8167_sparrow_card;
	struct device_node *platform_node, *amp_node, *adc_node;
	struct snd_soc_dai_link *link;
	int i;

	platform_node = of_parse_phandle(pdev->dev.of_node, "mediatek,platform", 0);
	if (!platform_node)
		return -EINVAL;

	amp_node = of_parse_phandle(pdev->dev.of_node, "audio-amp", 0);
	adc_node = of_parse_phandle(pdev->dev.of_node, "audio-adc", 0);
	if (!amp_node || !adc_node) {
		of_node_put(platform_node);
		of_node_put(amp_node);
		of_node_put(adc_node);
		return -EINVAL;
	}

	for_each_card_prelinks(card, i, link) {
		if (!link->platforms->name)
			link->platforms->of_node = platform_node;
		if (!strcmp(link->name, "I2S_TAS5805M"))
			link->codecs->of_node = amp_node;
		else if (!strcmp(link->name, "TDM_IN_ADC3101"))
			link->codecs->of_node = adc_node;
	}

	card->dev = &pdev->dev;
	return devm_snd_soc_register_card(&pdev->dev, card);
}

static const struct of_device_id mt8167_sparrow_dt_match[] = {
	{ .compatible = "lenovo,sparrow-sound", },
	{ }
};
MODULE_DEVICE_TABLE(of, mt8167_sparrow_dt_match);

static struct platform_driver mt8167_sparrow_driver = {
	.driver = {
		.name = "mt8167-sparrow",
		.of_match_table = mt8167_sparrow_dt_match,
	},
	.probe = mt8167_sparrow_probe,
};
module_platform_driver(mt8167_sparrow_driver);

MODULE_DESCRIPTION("ASoC Machine Driver for Lenovo Smart Clock (sparrow)");
MODULE_LICENSE("GPL");
