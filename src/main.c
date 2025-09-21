/*
 * Copyright (c) 2016 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "BSP/UART.h"
#include "BSP/IO.h"
#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/sensor.h>

static const struct device *qdec;

/* 1000 msec = 1 sec */
#define SLEEP_TIME_MS   250

/* The devicetree node identifier for the "led0" alias. */
//#define FIVEVOLTEN DT_ALIAS(fivevoltboost)

/*
 * A build error on this line means your board is unsupported.
 * See the sample documentation for information on how to fix this.
 */
//static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(FIVEVOLTEN, gpios);

int main(void)
{
	InitIO();
	SetupUart();

    qdec = DEVICE_DT_GET(DT_ALIAS(encoder));
    if (!device_is_ready(qdec)) {
        printf("qdec0 not ready");
        return;
    }
    printf("QDEC ready");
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
	while (1) {
       if (sensor_sample_fetch(qdec) == 0) {
            struct sensor_value rot; /* degrees unless the driver returns raw */
            if (sensor_channel_get(qdec, SENSOR_CHAN_ROTATION, &rot) == 0) {
                /* rot.val1 = whole degrees, rot.val2 = microdegrees */
                printf("Rotation: %d.%06d deg\n", rot.val1, rot.val2);
            }
        }

		if(ReadTrigger()){
			printf("Trigger Pressed!\n");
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