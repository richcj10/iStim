#include "PWM.h"
#include <zephyr/drivers/pwm.h>
#include <zephyr/devicetree.h>
#include <stdio.h>

// ---- PWM Device Configuration ----
#define PWM0_NODE DT_NODELABEL(pwm0)
#define PWM1_NODE DT_NODELABEL(pwm1)
#define PWM2_NODE DT_NODELABEL(pwm2)

static const struct pwm_dt_spec pwm_devices[PWM_CHANNEL_COUNT] = {
    [PWM_CHANNEL_BACKLIGHT]     = PWM_DT_SPEC_GET(PWM0_NODE),
    [PWM_CHANNEL_BUTTON_BL_2]   = PWM_DT_SPEC_GET(PWM1_NODE),
    [PWM_CHANNEL_BUTTON_BL_1]   = PWM_DT_SPEC_GET(PWM2_NODE),
};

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
    
    printf("PWM: Initializing PWM channels...\n");
    
    // Check if all PWM devices are ready
    for (int i = 0; i < PWM_CHANNEL_COUNT; i++) {
        if (!pwm_is_ready_dt(&pwm_devices[i])) {
            printf("PWM: Device %s not ready (channel %d)\n", channel_to_name(i), i);
            return -ENODEV;
        }
    }
    
    // Set all channels to default brightness (100%)
    for (int i = 0; i < PWM_CHANNEL_COUNT; i++) {
        ret = SetPWMBrightness((pwm_channel_t)i, 100);
        if (ret) {
            printf("PWM: Failed to set initial brightness for %s: %d\n", channel_to_name(i), ret);
            return ret;
        }
    }
    
    pwm_initialized = true;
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
    
    // Set PWM: period in microseconds, pulse width in microseconds
    int ret = pwm_set_dt(&pwm_devices[channel], PWM_USEC(PWM_PERIOD_US), PWM_USEC(pulse_us));
    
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
