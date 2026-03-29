#include "PWM.h"
#include <zephyr/drivers/pwm.h>
#include <zephyr/devicetree.h>
#include <stdio.h>

// ---- PWM Device Configuration ----
// Use PWM0 module which typically has 4 channels on nRF52
#define PWM0_NODE DT_NODELABEL(pwm0)

// PWM0 has 4 channels: use channels 0, 1, 2
static const struct device *pwm0_dev;

#define PWM0_CH_BACKLIGHT   0   // Backlight on PWM0 channel 0 (P0.03)
#define PWM0_CH_BUTTON_BL1  1   // Button BL1 on PWM0 channel 1 (P0.02)
#define PWM0_CH_BUTTON_BL2  2   // Button BL2 on PWM0 channel 2 (P1.01)

// PWM Parameters
#define PWM_FREQ_HZ           20000  // 20 kHz (reduces flicker, efficient)
#define PWM_PERIOD_US         (1000000 / PWM_FREQ_HZ)  // 50 microseconds

// PWM state tracking
static uint8_t pwm_brightness[PWM_CHANNEL_COUNT] = {100, 100, 100};
static bool pwm_initialized = false;

// ---- Helper Functions ----

static const char *channel_to_name(pwm_channel_t channel)
{
    switch (channel) {
        case PWM_CHANNEL_BACKLIGHT:     return "Display Backlight";
        case PWM_CHANNEL_BUTTON_BL_2:   return "Button BL 2";
        case PWM_CHANNEL_BUTTON_BL_1:   return "Button BL 1";
        default:                        return "Unknown";
    }
}

// ---- Public API Functions ----

int InitPWM(void)
{
    int ret;
    
    printf("PWM: Initializing PWM channels on PWM0...\n");
    
    // Get PWM0 device pointer
    pwm0_dev = DEVICE_DT_GET_OR_NULL(PWM0_NODE);
    
    if (!pwm0_dev || !device_is_ready(pwm0_dev)) {
        printf("PWM: PWM0 device not ready\n");
        return -ENODEV;
    }
    
    printf("PWM: PWM0 device is ready\n");
    
    // Mark as initialized BEFORE setting brightness so SetPWMBrightness() works
    pwm_initialized = true;
    
    // Set all channels to default brightness (100%)
    for (int i = 0; i < PWM_CHANNEL_COUNT; i++) {
        ret = SetPWMBrightness((pwm_channel_t)i, 100);
        if (ret) {
            printf("PWM: Warning - Failed to set initial brightness for %s: %d\n", channel_to_name(i), ret);
            // Don't fail the entire init if one channel fails
        }
    }
    
    printf("PWM: All channels initialized successfully\n");
    return 0;
}

int SetPWMBrightness(pwm_channel_t channel, uint8_t brightness)
{
    if (!pwm_initialized) {
        printf("PWM: Not initialized. Call InitPWM() first\n");
        return -ENODEV;
    }
    
    if (channel >= PWM_CHANNEL_COUNT) {
        printf("PWM: Invalid channel %d\n", channel);
        return -EINVAL;
    }
    
    // Clamp brightness to 0-100
    if (brightness > 100) {
        brightness = 100;
    }
    
    pwm_brightness[channel] = brightness;
    
    // Calculate pulse width for desired brightness
    // Formula: pulse_width = (brightness / 100) * period
    uint32_t pulse_us = (brightness * PWM_PERIOD_US) / 100;
    
    // Map logical channel to PWM0 physical channel
    uint32_t pwm_ch;
    
    switch (channel) {
        case PWM_CHANNEL_BACKLIGHT:
            pwm_ch = PWM0_CH_BACKLIGHT;
            break;
        case PWM_CHANNEL_BUTTON_BL_2:
            pwm_ch = PWM0_CH_BUTTON_BL2;
            break;
        case PWM_CHANNEL_BUTTON_BL_1:
            pwm_ch = PWM0_CH_BUTTON_BL1;
            break;
        default:
            return -EINVAL;
    }
    
    // Set PWM on PWM0: channel, period in microseconds, pulse width in microseconds, flags
    int ret = pwm_set(pwm0_dev, pwm_ch, PWM_USEC(PWM_PERIOD_US), PWM_USEC(pulse_us), 0);
    
    if (ret) {
        printf("PWM: Failed to set %s brightness to %u%%: %d\n", 
               channel_to_name(channel), brightness, ret);
        return ret;
    }
    
    return 0;
}

int GetPWMBrightness(pwm_channel_t channel)
{
    if (!pwm_initialized) {
        return -ENODEV;
    }
    
    if (channel >= PWM_CHANNEL_COUNT) {
        return -EINVAL;
    }
    
    return (int)pwm_brightness[channel];
}

int SetBacklightBrightness(uint8_t brightness)
{
    return SetPWMBrightness(PWM_CHANNEL_BACKLIGHT, brightness);
}

int SetButtonBL1Brightness(uint8_t brightness)
{
    return SetPWMBrightness(PWM_CHANNEL_BUTTON_BL_1, brightness);
}

int SetButtonBL2Brightness(uint8_t brightness)
{
    return SetPWMBrightness(PWM_CHANNEL_BUTTON_BL_2, brightness);
}
