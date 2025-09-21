/*
 * Copyright (c) 2016 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/uart.h>

/* 1000 msec = 1 sec */
#define SLEEP_TIME_MS   1000

/* The devicetree node identifier for the "led0" alias. */
#define FIVEVOLTEN DT_ALIAS(fivevoltboost)

#define UART0_NODE DT_NODELABEL(uart0)
#define UART1_NODE DT_NODELABEL(uart1)

static const uint8_t hello0[] = "Hello from UART0\r\n";
static const uint8_t hello1[] = "Hello from UART1\r\n";

/*
 * A build error on this line means your board is unsupported.
 * See the sample documentation for information on how to fix this.
 */
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(FIVEVOLTEN, gpios);
static const struct device *uart0, *uart1;

static void uart_cb(const struct device *dev, struct uart_event *evt, void *user_data)
{
    /* Handle UART_RX_RDY, UART_RX_DISABLED, UART_TX_DONE, etc. */
    ARG_UNUSED(dev); ARG_UNUSED(user_data); ARG_UNUSED(evt);
}

void SetupUart(){
	uart0 = DEVICE_DT_GET(UART0_NODE);
    uart1 = DEVICE_DT_GET(UART1_NODE);

    if (!device_is_ready(uart0) || !device_is_ready(uart1)) {
        printf("UARTs not ready\n");
        return;
    }

    /* Async mode example */
    static uint8_t rx0_buf[64], rx1_buf[64];
    uart_callback_set(uart0, uart_cb, NULL);
    uart_callback_set(uart1, uart_cb, NULL);
    uart_rx_enable(uart0, rx0_buf, sizeof(rx0_buf), 50); // 50 ms timeout
    uart_rx_enable(uart1, rx1_buf, sizeof(rx1_buf), 50);

    /* Transmit something */

    uart_tx(uart0, hello0, sizeof(hello0)-1, SYS_FOREVER_MS);
    uart_tx(uart1, hello1, sizeof(hello1)-1, SYS_FOREVER_MS);
}

int main(void)
{
	SetupUart();
	int ret;
	bool led_state = true;

	if (!gpio_is_ready_dt(&led)) {
		return 0;
	}

	ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		return 0;
	}

	while (1) {
		ret = gpio_pin_toggle_dt(&led);
		if (ret < 0) {
			return 0;
		}

		led_state = !led_state;
		printf("LED state: %s\n", led_state ? "ON" : "OFF");
		k_msleep(SLEEP_TIME_MS);
		uart_tx(uart0, hello0, sizeof(hello0)-1, SYS_FOREVER_MS);
    	uart_tx(uart1, hello1, sizeof(hello1)-1, SYS_FOREVER_MS);
	}
	return 0;
}
