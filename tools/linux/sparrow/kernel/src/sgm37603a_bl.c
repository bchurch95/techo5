// SPDX-License-Identifier: GPL-2.0
/*
 * Backlight driver for SG Micro SGM37603A I2C WLED driver.
 */

#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/module.h>

#define SGM37603A_BL_EN		0x10
#define SGM37603A_DEV_CTRL	0x11
#define SGM37603A_BRT_LSB	0x19
#define SGM37603A_BRT_MSB	0x1A
#define SGM37603A_MAX_BRT	255

struct sgm37603a_bl {
	struct i2c_client *client;
	struct gpio_desc *enable_gpio;
};

static int sgm37603a_update_status(struct backlight_device *bl)
{
	struct sgm37603a_bl *drv = bl_get_data(bl);
	int brightness = backlight_get_brightness(bl);
	int ret;

	if (brightness <= 0) {
		ret = i2c_smbus_write_byte_data(drv->client, SGM37603A_BL_EN, 0x00);
		if (drv->enable_gpio)
			gpiod_set_value_cansleep(drv->enable_gpio, 0);
		return ret;
	}

	if (drv->enable_gpio) {
		gpiod_set_value_cansleep(drv->enable_gpio, 1);
		msleep(20);
	}
	ret = i2c_smbus_write_byte_data(drv->client, SGM37603A_DEV_CTRL, 0x05);
	if (ret < 0)
		return ret;
	ret = i2c_smbus_write_byte_data(drv->client, SGM37603A_BRT_LSB, 0x00);
	if (ret < 0)
		return ret;
	ret = i2c_smbus_write_byte_data(drv->client, SGM37603A_BRT_MSB,
					brightness & 0xff);
	if (ret < 0)
		return ret;
	return i2c_smbus_write_byte_data(drv->client, SGM37603A_BL_EN, 0x01);
}

static const struct backlight_ops sgm37603a_ops = {
	.options = BL_CORE_SUSPENDRESUME,
	.update_status = sgm37603a_update_status,
};

static int sgm37603a_probe(struct i2c_client *client)
{
	struct backlight_properties props = {
		.type = BACKLIGHT_RAW,
		.max_brightness = SGM37603A_MAX_BRT,
		.brightness = 128,
	};
	struct sgm37603a_bl *drv;
	struct backlight_device *bl;

	drv = devm_kzalloc(&client->dev, sizeof(*drv), GFP_KERNEL);
	if (!drv)
		return -ENOMEM;

	drv->client = client;
	drv->enable_gpio = devm_gpiod_get_optional(&client->dev, "enable",
						   GPIOD_OUT_HIGH);
	if (IS_ERR(drv->enable_gpio))
		return PTR_ERR(drv->enable_gpio);

	bl = devm_backlight_device_register(&client->dev, "lcd-backlight",
					    &client->dev, drv, &sgm37603a_ops,
					    &props);
	if (IS_ERR(bl))
		return PTR_ERR(bl);

	backlight_update_status(bl);
	return 0;
}

static const struct of_device_id sgm37603a_of_match[] = {
	{ .compatible = "sgm,sgm37603a" },
	{ }
};
MODULE_DEVICE_TABLE(of, sgm37603a_of_match);

static const struct i2c_device_id sgm37603a_id[] = {
	{ "sgm37603a" },
	{ }
};
MODULE_DEVICE_TABLE(i2c, sgm37603a_id);

static struct i2c_driver sgm37603a_driver = {
	.driver = {
		.name = "sgm37603a",
		.of_match_table = sgm37603a_of_match,
	},
	.probe = sgm37603a_probe,
	.id_table = sgm37603a_id,
};
module_i2c_driver(sgm37603a_driver);

MODULE_DESCRIPTION("SGM37603A I2C Backlight Driver");
MODULE_LICENSE("GPL");
