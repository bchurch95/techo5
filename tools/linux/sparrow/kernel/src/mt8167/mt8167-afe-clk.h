/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _MT8167_AFE_CLK_H_
#define _MT8167_AFE_CLK_H_

struct mtk_base_afe;

int mt8167_init_clock(struct mtk_base_afe *afe);
int mt8167_afe_enable_clock(struct mtk_base_afe *afe);
void mt8167_afe_disable_clock(struct mtk_base_afe *afe);
int mt8167_afe_set_apll_rate(struct mtk_base_afe *afe, unsigned int rate,
			     int clk_div_id, int clk_sel_id, unsigned int mclk);

#endif
