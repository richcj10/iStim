#include "../Drivers/LT125S.h"
#include "../BSP/SPI.h"
#include "../BSP/IO.h"

// Initialize the LT125S driver
void LT125S_Init(void){

}

// Set output value (example function, adjust as needed)
void LT125S_SetOutput(unsigned int value){
    char tx[2];
    tx[0] = (value >> 8) & 0xFF; // High byte
    tx[1] = value & 0xFF;        // Low byte

    int ret = myspi_write_c((const char *)tx, sizeof(tx));
/*     if (ret) {
        LOG_ERR("SPI write failed: %d", ret);
    } */
}
