#include "I2C.h"
#include <zephyr/devicetree.h>
#include <zephyr/drivers/i2c.h>

/* ---- Configure your target here ---- */
#define I2C_BUS_NODE      DT_NODELABEL(i2c0) /* bus from overlay */

/* Convenience: get the bus device */
static const struct device *const i2c_dev = DEVICE_DT_GET(I2C_BUS_NODE);

void InitI2C(){
	if (!device_is_ready(i2c_dev)) {
        printf("I2C bus not ready\n");
        return;
    }
}

/* --- 8-bit register: burst read --- */
int i2c_read_reg8(int addr, char reg, char *buf, char len){
    /* Write the register pointer, then read 'len' bytes */
    return i2c_write_read(i2c_dev, addr, &reg, 1, &buf, len);
}

/* --- 8-bit register: burst write --- */
int i2c_write_reg8(int addr, char reg, const char *buf, char len){
    /* Compose [reg | payload...] into one buffer for a single write */
    uint8_t tmp[1 + 32];
    if (len > 32) {
        return -ENOMEM; /* keep tmp small for demo */
    }
    tmp[0] = reg;
    memcpy(&tmp[1], buf, len);
    return i2c_write(i2c_dev, tmp, 1 + len, addr);
}

/* --- 16-bit register: burst read (big-endian reg pointer: high,low) --- */
int i2c_read_reg16_be(int addr, int reg16, char *buf, char len){
    uint8_t rp[2] = { (uint8_t)(reg16 >> 8), (uint8_t)(reg16 & 0xFF) };
    return i2c_write_read(i2c_dev, addr, rp, sizeof(rp), buf, len);
}
