/*
 * Copyright (c) 2016 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <math.h>

 #include "BSP/UART.h"
#include "BSP/IO.h"
#include "BSP/Encoder.h"
#include "BSP/I2C.h"
#include "BSP/SPI.h"
#if __has_include(<zephyr/kernel.h>)
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#else
#include <stdint.h>

/* Editor/build environment doesn't have Zephyr headers: provide minimal stubs
   so static analysis/IntelliSense doesn't produce include errors. These stubs
   are no-ops and only intended for IDE/editor use; real Zephyr build must
   use the real headers. */

static inline void k_msleep(uint32_t ms) { (void)ms; }
static inline void k_yield(void) {}

/* Minimal stub for thread define macro used at file bottom */
#define K_THREAD_DEFINE(name, stack_size, entry, p1, p2, p3, prio, options, delay)

#endif
#include "Drivers/LIS2DU12.h"
#include "Drivers/STUSB4500.h"
#include "Drivers/LT125S.h"
#include "Drivers/DT010ATFT.h"
#include "Drivers/MAX17049.h"
#include "BSP/PWM.h"
#include "Appl/stim_probe.h"


void Control_task_thread(void* pvParameter);
void stimProbe_task_thread(void* pvParameter);
void EventHandlingThread(void* pvParameters);

#define SLEEP_TIME_MS 500

int amplitudeValue = 0;
int maxAmplitude = 100;

bool triggerState = false;

/* ---- Init Gate: threads wait until main() finishes init ---- */
static volatile bool initComplete = false;

/* ---- Backlight Control ---- */
static uint8_t backlightBrightness = 50;  /* 0-100% */
static uint8_t buttonBL1Brightness = 100;  /* 0-100% for Button BL1 */
static uint8_t buttonBL2Brightness = 100;  /* 0-100% for Button BL2 */
static uint32_t lastBatteryUpdateMs = 0;
static uint32_t lastStatusUpdateMs = 0;

/* ---- Accelerometer Motion Detection ---- */
static volatile bool motionEventOccurred = false;
static volatile uint32_t motionEventCount = 0;
static uint32_t lastMotionReportMs = 0;

/**
 * Accelerometer motion interrupt callback
 * Called when motion exceeds threshold on LIS2DU12 INT1
 */
static void accel_motion_callback(void *user_data)
{
    motionEventOccurred = true;
    motionEventCount++;
}

