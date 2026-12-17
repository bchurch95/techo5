// SPDX-License-Identifier: GPL-2.0
/*
 * MT8167 AFE clock control (reusing upstream clk-mt8167 / clk-mt8167-aud).
 */

#include <linux/clk.h>
#include <linux/regmap.h>
#include "mt8167-afe-common.h"
#include "mt8167-afe-clk.h"

static const char * const mt8167_clk_names[MT8167_CLK_NUM] = {
	[MT8167_CLK_TOP_AUD]    = "top_pdn_audio",
	[MT8167_CLK_ENGEN1]     = "engen1",
	[MT8167_CLK_ENGEN2]     = "engen2",
	[MT8167_CLK_AUD1]       = "aud1",
	[MT8167_CLK_AUD2]       = "aud2",
	[MT8167_CLK_I2S1_M_SEL] = "i2s1_m_sel",
	[MT8167_CLK_I2S5_M_SEL] = "i2s5_m_sel",
	[MT8167_CLK_APLL12_DIV1]  = "apll12_div1",
	[MT8167_CLK_APLL12_DIV5]  = "apll12_div5",
	[MT8167_CLK_APLL12_DIV5B] = "apll12_div5b",
};

int mt8167_init_clock(struct mtk_base_afe *afe)
{
	struct mt8167_afe_private *priv = afe->platform_priv;
	int i;

	for (i = 0; i < MT8167_CLK_NUM; i++) {
		priv->clocks[i] = devm_clk_get(afe->dev, mt8167_clk_names[i]);
		if (IS_ERR(priv->clocks[i]))
			return dev_err_probe(afe->dev, PTR_ERR(priv->clocks[i]),
					     "failed to get clk %s\n",
					     mt8167_clk_names[i]);
	}
	return 0;
}

int mt8167_afe_enable_clock(struct mtk_base_afe *afe)
{
	struct mt8167_afe_private *priv = afe->platform_priv;
	int ret;

	ret = clk_prepare_enable(priv->clocks[MT8167_CLK_TOP_AUD]);
	if (ret)
		return ret;

	ret = clk_prepare_enable(priv->clocks[MT8167_CLK_ENGEN1]);
	if (ret)
		goto err_engen1;

	ret = clk_prepare_enable(priv->clocks[MT8167_CLK_ENGEN2]);
	if (ret)
		goto err_engen2;

	regmap_update_bits(afe->regmap, AUDIO_TOP_CON0,
			   AUD_TCON0_PDN_AFE | AUD_TCON0_PDN_I2S |
			   AUD_TCON0_PDN_22M | AUD_TCON0_PDN_24M |
			   AUD_TCON0_PDN_TDM_IN, 0);
	return 0;

err_engen2:
	clk_disable_unprepare(priv->clocks[MT8167_CLK_ENGEN1]);
err_engen1:
	clk_disable_unprepare(priv->clocks[MT8167_CLK_TOP_AUD]);
	return ret;
}

void mt8167_afe_disable_clock(struct mtk_base_afe *afe)
{
	struct mt8167_afe_private *priv = afe->platform_priv;

	regmap_update_bits(afe->regmap, AUDIO_TOP_CON0,
			   AUD_TCON0_PDN_AFE | AUD_TCON0_PDN_TDM_IN,
			   AUD_TCON0_PDN_AFE | AUD_TCON0_PDN_TDM_IN);
	clk_disable_unprepare(priv->clocks[MT8167_CLK_ENGEN2]);
	clk_disable_unprepare(priv->clocks[MT8167_CLK_ENGEN1]);
	clk_disable_unprepare(priv->clocks[MT8167_CLK_TOP_AUD]);
}

int mt8167_afe_set_apll_rate(struct mtk_base_afe *afe, unsigned int rate,
			     int clk_div_id, int clk_sel_id, unsigned int mclk)
{
	struct mt8167_afe_private *priv = afe->platform_priv;
	int apll_id = (rate % 8000 == 0) ? MT8167_CLK_AUD2 : MT8167_CLK_AUD1;
	int ret;

	ret = clk_set_parent(priv->clocks[clk_sel_id], priv->clocks[apll_id]);
	if (ret)
		return ret;

	if (mclk) {
		ret = clk_set_rate(priv->clocks[clk_div_id], mclk);
		if (ret)
			return ret;
	}
	return clk_prepare_enable(priv->clocks[clk_div_id]);
}
