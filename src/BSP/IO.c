#include "IO.h"
#include <zephyr/drivers/gpio.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <stdio.h>

static const struct gpio_dt_spec TrgSW = GPIO_DT_SPEC_GET(DT_ALIAS(trigger), gpios);
static const struct gpio_dt_spec Sw1 = GPIO_DT_SPEC_GET(DT_ALIAS(sw1), gpios);
static const struct gpio_dt_spec Sw2 = GPIO_DT_SPEC_GET(DT_ALIAS(sw2), gpios);  

#define ZU DT_PATH(zephyr_user)

static const struct gpio_dt_spec OutputKill = GPIO_DT_SPEC_GET(ZU, output_kill_gpios);
static const struct gpio_dt_spec FiveVoltEn = GPIO_DT_SPEC_GET(ZU, five_volt_en_gpios);
static const struct gpio_dt_spec SnkEn1 = GPIO_DT_SPEC_GET(ZU, snk_en_1_gpios);
static const struct gpio_dt_spec SnkEn2 = GPIO_DT_SPEC_GET(ZU, snk_en_2_gpios);
static const struct gpio_dt_spec dac_load_gpio = GPIO_DT_SPEC_GET(ZU, dac_load_gpios);
static const struct gpio_dt_spec ChgStat1 = GPIO_DT_SPEC_GET(ZU, chg_stat_1_gpios);
static const struct gpio_dt_spec ChgStat2 = GPIO_DT_SPEC_GET(ZU, chg_stat_2_gpios);
static const struct gpio_dt_spec UsbAttach = GPIO_DT_SPEC_GET(ZU, usb_attach_gpios);
static const struct gpio_dt_spec DcInPg = GPIO_DT_SPEC_GET(ZU, dc_in_pg_gpios);
static const struct gpio_dt_spec Trg = GPIO_DT_SPEC_GET(ZU, trg_gpios);
static const struct gpio_dt_spec Rst = GPIO_DT_SPEC_GET(ZU, rst_gpios);
static const struct gpio_dt_spec SrcEn1 = GPIO_DT_SPEC_GET(ZU, src_en1_gpios);
static const struct gpio_dt_spec SrcEn2 = GPIO_DT_SPEC_GET(ZU, src_en2_gpios);
static const struct gpio_dt_spec ScreenReset = GPIO_DT_SPEC_GET(ZU, screen_reset_gpios);
static const struct gpio_dt_spec BoostEn = GPIO_DT_SPEC_GET(ZU, boost_en_gpios);

// Display (DT010ATFT) GPIO pins
static const struct gpio_dt_spec DisplayDC = GPIO_DT_SPEC_GET(ZU, display_dc_gpios);
static const struct gpio_dt_spec DisplayCS = GPIO_DT_SPEC_GET(ZU, display_cs_gpios);

// Accelerometer interrupt GPIO (P0.16)
static const struct gpio_dt_spec AccelInt = GPIO_DT_SPEC_GET(ZU, accel_int_gpios);
static struct gpio_callback accel_callback_data;
static gpio_callback_t user_callback = NULL;
static void *user_callback_data = NULL;