// startup          
int main(void)
{
    NRF_CLOCK->EVENTS_HFCLKSTARTED = 0;
    NRF_CLOCK->TASKS_HFCLKSTART = 1;
    while (NRF_CLOCK->EVENTS_HFCLKSTARTED == 0)
    {
        // Wait for the HFCLK to start
    }

    

    // /* ---- BSP Initialization ---- */
    // printf("[INIT] Initializing I/O...\n");
    InitIO();
    WriteDisplayCS(1);
    
    //printf("[INIT] Initializing UART...\n");
    SetupUart();
    printf("\n=== iStim v2 Startup ===\n");
    printf("[INIT] Initializing Encoder...\n");
    InitEncoder();
    
    printf("[INIT] Initializing I2C...\n");
    InitI2C();
    i2c_scan_bus();
    WriteDisplayCS(0);
    
    printf("[INIT] Initializing SPI...\n");
    InitSPI();
    
    printf("[INIT] Initializing Accelerometer...\n");
    InitAcc();
    
    printf("[INIT] Registering motion interrupt...\n");
    RegisterAccelInterrupt(accel_motion_callback, NULL);
    EnableAccelInterrupt();
    printf("[OK] Motion interrupt enabled\n");
    WriteDisplayCS(1);
    /* ---- Power Delivery Setup ---- */
    printf("[INIT] Initializing USB PD (STUSB4500)...\n");
    if(stusb4500_begin(0x2B))
    {
        printf("[OK] STUSB4500 online\n");
        STUSB4500Config();
        printf("[OK] STUSB4500 configured\n");
    }
    else
    {
        printf("[ERROR] STUSB4500 failed\n");
    }

    /* ---- Battery Fuel Gauge Setup ---- */
    printf("[INIT] Initializing Fuel Gauge (MAX17049)...\n");
    if(max17049_begin(0x36))
    {
        printf("[OK] MAX17049 online\n");
    }
    else
    {
        printf("[WARNING] MAX17049 not detected\n");
    }

    /* ---- DAC Setup ---- */
    printf("[INIT] Initializing DAC (LT125S)...\n");
    LT125S_Init();
    WriteDisplayCS(0);
    /* ---- Display Setup ---- */
    printf("[INIT] Display reset sequence...\n");
    WriteScreenReset(1);  // Hold display in RESET
    k_msleep(50);
    WriteScreenReset(0);  // Release from RESET
    k_msleep(100);

    InitDisplay();

    printf("[INIT] Initializing Display Driver...\n");
    dt010atft_set_display_on(1);  /* Enable display */
    k_msleep(100);

    /* ---- Display Welcome Screen ---- */
    printf("[INIT] Displaying welcome screen...\n");
    dt010atft_fill_screen(DT010ATFT_COLOR_BLACK);  /* Clear screen to black */
    k_msleep(50);  /* Wait for fill to complete */
    
    /* Display "Hello World" in white */
    dt010atft_set_text_color(DT010ATFT_COLOR_WHITE, DT010ATFT_COLOR_BLACK);
    dt010atft_write_text(10, 10, "Hello");
    
    /* Display battery info on screen in white */
    uint8_t batt_soc = max17049_getSOCPercentage();
    float batt_volt = max17049_getPackVoltage();
    char batt_str[32];
    dt010atft_set_text_color(DT010ATFT_COLOR_WHITE, DT010ATFT_COLOR_BLACK);
    snprintf(batt_str, sizeof(batt_str), "Batt:%.2fV %d%%", (double)batt_volt, batt_soc);
    dt010atft_write_text(10, 30, batt_str);
    
    printf("[INIT] Display configured\n");
    
    /* ---- Power Enable ---- */
    printf("[INIT] Enabling 5V and output...\n");
    Write5VEnable(1);
    WriteOutputKill(1);

    // /* ---- PWM Backlight Init ---- */
    printf("[INIT] Initializing Backlight PWM...\n");
    InitPWM();
    SetBacklightBrightness(backlightBrightness);
    SetButtonBL1Brightness(buttonBL1Brightness);
    SetButtonBL2Brightness(buttonBL2Brightness);
    printf("[OK] Button breathing effect enabled\n");

    printf("[OK] iStim v2 Ready - entering main loop\n");
    printf("=======================\n\n");
    fflush(stdout);

    /* Signal threads that initialization is complete */
    initComplete = true;

    // Keep main alive - threads continue running
    printf("[MAIN] About to enter main loop\n");
    fflush(stdout);
    
    while (true) {
        //printf("[MAIN] Heartbeat\n");
        fflush(stdout);
        k_msleep(10);
    }

    return 0;
}



