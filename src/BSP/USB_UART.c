#include "USB_UART.h"
#include <zephyr/kernel.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/usb/class/usb_cdc.h>
#include <stdio.h>
#include <string.h>

#define CDC_ACM_NODE DT_NODELABEL(cdc_acm_uart)

static const struct device *cdc_acm_dev = NULL;
static volatile int usb_ready = 0;

/**
 * USB device status callback
 */
static void usb_status_callback(enum usb_dc_status_code cb_status, const uint8_t *param)
{
    switch (cb_status) {
        case USB_DC_CONNECTED:
            printf("[USB] Device connected\n");
            break;
        case USB_DC_DISCONNECTED:
            printf("[USB] Device disconnected\n");
            usb_ready = 0;
            break;
        case USB_DC_CONFIGURED:
            printf("[USB] Device configured\n");
            usb_ready = 1;
            break;
        case USB_DC_SUSPEND:
            printf("[USB] Device suspended\n");
            break;
        case USB_DC_RESUME:
            printf("[USB] Device resumed\n");
            break;
        case USB_DC_ERROR:
            printf("[USB] Device error\n");
            break;
        case USB_DC_INTERFACE:
            printf("[USB] Interface event\n");
            break;
        case USB_DC_SET_HALT:
            printf("[USB] Set halt\n");
            break;
        case USB_DC_CLEAR_HALT:
            printf("[USB] Clear halt\n");
            break;
        default:
            printf("[USB] Unknown status: %d\n", cb_status);
            break;
    }
}

int InitUSBUART(void)
{
    int ret;
    
    printf("[USB] Initializing USB CDC ACM...\n");
    
    cdc_acm_dev = DEVICE_DT_GET(CDC_ACM_NODE);
    
    if (!device_is_ready(cdc_acm_dev)) {
        printf("[USB] ERROR: CDC ACM device not ready\n");
        return -1;
    }
    
    printf("[USB] CDC ACM device ready\n");
    
    /* Enable USB device with status callback */
    ret = usb_enable(usb_status_callback);
    if (ret != 0) {
        printf("[USB] ERROR: Failed to enable USB, ret=%d\n", ret);
        return ret;
    }
    
    printf("[USB] Waiting for USB enumeration...\n");
    
    /* Wait up to 5 seconds for enumeration */
    int timeout = 50;  /* 50 x 100ms = 5 seconds */
    while (!usb_ready && timeout > 0) {
        k_msleep(100);
        timeout--;
    }
    
    if (!usb_ready) {
        printf("[USB] WARNING: USB timeout (device may still work)\n");
        return 0;  /* Continue anyway */
    }
    
    printf("[USB] USB enumeration complete\n");
    return 0;
}

int SendUSBData(const uint8_t *data, uint16_t len)
{
    int ret;
    
    if (!cdc_acm_dev) {
        return -1;  /* Not initialized */
    }
    
    if (!device_is_ready(cdc_acm_dev)) {
        return -2;  /* Device not ready */
    }
    
    ret = uart_tx(cdc_acm_dev, data, len, SYS_FOREVER_MS);
    
    return ret;
}

int SendUSBString(const char *str)
{
    if (!str) {
        return -1;
    }
    
    uint16_t len = strlen(str);
    return SendUSBData((const uint8_t *)str, len);
}

int IsUSBReady(void)
{
    if (!cdc_acm_dev) {
        return 0;
    }
    
    if (!device_is_ready(cdc_acm_dev)) {
        return 0;
    }
    
    return usb_ready ? 1 : 0;
}
