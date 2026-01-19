/*
 * Copyright (c) 2016 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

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
#include "Appl/stim_probe.h"


void Control_task_thread(void* pvParameter);
void stimProbe_task_thread(void* pvParameter);
void EventHandlingThread(void* pvParameters);

#define SLEEP_TIME_MS 500

int amplitudeValue = 0;
int maxAmplitude = 100;

bool triggerState = false;

// startup          
int main(void)
{
    NRF_CLOCK->EVENTS_HFCLKSTARTED = 0;
    NRF_CLOCK->TASKS_HFCLKSTART = 1;
    while (NRF_CLOCK->EVENTS_HFCLKSTARTED == 0)
    {
        // Wait for the HFCLK to start
    }

    // config IO
    InitIO();
    SetupUart();
    InitEncoder();
    InitI2C();
    InitSPI();
    InitAcc();
    InitstUSB4500();
    STUSB4500Config();
    LT125S_Init();

    
    // Create the software timer (e.g., 1000 ms period, auto-reload)
    //m_timeToPoll_timer_handle = xTimerCreate("PollTimer", 100, pdTRUE, (void*)0, xPollTimerCallback);

    Write5VEnable(1);
    WriteOutputKill(1);  // turn it on when ready

    WriteScreenReset(1); // toggle display in RESET
    k_msleep(50);
    WriteScreenReset(0); // Release display from RESET
    
    EncoderService();
    
    return 0;
}



// into first task functioin
void Control_task_thread(void* pvParameter)
{
    static bool previousFreqState = false;
    static bool previousPWState = false;

    int k = 0;
	float x, y, z;
    int freqChoices[3] = { 1, 20, 35 };
    int PWChoices[3] = { 250, 300, 350 };
    static int stateCounterFR = 0;
    static int stateCounterPW = 0;
    char displayFreqState[25] = "Freq ";
    char displayPWState[25] = "PW ";
    char displayAmpState[15] = "Amp ";
    
    while (true)
    { 
        EncoderService();

		lis2du12_read_xyz_mg(LIS2DU12_FS_2G, &x, &y, &z);
		printf("Accel: %0.2f %0.2f %0.2f mg\n", x, y, z);

		if(ReadTrigger()){
			printf("Trigger Pressed!\n");
			printf("Encoder Pos: %d\n", GetEncoderPosition());
		}

		if(ReadSwitch1()){
			printf("SW1 Pressed!\n");
		}

		if(ReadSwitch2()){
			printf("SW2 Pressed!\n");
		}

		k_msleep(SLEEP_TIME_MS);
		SendData();

		//STUSB450Debug();

		printf("K = %d!\n", k);
		LT125S_SetOutput(k); // 0V output

		k=k+100;
		if(k > 4095){
			k = 0;
		}
	}

        // poll button presses for change of state       
        
        char tempString[10];
        char tempStringPW[10];
        triggerState = ReadTrigger();

        /////////////// frequency button///////////////////       
        bool freqOnOff = ReadSwitch1();    //btn 1
        if (freqOnOff == true && previousFreqState == false) // just turned ON
        {
            // transition to On --> 
            if (stateCounterFR == 2)
            {
                stateCounterFR = 0;
            }
            else
            {
                stateCounterFR++;
            }
        }

        previousFreqState = freqOnOff; // update current - this is BOOL - set to OFF )False)

        sprintf(tempString, "%3d", freqChoices[stateCounterFR]);
        strcat(displayFreqState, tempString);
        strcat(displayFreqState, "Hz");

        ////////////////PW button///////////////////////
        bool PWOnOff = ReadSwitch2();       // btn 2
        if (PWOnOff == true && previousPWState == false) // just turned ON
        {
            // transition to On --> 
            if (stateCounterPW == 2)
            {
                stateCounterPW = 0;
            }
            else
            {
                stateCounterPW++;
            }
        }

        previousPWState = PWOnOff; // update current - this is BOOL - set to OFF )False)

        sprintf(tempStringPW, "%3d", PWChoices[stateCounterPW]);
        strcat(displayPWState, tempString);
        strcat(displayPWState, "us");

        ////////////////////////AMP//////////////////////////////////                                     

        amplitudeValue = GetEncoderPosition();
        sprintf(displayAmpState, "%d", amplitudeValue); // Convert integer to string
        strcat(displayAmpState, "mA");

        k_yield();
    
}



void EventHandlingThread(void* pvParameters)
{
    int x = 0; 
    int y = 0;
    int z = 0;
    
    while (true)
    {
        lis2du12_read_xyz_raw(&x, &y, &z);
        int ampl = (x + y + z) / 3;

        EncoderService();       
        amplitudeValue = GetEncoderPosition();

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

K_THREAD_DEFINE(control_tid, 1024, Control_task_thread, NULL, NULL, NULL, 4, 0, 0);
K_THREAD_DEFINE(stimProbe_tid, 1024,stimProbe_task_thread, NULL, NULL, NULL, 2, 0, 0);
K_THREAD_DEFINE(event_tid, 1024, EventHandlingThread, NULL, NULL, NULL, 6, 0, 0);
