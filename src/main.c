/*
 * Copyright (c) 2012-2014 Wind River Systems, Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/zbus/zbus.h>
#include <zephyr/drivers/gpio.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

#define LED0_NODE DT_ALIAS(led0)
#define SW0_NODE  DT_ALIAS(sw0)

const static struct gpio_dt_spec led0 = GPIO_DT_SPEC_GET(LED0_NODE, gpios);
const static struct gpio_dt_spec sw0 = GPIO_DT_SPEC_GET(SW0_NODE, gpios);

ZBUS_SUBSCRIBER_DEFINE(led_sub, 4);
ZBUS_MSG_SUBSCRIBER_DEFINE(logger_sub);

ZBUS_CHAN_DEFINE(tick_chn, bool, NULL, NULL, ZBUS_OBSERVERS(led_sub, logger_sub), ZBUS_MSG_INIT(false));


void thread_tick(void)
{
	while (1) {
		k_msleep(1000);
		bool tick = gpio_pin_get_dt(&sw0);
		zbus_chan_pub(&tick_chn, &tick, K_NO_WAIT);
	}
}

void thread_led(void)
{
	const struct zbus_channel *chan;

	while (1) {
		int ret = zbus_sub_wait(&led_sub, &chan, K_FOREVER);
		if (ret != 0) {
			LOG_ERR("Failed to wait for zbus channel (err %d)", ret);
			continue;
		}

		if (chan != &tick_chn) {
			continue;
		}

		bool msg;
		ret = zbus_chan_read(chan, &msg, K_FOREVER);
		if (ret != 0) {
			LOG_ERR("Failed to read zbus channel (err %d)", ret);
			continue;
		}

		if (!msg) {
			continue;
		}

		gpio_pin_set_dt(&led0, 1);

		k_msleep(50);

		gpio_pin_set_dt(&led0, 0);
	}
}

void thread_log(void)
{
	const struct zbus_channel *chan;
	bool msg;

	while (1)
	{
		zbus_sub_wait_msg(&logger_sub, &chan, &msg, K_FOREVER);

		if ((chan == &tick_chn) && msg) {

			LOG_INF("Msg value: %d", msg);
		}
	}
	
}

K_THREAD_DEFINE(thread_tid, 1024, thread_tick, NULL, NULL, NULL, 5, 0, 0);
K_THREAD_DEFINE(led_tid, 1024, thread_led, NULL, NULL, NULL, 5, 0, 0);
K_THREAD_DEFINE(log_tid, 1024, thread_log, NULL, NULL, NULL, 5, 0, 0);

int main(void)
{
	printf("Hello World! %s\n", CONFIG_BOARD_TARGET);

	if (!device_is_ready(led0.port)) {
		LOG_ERR("LED device %s is not ready", led0.port->name);
		return -ENODEV;
	}

	if (!device_is_ready(sw0.port)) {
		LOG_ERR("SW device %s is not ready", sw0.port->name);
		return -ENODEV;
	}

	int ret = gpio_pin_configure_dt(&led0, GPIO_OUTPUT_INACTIVE);

	if (ret < 0) {
		LOG_ERR("Failed to configure LED pin %d (err %d)", led0.pin, ret);
		return ret;
	}

	ret = gpio_pin_configure_dt(&sw0, GPIO_INPUT);

	if (ret < 0) {
		LOG_ERR("Failed to configure SW pin %d (err %d)", sw0.pin, ret);
		return ret;
	}

	return 0;
}
