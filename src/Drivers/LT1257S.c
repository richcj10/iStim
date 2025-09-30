#include "../Drivers/LT125S.h"
#include "../BSP/SPI.h"
#include "../BSP/IO.h"
#include <zephyr/kernel.h>

// Initialize the LT125S driver
void LT125S_Init(void){
    LT125S_SetOutput(0x0000); // 0V output
    WriteDacLoad(1);
}

// Set output value (example function, adjust as needed)
void LT125S_SetOutput(unsigned int value){
    char tx[2];
    tx[0] = (value >> 8) & 0xFF; // High byte
    tx[1] = value & 0xFF;        // Low byte

    int ret = myspi_write((const char *)tx, 2);
    WriteDacLoad(0); // Ensure LOAD is pulsed low
    WriteDacLoad(0); // Repeat for 150ns minimum pulse width
    WriteDacLoad(1);
}
