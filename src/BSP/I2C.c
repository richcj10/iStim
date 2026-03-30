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

int i2c_read_reg8(uint16_t addr, uint8_t reg, uint8_t *buf, uint8_t len)
{
    if ((buf == NULL) || (len == 0U)) {
        return -EINVAL;
    }

    return i2c_write_read(i2c_dev, addr, &reg, 1, buf, len);
}

int i2c_write_reg8(uint16_t addr, uint8_t reg, const uint8_t *buf, uint8_t len)
{
    uint8_t tmp[1 + 32];

    if ((buf == NULL) || (len == 0U)) {
        return -EINVAL;
    }

    if (len > 32U) {
        return -ENOMEM;
    }

    tmp[0] = reg;
    memcpy(&tmp[1], buf, len);

    return i2c_write(i2c_dev, tmp, (uint32_t)(1U + len), addr);
}

/* --- 16-bit register: burst read (big-endian reg pointer: high,low) --- */
int i2c_read_reg16_be(int addr, int reg16, char *buf, char len){
    uint8_t rp[2] = { (uint8_t)(reg16 >> 8), (uint8_t)(reg16 & 0xFF) };
    return i2c_write_read(i2c_dev, addr, rp, sizeof(rp), buf, len);
}

/* --- I2C bus scan: probe addresses 0x08..0x77 --- */
void i2c_scan_bus(void)
{
    uint8_t dummy;
    int found = 0;

    printf("[I2C] Scanning bus...\n");
    for (int addr = 0x08; addr <= 0x77; addr++) {
        int ret = i2c_write_read(i2c_dev, addr, NULL, 0, &dummy, 1);
        if (ret == 0) {
            printf("[I2C] Device found at 0x%02X\n", addr);
            found++;
        }
    }
    printf("[I2C] Scan complete: %d device(s) found\n", found);
}