void InitIO(){
    gpio_pin_configure_dt(&TrgSW, GPIO_INPUT);
    gpio_pin_configure_dt(&Sw1, GPIO_INPUT);
    gpio_pin_configure_dt(&Sw2, GPIO_INPUT);
    gpio_pin_configure_dt(&OutputKill, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure_dt(&FiveVoltEn, GPIO_OUTPUT_ACTIVE); // Turn on 5V boost converter Active High
    gpio_pin_configure_dt(&SnkEn1, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure_dt(&SnkEn2, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure_dt(&dac_load_gpio, GPIO_OUTPUT_ACTIVE);
    gpio_pin_configure_dt(&ChgStat1, GPIO_INPUT | GPIO_PULL_UP); //Input with pullup - charger pulls low when charging
    gpio_pin_configure_dt(&ChgStat2, GPIO_INPUT | GPIO_PULL_UP); //Input with pullup - charger pulls low when charging
    gpio_pin_configure_dt(&UsbAttach, GPIO_INPUT | GPIO_PULL_UP); //Input with pullup - STUSB4500 pulls low when USB attached
    gpio_pin_configure_dt(&DcInPg, GPIO_INPUT | GPIO_PULL_UP); //Input with pullup - U2 (LM73100) pulls low when DC power attached
    gpio_pin_configure_dt(&Trg, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure_dt(&Rst, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure_dt(&SrcEn1, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure_dt(&SrcEn2, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure_dt(&ScreenReset, GPIO_OUTPUT_ACTIVE); //Hold display in RESET state (Active High)
    gpio_pin_configure_dt(&BoostEn, GPIO_OUTPUT_INACTIVE);
    
    // Display (DT010ATFT) I/O initialization
    int ret_dc = gpio_pin_configure_dt(&DisplayDC, GPIO_OUTPUT_INACTIVE);   // Data/Command pin (inactive = command mode)
    int ret_cs = gpio_pin_configure_dt(&DisplayCS, GPIO_OUTPUT_ACTIVE);   // Chip Select pin (inactive = deselected)
    printf("[IO] DisplayDC config result: %d (ready: %d)\n", ret_dc, device_is_ready(DisplayDC.port));
    printf("[IO] DisplayCS config result: %d (ready: %d)\n", ret_cs, device_is_ready(DisplayCS.port));
}

char ReadTrigger(){
    if(gpio_pin_get_dt(&TrgSW) == 0){
        return 0;
    } else {
        return 1;
    }
}

char ReadSwitch1(){ //Top User Switch A
    if(gpio_pin_get_dt(&Sw1) == 0){
        return 1;
    } else {
        return 0;
    }
}

char ReadSwitch2(){  //Top User Switch B
    if(gpio_pin_get_dt(&Sw2) == 0){
        return 1;
    } else {
        return 0;
    }
}

char ReadChgStat1(){ //Used to detect if battery is charging
    if(gpio_pin_get_dt(&ChgStat1) == 0){
        return 1;
    } else {
        return 0;
    }
}


char ReadChgStat2(){ //Used to detect if battery is charging
    if(gpio_pin_get_dt(&ChgStat2) == 0){
        return 1;
    } else {
        return 0;
    }
}

void Write5VEnable(char state){ //Active High - Enable 5V boost converter (used to power display + pulse board)
    if(state){
        gpio_pin_set_dt(&FiveVoltEn, 1);
    } else {
        gpio_pin_set_dt(&FiveVoltEn, 0);
    }
}

void WriteBoostEnable(char state){ //Active High - Enable 5V boost converter (60V boost)
    if(state){
        gpio_pin_set_dt(&BoostEn, 1);
    } else {
        gpio_pin_set_dt(&BoostEn, 0);
    }
}

void WriteDacLoad(char state){ //Active LOW - Pulse to load new value into DAC output
     if(state){
        gpio_pin_set_dt(&dac_load_gpio, 1);
    } else {
        gpio_pin_set_dt(&dac_load_gpio, 0);
    } 
}

void WriteScreenReset(char state){ //Active High - Hold display in RESET state
    if(state){
        gpio_pin_set_dt(&ScreenReset, 0);
    } else {
        gpio_pin_set_dt(&ScreenReset, 1);
    }
}

void WriteOutputKill(char state){ //Active High - Kill pulse output
    if(state){
        gpio_pin_set_dt(&OutputKill, 1);
    } else {
        gpio_pin_set_dt(&OutputKill, 0);
    }
}

void WriteSnkEn1(char state){
    if(state){
        gpio_pin_set_dt(&SnkEn1, 1);
    } else {
        gpio_pin_set_dt(&SnkEn1, 0);
    }
}

void WriteSnkEn2(char state){
    if(state){
        gpio_pin_set_dt(&SnkEn2, 1);
    } else {
        gpio_pin_set_dt(&SnkEn2, 0);
    }
}

char ReadUsbAttach(){ //Used to detect if USB cable is attached
    if(gpio_pin_get_dt(&UsbAttach) == 0){
        return 0;
    } else {
        return 1;
    }
}

char ReadDcInPg(){ //Used to detect if DC power is attached
    if(gpio_pin_get_dt(&DcInPg) == 0){
        return 0;
    } else {
        return 1;
    }
}

void WriteTrg(char state){
    if(state){
        gpio_pin_set_dt(&Trg, 1);
    } else {
        gpio_pin_set_dt(&Trg, 0);
    }
}

void WriteRst(char state){
    if(state){
        gpio_pin_set_dt(&Rst, 1);
    } else {
        gpio_pin_set_dt(&Rst, 0);
    }
}

void WriteSrcEn1(char state){
    if(state){
        gpio_pin_set_dt(&SrcEn1, 1);
    } else {
        gpio_pin_set_dt(&SrcEn1, 0);
    }
}

void WriteSrcEn2(char state){
    if(state){
        gpio_pin_set_dt(&SrcEn2, 1);
    } else {
        gpio_pin_set_dt(&SrcEn2, 0);
    }
}

// ---- Display (DT010ATFT) I/O Functions ----

void WriteDisplayDC(char state){  // Data/Command pin control on P1.06
    // Active High: 1 = Data mode, 0 = Command mode
    int ret;
    if(state){
        ret = gpio_pin_set_dt(&DisplayDC, 1);
        printf("[DC] Set HIGH (data mode): %d\n", ret);
    } else {
        ret = gpio_pin_set_dt(&DisplayDC, 0);
        printf("[DC] Set LOW (command mode): %d\n", ret);
    }
}

void WriteDisplayCS(char state){  // Chip Select pin control on P1.07
    // Active Low: 0 = Selected, 1 = Deselected (typical SPI CS behavior)
    if(state){
        gpio_pin_set_dt(&DisplayCS, 1);
    } else {
        gpio_pin_set_dt(&DisplayCS, 0);
    }
}

// ---- Accelerometer Interrupt Functions ----

/**
 * Internal interrupt handler - called by Zephyr when interrupt occurs
 */
static void accel_interrupt_handler(const struct device *dev, struct gpio_callback *cb, uint32_t pins)
{
    (void)dev;     // Unused
    (void)cb;      // Unused
    (void)pins;    // Unused
    
    // Call user's callback if registered
    if (user_callback != NULL) {
        user_callback(user_callback_data);
    }
}

int RegisterAccelInterrupt(gpio_callback_t callback, void *user_data)
{
    if (!device_is_ready(AccelInt.port)) {
        printf("AccelInt: GPIO device not ready\n");
        return -ENODEV;
    }
    
    if (callback == NULL) {
        printf("AccelInt: Callback cannot be NULL\n");
        return -EINVAL;
    }
    
    // Store user callback and data
    user_callback = callback;
    user_callback_data = user_data;
    
    // Configure pin as input with internal pull-down
    int ret = gpio_pin_configure_dt(&AccelInt, GPIO_INPUT | GPIO_PULL_DOWN);
    if (ret) {
        printf("AccelInt: Failed to configure pin: %d\n", ret);
        return ret;
    }
    
    // Initialize gpio callback structure
    gpio_init_callback(&accel_callback_data, accel_interrupt_handler, BIT(AccelInt.pin));
    
    // Add callback handler
    ret = gpio_add_callback(AccelInt.port, &accel_callback_data);
    if (ret) {
        printf("AccelInt: Failed to add callback: %d\n", ret);
        return ret;
    }
    
    printf("AccelInt: Callback registered successfully\n");
    return 0;
}

int EnableAccelInterrupt(void)
{
    if (!device_is_ready(AccelInt.port)) {
        printf("AccelInt: GPIO device not ready\n");
        return -ENODEV;
    }
    
    if (user_callback == NULL) {
        printf("AccelInt: No callback registered. Call RegisterAccelInterrupt() first\n");
        return -EINVAL;
    }
    
    // Enable interrupt on falling edge (motion detection)
    int ret = gpio_pin_interrupt_configure_dt(&AccelInt, GPIO_INT_EDGE_FALLING);
    if (ret) {
        printf("AccelInt: Failed to enable interrupt: %d\n", ret);
        return ret;
    }
    
    printf("AccelInt: Interrupt enabled (falling edge)\n");
    return 0;
}

int DisableAccelInterrupt(void)
{
    if (!device_is_ready(AccelInt.port)) {
        printf("AccelInt: GPIO device not ready\n");
        return -ENODEV;
    }
    
    // Disable interrupt
    int ret = gpio_pin_interrupt_configure_dt(&AccelInt, GPIO_INT_DISABLE);
    if (ret) {
        printf("AccelInt: Failed to disable interrupt: %d\n", ret);
        return ret;
    }
    
    printf("AccelInt: Interrupt disabled\n");
    return 0;
}

int ReadAccelInterrupt(void)
{
    if (!device_is_ready(AccelInt.port)) {
        printf("AccelInt: GPIO device not ready\n");
        return -ENODEV;
    }
    
    int state = gpio_pin_get_dt(&AccelInt);
    if (state < 0) {
        printf("AccelInt: Failed to read pin state: %d\n", state);
        return state;
    }
    
    return state;
}
