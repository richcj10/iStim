#ifndef I2C_H
#define I2C_H

#include <stdint.h>

void InitI2C();
int i2c_read_reg8(uint16_t addr, uint8_t reg, uint8_t *buf, uint8_t len);
int i2c_write_reg8(uint16_t addr, uint8_t reg, const uint8_t *buf, uint8_t len);
int i2c_read_reg16_be(int addr, int reg16, char *buf, char len);
void i2c_scan_bus(void);

#endif // I2C_H