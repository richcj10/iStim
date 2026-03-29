#include "UART.h"
#include <zephyr/kernel.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>

static const uint8_t hello0[] = "Hello from UART0\r\n";

#define UART0_NODE DT_CHOSEN(zephyr_console)

static const struct device *uart0;

static void uart_cb(const struct device *dev, struct uart_event *evt, void *user_data)
{
    /* Handle UART_RX_RDY, UART_RX_DISABLED, UART_TX_DONE, etc. */
    ARG_UNUSED(dev); ARG_UNUSED(user_data); ARG_UNUSED(evt);
}

void SetupUart(){
	uart0 = DEVICE_DT_GET(UART0_NODE);

    if (!device_is_ready(uart0)) {
        printf("UART not ready\n");
        return;
    }

    /* Async mode example */
    static uint8_t rx0_buf[64];
    uart_callback_set(uart0, uart_cb, NULL);
    uart_rx_enable(uart0, rx0_buf, sizeof(rx0_buf), 50); // 50 ms timeout

    /* Transmit something */
    uart_tx(uart0, hello0, sizeof(hello0)-1, SYS_FOREVER_MS);
}

void SendData(){
    /* Example function to send data */
    uart_tx(uart0, hello0, sizeof(hello0)-1, SYS_FOREVER_MS);
}