// into first task functioin
void Control_task_thread(void* pvParameter)
{
    /* Wait for main() init to complete */
    while(!initComplete) { k_msleep(10); }

    static bool previousTriggerState = false;
    static bool previousSW1State = false;
    static bool previousSW2State = false;
    static uint32_t lastAccelPrintMs = 0;  /* Last accelerometer print timestamp */
    
    printf("[THREAD] Control task started\n");
    fflush(stdout);
    
    while (true)
    { 
        uint32_t currentMs = k_uptime_get();  /* Get current system time in ms */
        
        // /* ---- Encoder Service ---- */
        // EncoderService();

        // /* ---- Accelerometer Reading ---- */
        float x, y, z;
        lis2du12_read_xyz_mg(LIS2DU12_FS_2G, &x, &y, &z);
        
        /* Print accelerometer values every 1 second */
        if((currentMs - lastAccelPrintMs) >= 1000)
        {
            lastAccelPrintMs = currentMs;
            printf("[ACCEL] X:%+7.2f  Y:%+7.2f  Z:%+7.2f  mg\n", (double)x, (double)y, (double)z);
            fflush(stdout);
        }

        // /* ---- Trigger Button (Stimulation) ---- */
        bool triggerPressed = ReadTrigger();
        if(triggerPressed && !previousTriggerState)
        {
             printf("[BTN] Trigger Pressed! Encoder Pos: %d\n", GetEncoderPosition());
        }
        previousTriggerState = triggerPressed;

        /* ---- Switch 1 (BL1 - Increase Brightness) ---- */
        bool sw1Pressed = ReadSwitch1();
        if(sw1Pressed && !previousSW1State)
        {
            if(backlightBrightness < 100)
            {
                backlightBrightness += 10;
                if(backlightBrightness > 100)
                    backlightBrightness = 100;
                SetBacklightBrightness(backlightBrightness);
                printf("[BTN] SW1 (BL1+) Pressed! Brightness: %d%%\n", backlightBrightness);
            }
        }
        previousSW1State = sw1Pressed;

        /* ---- Switch 2 (BL2 - Decrease Brightness) ---- */
        bool sw2Pressed = ReadSwitch2();
        if(sw2Pressed && !previousSW2State)
        {
            if(backlightBrightness > 0)
            {
                backlightBrightness -= 10;
                if(backlightBrightness < 0)
                    backlightBrightness = 0;
                SetBacklightBrightness(backlightBrightness);
                printf("[BTN] SW2 (BL2-) Pressed! Brightness: %d%%\n", backlightBrightness);
            }
        }
        previousSW2State = sw2Pressed;

        /* ---- PWM Backlight (Static - No Breathing) ---- */
        /* Display backlight remains at constant brightness */
        /* Button breathing is now handled in separate breathing_task_thread */

        /* ---- Battery Voltage Reporting (Every 2 seconds) ---- */
        if((currentMs - lastBatteryUpdateMs) >= 2000)
        {
            lastBatteryUpdateMs = currentMs;
            float batteryVoltage = max17049_getPackVoltage();
            uint8_t batterySOC = max17049_getSOCPercentage();
            
            printf("[BATT] Voltage: %.2fV | SOC: %d%%\n", 
                   (double)batteryVoltage, batterySOC);
            
            // Update display with battery info 
            char batt_str[64];
            snprintf(batt_str, sizeof(batt_str), "Batt: %.2fV (%d%%) BL:%d%%", 
                     (double)batteryVoltage, batterySOC, backlightBrightness);
            dt010atft_set_text_color(DT010ATFT_COLOR_YELLOW, DT010ATFT_COLOR_BLACK);
            dt010atft_write_text(0, 200, batt_str); 
        }

        /* ---- STUSB4500 Status Reporting (Every 5 seconds) ---- */
        if((currentMs - lastStatusUpdateMs) >= 5000)
        {
            lastStatusUpdateMs = currentMs;
            // printf("[USB-PD] Status Report:\n");
            // printf("  PDO Count: %d\n", stusb4500_getPdoNumber());
            // printf("  PDO1: %.1fV @ %.2fA\n", (double)stusb4500_getVoltage(1), (double)stusb4500_getCurrent(1));
            // printf("  PDO2: %.1fV @ %.2fA\n", (double)stusb4500_getVoltage(2), (double)stusb4500_getCurrent(2));
            // printf("  PDO3: %.1fV @ %.2fA\n", (double)stusb4500_getVoltage(3), (double)stusb4500_getCurrent(3));
        }

        // /* ---- Main Processing Delay ---- */
        k_msleep(SLEEP_TIME_MS);
        
        // /* ---- DAC Output Test ---- */
        // static int k = 0;
        // LT125S_SetOutput(k);
        // k += 100;
        // if(k > 4095)
        //     k = 0;
        
        k_yield();
    }
}



