/* SPDX-License-Identifier: GPL-2.0 */
/*
 * MT8167 AFE register definitions (shared register generation with MT8365).
 */
#ifndef _MT8167_REG_H_
#define _MT8167_REG_H_

#define AUDIO_TOP_CON0			0x0000
#define AUDIO_TOP_CON1			0x0004
#define AUDIO_TOP_CON3			0x000c
#define AFE_DAC_CON0			0x0010
#define AFE_DAC_CON1			0x0014
#define AFE_I2S_CON			0x0018
#define AFE_I2S_CON1			0x0034
#define AFE_I2S_CON2			0x0038
#define AFE_I2S_CON3			0x004c
#define AFE_CONN1			0x0024
#define AFE_CONN2			0x0028
#define AFE_CONN3			0x002c
#define AFE_CONN4			0x0030
#define AFE_CONN_24BIT			0x006c
#define AFE_CONN_TDMIN_CON		0x039c

#define AFE_DL1_BASE			0x0040
#define AFE_DL1_CUR			0x0044
#define AFE_DL1_END			0x0048
#define AFE_DL2_BASE			0x0050
#define AFE_DL2_CUR			0x0054
#define AFE_DL2_END			0x0058
#define AFE_AWB_BASE			0x0070
#define AFE_AWB_END			0x0078
#define AFE_AWB_CUR			0x007c
#define AFE_VUL_BASE			0x0080
#define AFE_VUL_END			0x0088
#define AFE_VUL_CUR			0x008c
#define AFE_HDMI_IN_2CH_BASE		0x09c0
#define AFE_HDMI_IN_2CH_CUR		0x09c4
#define AFE_HDMI_IN_2CH_END		0x09c8
#define AFE_HDMI_IN_2CH_CON0		0x09cc

#define AFE_MEMIF_MSB			0x00cc
#define AFE_MEMIF_PBUF_SIZE		0x03d8

#define AFE_IRQ_MCU_CON			0x03a0
#define AFE_IRQ_MCU_STATUS		0x03a4
#define AFE_IRQ_MCU_CLR			0x03a8
#define AFE_IRQ_MCU_CNT1		0x03ac
#define AFE_IRQ_MCU_CNT2		0x03b0
#define AFE_IRQ_MCU_EN			0x03b4
#define AFE_IRQ_MCU_CNT7		0x03dc
#define AFE_IRQ_MCU_CNT10		0x08dc
#define AFE_IRQ_MCU_CON2		0x03f8

#define AFE_APLL1_TUNER_CFG		0x03f0
#define AFE_APLL2_TUNER_CFG		0x03f4

#define AFE_TDM_IN_CON1			0x0588
#define AFE_TDM_IN_CON2			0x058c

#define MAX_REGISTER			0x09e0

/* AUDIO_TOP_CON0 bits */
#define AUD_TCON0_PDN_AFE		BIT(2)
#define AUD_TCON0_PDN_I2S		BIT(6)
#define AUD_TCON0_PDN_22M		BIT(8)
#define AUD_TCON0_PDN_24M		BIT(9)
#define AUD_TCON0_PDN_APLL2_TUNER	BIT(18)
#define AUD_TCON0_PDN_APLL_TUNER	BIT(19)
#define AUD_TCON0_PDN_TDM_IN		BIT(21)

#endif
