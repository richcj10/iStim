#ifndef BSP_PWM_H
#define BSP_PWM_H

#include <stdint.h>

// ---- PWM Channel Definitions ----
typedef enum {
    PWM_CHANNEL_BACKLIGHT = 0,      // PWM0: Display backlight on P0.03
    PWM_CHANNEL_BUTTON_BL_2 = 1,    // PWM1: Button backlight 2 on P0.02
    PWM_CHANNEL_BUTTON_BL_1 = 2,    // PWM2: Button backlight 1 on P1.01
    PWM_CHANNEL_COUNT = 3
} pwm_channel_t;

// ---- Function Prototypes ----

/**
 * Initialize all PWM channels
 * Must be called once before using any PWM functions
 * @return 0 on success, negative error code on failure
 */
int InitPWM(void);

/**
 * Set PWM brightness for a specific channel
 * @param channel PWM channel to control (pwm_channel_t)
 * @param brightness Brightness level 0-100 (0=off, 100=full brightness)
 * @return 0 on success, negative error code on failure
 */
int SetPWMBrightness(pwm_channel_t channel, uint8_t brightness);

/**
 * Get current PWM brightness for a specific channel
 * @param channel PWM channel to query (pwm_channel_t)
 * @return Current brightness 0-100, negative on error
 */
int GetPWMBrightness(pwm_channel_t channel);

/**
 * Set backlight brightness (convenience function)
 * Equivalent to: SetPWMBrightness(PWM_CHANNEL_BACKLIGHT, brightness)
 * @param brightness Brightness level 0-100
 * @return 0 on success, negative error code on failure
 */
int SetBacklightBrightness(uint8_t brightness);

/**
 * Set button backlight 1 brightness (convenience function)
 * Equivalent to: SetPWMBrightness(PWM_CHANNEL_BUTTON_BL_1, brightness)
 * @param brightness Brightness level 0-100
 * @return 0 on success, negative error code on failure
 */
int SetButtonBL1Brightness(uint8_t brightness);

/**
 * Set button backlight 2 brightness (convenience function)
 * Equivalent to: SetPWMBrightness(PWM_CHANNEL_BUTTON_BL_2, brightness)
 * @param brightness Brightness level 0-100
 * @return 0 on success, negative error code on failure
 */
int SetButtonBL2Brightness(uint8_t brightness);

#endif // BSP_PWM_H