void EventHandlingThread(void* pvParameters)
{
    /* Wait for main() init to complete */
    while(!initComplete) { k_msleep(10); }

    printf("[THREAD] Event handling thread started\n");
    fflush(stdout);
    
    uint32_t lastHealthCheckMs = 0;
    uint32_t lastAccelLogMs = 0;
    
    while (true)
    {
        uint32_t currentMs = k_uptime_get();
        
        // Comment out all the uninitialized calls for now
        // /* ---- Motion Interrupt Event Detection ---- */
        if(motionEventOccurred)
        {
            motionEventOccurred = false;
            if((currentMs - lastMotionReportMs) >= 100)  /* Debounce: min 100ms between reports */
            {
                lastMotionReportMs = currentMs;
                printf("[MOTION-INT] Motion detected! Event #%u\n", motionEventCount);
                
                /* Read current acceleration to show what triggered interrupt */
                float x, y, z;
                lis2du12_read_xyz_mg(LIS2DU12_FS_2G, &x, &y, &z);
                float magnitude = sqrtf(x*x + y*y + z*z);
                printf("[MOTION-INT] Current acceleration: %.1f mg (X:%+6.2f Y:%+6.2f Z:%+6.2f)\n", 
                       (double)magnitude, (double)x, (double)y, (double)z);
            }
        }
        
        // /* ---- Accelerometer Monitoring (Every 500ms) ---- */
        // if((currentMs - lastAccelLogMs) >= 500)
        // {
        //     lastAccelLogMs = currentMs;
        //     float x, y, z;
        //     lis2du12_read_xyz_mg(LIS2DU12_FS_2G, &x, &y, &z);
        //     printf("[ACCEL] X: %+6.2f  Y: %+6.2f  Z: %+6.2f mg\n", (double)x, (double)y, (double)z);
        //     
        //     /* Calculate magnitude for motion detection */
        //     float magnitude = sqrtf(x*x + y*y + z*z);
        //     if(magnitude > 2000.0f)  /* High motion threshold */
        //     {
        //         printf("[MOTION] High motion detected: %.1f mg\n", (double)magnitude);
        //     }
        // }
        
        // /* ---- Battery Health Check (Every 10 seconds) ---- */
        // if((currentMs - lastHealthCheckMs) >= 10000)
        // {
        //     lastHealthCheckMs = currentMs;
        //     
        //     float voltage = max17049_getPackVoltage();
        //     uint8_t soc = max17049_getSOCPercentage();
        //     
        //     /* Health monitoring */
        //     if(max17049_isBatteryLow())
        //     {
        //         printf("[BATT-WARN] LOW BATTERY! SOC: %d%% | Voltage: %.2fV\n", soc, (double)voltage);
        //         /* Could trigger low power mode here */
        //     }
        //     
        //     if(!max17049_isBatteryHealthy())
        //     {
        //         printf("[BATT-ERR] Battery health compromised!\n");
        //         printf("  Voltage: %.2fV (expect 7.0-8.4V)\n", (double)voltage);
        //         printf("  Temp: %.1f°C (expect -10 to +60°C)\n", (double)temp);
        //         printf("  Health: %d%%\n", max17049_getHealthPercentage());
        //     }
        //     else
        //     {
        //         printf("[BATT-OK] Battery health green: %d%%\n", max17049_getHealthPercentage());
        //     }
        // }
        
        k_msleep(100);
        k_yield();
    }
}

//void xPollTimerCallback(TimerHandle_t m_timeToPoll_task_handle)
//{
    
   // xSemaphoreGiveFromISR(xPollSemaphore_handle, &xHigherPriorityTaskWoken);

    // If giving the semaphore unblocked a higher priority task,
    // request a context switch.
   // portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
//}



void stimProbe_task_thread(void* pvParameter)
{
    while (true)
    {
        // Wait indefinitely for the semaphore to be given by the timer callback
        //xQueueSemaphoreTake( xPollSemaphore_handle, portMAX_DELAY ); 
        k_yield();

        
       

    }

}

/**
 * Breathing Light Task - Runs every 100ms for smooth symmetric breathing
 * Apple-style 180° out-of-phase LED pulsing
 */
void breathing_task_thread(void* pvParameter)
{
    /* Wait for main() init to complete */
    while(!initComplete) { k_msleep(10); }

    static int8_t fadingDirection = 1;  /* 1 = increasing, -1 = decreasing */
    
    printf("[THREAD] Breathing task started\n");
    fflush(stdout);
    
    while (true)
    {
        /* Update button brightness every 100ms for smooth symmetric ramp */
        buttonBL1Brightness += fadingDirection * 2;  /* 2 units per 100ms = 50 steps for full ramp */
        
        /* Clamp BL1 before calculating BL2 */
        if(buttonBL1Brightness >= 100)
        {
            buttonBL1Brightness = 100;
            fadingDirection = -1;  /* Start decreasing to 0 */
        }
        else if(buttonBL1Brightness <= 0)
        {
            buttonBL1Brightness = 0;
            fadingDirection = 1;   /* Start increasing back to 100 */
        }
        
        /* BL2 is 180° out of phase with BL1 */
        buttonBL2Brightness = 100 - buttonBL1Brightness;
        
        /* Update PWM outputs */
        SetButtonBL1Brightness(buttonBL1Brightness);
        SetButtonBL2Brightness(buttonBL2Brightness);
        
        /* Sleep 100ms for consistent timing */
        k_msleep(100);
    }
}

K_THREAD_DEFINE(control_tid, 2048, Control_task_thread, NULL, NULL, NULL, 2, 0, 0);
K_THREAD_DEFINE(breathing_tid, 1024, breathing_task_thread, NULL, NULL, NULL, 3, 0, 0);
K_THREAD_DEFINE(event_tid, 2048, EventHandlingThread, NULL, NULL, NULL, 4, 0, 0);
