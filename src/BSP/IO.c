#include "IO.h"
#include <zephyr/drivers/gpio.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>

static const struct gpio_dt_spec Trg = GPIO_DT_SPEC_GET(DT_ALIAS(trigger), gpios);
static const struct gpio_dt_spec Sw1 = GPIO_DT_SPEC_GET(DT_ALIAS(sw1), gpios);
static const struct gpio_dt_spec Sw2 = GPIO_DT_SPEC_GET(DT_ALIAS(sw2), gpios);  

#define ZU DT_PATH(zephyr_user)

// const struct gpio_dt_spec OutputKill = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, OUTPUT_KILL_GPIOS);
// const struct gpio_dt_spec FiveVoltEn = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, FIVE_VOLT_EN_GPIOS);
static const struct gpio_dt_spec FiveVoltEn = GPIO_DT_SPEC_GET(ZU, five_volt_en_gpios);
// const struct gpio_dt_spec SnkEn1 = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, SNK_EN_1_GPIOS);
// const struct gpio_dt_spec SnkEn2 = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, SNK_EN_2_GPIOS);
static const struct gpio_dt_spec dac_load_gpio = GPIO_DT_SPEC_GET(ZU, dac_load_gpios);
// const struct gpio_dt_spec ChgStat1 = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, CHG_STAT_1_GPIOS);
// const struct gpio_dt_spec ChgStat2 = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, CHG_STAT_2_GPIOS);
// const struct gpio_dt_spec UsbAttach = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, USB_ATTACH_GPIOS);
// const struct gpio_dt_spec DcInPg = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, DC_IN_PG_GPIOS);
// const struct gpio_dt_spec Trg = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, TRG_GPIOS);
// const struct gpio_dt_spec Rst = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, RST_GPIOS);
// const struct gpio_dt_spec SrcEn1 = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, SRC_EN1_GPIOS);
// const struct gpio_dt_spec SrcEn2 = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, SRC_EN2_GPIOS);
// const struct gpio_dt_spec ScreenReset = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, SCREEN_RESET_GPIOS);
// const struct gpio_dt_spec BoostEn = GPIO_DT_SPEC_GET(ZEPHYR_USER_NODE, BOOST_EN_GPIOS);

void InitIO(){
    gpio_pin_configure_dt(&Trg, GPIO_INPUT);
    gpio_pin_configure_dt(&Sw1, GPIO_INPUT);
    gpio_pin_configure_dt(&Sw2, GPIO_INPUT);
    // gpio_pin_configure_dt(&OutputKill, GPIO_OUTPUT_INACTIVE);
    // gpio_pin_configure_dt(&FiveVoltEn, GPIO_OUTPUT_ACTIVE); // Turn on 5V boost converter Active High
    gpio_pin_configure_dt(&FiveVoltEn, GPIO_OUTPUT_ACTIVE);
    // gpio_pin_configure_dt(&SnkEn1, GPIO_OUTPUT_INACTIVE);
    // gpio_pin_configure_dt(&SnkEn2, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure_dt(&dac_load_gpio, GPIO_OUTPUT_ACTIVE);
    // gpio_pin_configure_dt(&ChgStat1, GPIO_OUTPUT_INACTIVE);
    // gpio_pin_configure_dt(&ChgStat2, GPIO_OUTPUT_INACTIVE);
    // gpio_pin_configure_dt(&UsbAttach, GPIO_OUTPUT_INACTIVE);
    // gpio_pin_configure_dt(&DcInPg, GPIO_OUTPUT_INACTIVE);
    // gpio_pin_configure_dt(&Trg, GPIO_OUTPUT_INACTIVE);
    // gpio_pin_configure_dt(&Rst, GPIO_OUTPUT_INACTIVE);
    // gpio_pin_configure_dt(&SrcEn1, GPIO_OUTPUT_INACTIVE);
    // gpio_pin_configure_dt(&SrcEn2, GPIO_OUTPUT_INACTIVE);
    // gpio_pin_configure_dt(&ScreenReset, GPIO_OUTPUT_ACTIVE); //Hold display in RESET state (Active High)
    // gpio_pin_configure_dt(&BoostEn, GPIO_OUTPUT_INACTIVE);
}

char ReadTrigger(){
    if(gpio_pin_get_dt(&Trg) == 0){
        return 0;
    } else {
        return 1;
    }
}

char ReadSwitch1(){
    if(gpio_pin_get_dt(&Sw1) == 0){
        return 1;
    } else {
        return 0;
    }
}

char ReadSwitch2(){
    if(gpio_pin_get_dt(&Sw2) == 0){
        return 1;
    } else {
        return 0;
    }
}

void Write5VEnable(char state){
/*     if(state){
        gpio_pin_set_dt(&FiveVoltEn, 1);
    } else {
        gpio_pin_set_dt(&FiveVoltEn, 0);
    } */
}

void WriteBoostEnable(char state){
/*     if(state){
        gpio_pin_set_dt(&BoostEn, 1);
    } else {
        gpio_pin_set_dt(&BoostEn, 0);
    } */
}

void WriteDacLoad(char state){
     if(state){
        gpio_pin_set_dt(&dac_load_gpio, 1);
    } else {
        gpio_pin_set_dt(&dac_load_gpio, 0);
    } 
}

void WriteScreenReset(char state){
/*     if(state){
        gpio_pin_set_dt(&ScreenReset, 1);
    } else {
        gpio_pin_set_dt(&ScreenReset, 0);
    } */
}