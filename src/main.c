/*
 * Copyright (c) 2016 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "BSP/UART.h"
#include "BSP/IO.h"
#include "BSP/Encoder.h"
#include "BSP/I2C.h"
#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>

#include "Drivers/LIS2DU12.h"


/* 1000 msec = 1 sec */
#define SLEEP_TIME_MS 10

/* The devicetree node identifier for the "led0" alias. */
//#define FIVEVOLTEN DT_ALIAS(fivevoltboost)

int main(void)
{
	InitIO();
	SetupUart();
	InitEncoder();
	InitI2C();
	InitSPI();
	InitAcc();
	InitstUSB4500();
	k_msleep(50);
	STUSB4500Config();
	k_msleep(50);
	LT125S_Init();
	LT125S_SetOutput(0x0000); // 0V output

/* 	int ret;
	bool led_state = true;

	if (!gpio_is_ready_dt(&led)) {
		return 0;
	}
	ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		return 0;
	} */
	//float x, y, z;
	printf("While 1 Loop!\n");
	int k = 0;
	while (1) {
		//EncoderService();
		//lis2du12_read_xyz_mg(LIS2DU12_FS_2G, &x, &y, &z);
		//printf("Accel: %0.2f %0.2f %0.2f mg\n", x, y, z);
		if(ReadTrigger()){
			printf("Trigger Pressed!\n");
			printf("Encoder Pos: %d\n", GetEncoderPosition());
		}
		if(ReadSwitch1()){/*  */
			printf("SW1 Pressed!\n");
		}
		if(ReadSwitch2()){
			printf("SW2 Pressed!\n");
		}
		k_msleep(SLEEP_TIME_MS);
		//SendData();
		//STUSB450Debug();
		printf("K = %d!\n", k);
		LT125S_SetOutput(k); // 0V output
		k=k+100;
		if(k > 4095){
			k = 0;
		}
	}
	return 0;
}