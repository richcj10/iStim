#include "UART.h"
#include <zephyr/kernel.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>

static const uint8_t hello0[] = "Hello from UART0\r\n";
static const uint8_t hello1[] = "Hello from UART1\r\n";

#define UART0_NODE DT_NODELABEL(uart0)
#define UART1_NODE DT_NODELABEL(uart1)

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

void SendData(){
    /* Example function to send data */
    const uint8_t msg0[] = "Data from UART0\r\n";
    const uint8_t msg1[] = "Data from UART1\r\n";
    uart_tx(uart0, msg0, sizeof(msg0)-1, SYS_FOREVER_MS);
    uart_tx(uart1, msg1, sizeof(msg1)-1, SYS_FOREVER_MS);
}

