#ifndef USB_UART_H
#define USB_UART_H

#include <stdint.h>

/**
 * Initialize USB CDC ACM device and wait for enumeration
 * @return 0 on success, negative error code on failure
 */
int InitUSBUART(void);

/**
 * Send data over USB CDC ACM
 * @param data Pointer to data buffer
 * @param len Number of bytes to send
 * @return Number of bytes sent, or negative error code
 */
int SendUSBData(const uint8_t *data, uint16_t len);

/**
 * Send string over USB CDC ACM (with newline)
 * @param str String to send
 * @return Number of bytes sent, or negative error code
 */
int SendUSBString(const char *str);

/**
 * Check if USB is connected and ready
 * @return 1 if ready, 0 if not ready
 */
int IsUSBReady(void);

#endif // USB_UART_H
