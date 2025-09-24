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
#include <zephyr/drivers/sensor.h>


/* 1000 msec = 1 sec */
#define SLEEP_TIME_MS   10 

/* The devicetree node identifier for the "led0" alias. */
//#define FIVEVOLTEN DT_ALIAS(fivevoltboost)

int main(void)
{
	InitIO();
	SetupUart();
	InitEncoder();
	InitI2C();


/* 	int ret;
	bool led_state = true;

	if (!gpio_is_ready_dt(&led)) {
		return 0;
	}
	ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		return 0;
	} */
	printf("While 1 Loop!\n");
	int Addr = 0x18;
	while (1) {
		EncoderService();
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
	}
	return 0;
}