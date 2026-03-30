#ifndef I2C_H
#define I2C_H

void InitI2C();
int i2c_read_reg8(int addr, char reg, char *buf, char len);
int i2c_write_reg8(int addr, char reg, const char *buf, char len);
int i2c_read_reg16_be(int addr, int reg16, char *buf, char len);
void i2c_scan_bus(void);

#endif // I2C_H