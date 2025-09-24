

#include <zephyr/devicetree.h>
#include <zephyr/drivers/sensor.h>
#include "Encoder.h"

static const struct device *qdec;
int encoder_position = 0;

void InitEncoder(){
    qdec = DEVICE_DT_GET(DT_ALIAS(encoder));
    if (!device_is_ready(qdec)) {
        //printf("qdec0 not ready");
        return;
    }
    //printf("QDEC ready");
    encoder_position = 0;
}

void EncoderService(){
    int dir = 0;
    int Pos = 0;
    if (sensor_sample_fetch(qdec) == 0) {
        struct sensor_value rot; /* degrees unless the driver returns raw */
        if (sensor_channel_get(qdec, SENSOR_CHAN_ROTATION, &rot) == 0) {
            /* rot.val1 = whole degrees, rot.val2 = microdegrees */
            //printf("Rotation: %d.%06d deg\n", rot.val1, rot.val2);
            Pos = abs(rot.val1/15);
            dir = (rot.val1 > 0) ? 1 : -1;
            //printf("Pos: %d Dir: %d\n", Pos, dir);
            //Pos = abs(rot.val1/15);
            encoder_position = encoder_position + (dir * Pos);
            //printf("Encoder: %d \n", encoder_position);
        }
    }
}

int GetEncoderPosition(){
    return encoder_position;
}

void ClearEncoderPosition(){
    encoder_position = 0;
}