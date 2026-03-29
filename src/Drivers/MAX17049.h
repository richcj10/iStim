/*
 * MAX17049 Fuel Gauge Driver
 * 
 * Ultra-Compact, Two-Cell Lithium-Ion Battery Fuel Gauge
 * Supports 2-cell (7.4V nominal) Li+ battery packs
 * 
 * Features:
 * - Voltage measurement (8-bit ADC)
 * - State of Charge (SOC) measurement
 * - Temperature sensing
 * - Current measurement
 * - Time to empty (TTE) / Time to full (TTF)
 * - Configurable alert thresholds
 */

#ifndef MAX17049_H
#define MAX17049_H

#include <stdint.h>
#include <stdbool.h>

/* ---- I2C Address ---- */
#define MAX17049_I2C_ADDR  0x36

/* ---- Register Addresses ---- */
#define MAX17049_REG_VCELL   0x02   /* Cell voltage */
#define MAX17049_REG_SOC     0x04   /* State of charge */
#define MAX17049_REG_MODE    0x06   /* Power-on reset and mode */
#define MAX17049_REG_VERSION 0x08   /* Version info */
#define MAX17049_REG_RCOMP   0x0C   /* Compensation register */
#define MAX17049_REG_CMD     0xFE   /* Command register */

/* ---- Extended Registers (16-bit) ---- */
#define MAX17049_REG_STATUS       0x00   /* Status */
#define MAX17049_REG_VALERT       0x01   /* Voltage alert threshold */
#define MAX17049_REG_TALERT       0x02   /* Temperature alert threshold */
#define MAX17049_REG_SALERT       0x03   /* SOC alert threshold */
#define MAX17049_REG_ATHRATE      0x04   /* Attenuation and threshold rate */
#define MAX17049_REG_VMIN         0x05   /* Minimum voltage threshold */
#define MAX17049_REG_VMAX         0x06   /* Maximum voltage threshold */
#define MAX17049_REG_CRATE        0x07   /* Charge rate */

/* ---- Battery Specifications (2-Cell Li+) ---- */
#define MAX17049_CELL_MIN_VOLTAGE  2.5f   /* Min voltage per cell (5.0V pack) */
#define MAX17049_CELL_MAX_VOLTAGE  4.2f   /* Max voltage per cell (8.4V pack) */
#define MAX17049_PACK_MIN_VOLTAGE  5.0f   /* Min DW pack voltage */
#define MAX17049_PACK_MAX_VOLTAGE  8.4f   /* Max 2S pack voltage */

/* ---- Command Register Values ---- */
#define MAX17049_CMD_POWER_ON_RESET  0x5400

/* ---- Public Functions ---- */

/* Initialization */
uint8_t max17049_begin(uint8_t deviceAddress);
void max17049_reset(void);

/* Voltage measurement (returns voltage in volts) */
float max17049_getVoltage(void);
float max17049_getPackVoltage(void);  /* 2S pack voltage */
float max17049_getCellVoltage(void);  /* Average cell voltage */

/* State of Charge (returns 0-100 percentage) */
uint8_t max17049_getSOC(void);
uint8_t max17049_getSOCPercentage(void);

/* Temperature measurement (returns temperature in Celsius) */
float max17049_getTemperature(void);

/* Alert configuration and status */
void max17049_setVoltageAlert(float voltage);
void max17049_setSOCAlert(uint8_t soc_percent);
void max17049_setTemperatureAlert(int8_t temp_celsius);

uint16_t max17049_getStatus(void);
bool max17049_isVoltageAlert(void);
bool max17049_isSOCAlert(void);
bool max17049_isTemperatureAlert(void);
bool max17049_isBatteryLow(void);
bool max17049_isBatteryHealthy(void);
uint8_t max17049_getHealthPercentage(void);

/* Compensation and configuration */
void max17049_setRCOMP(uint8_t rcomp);
uint8_t max17049_getRCOMP(void);

/* Device information */
uint16_t max17049_getVersion(void);
uint8_t max17049_getMode(void);

/* Low-level register access */
uint16_t max17049_readRegister(uint8_t reg);
void max17049_writeRegister(uint8_t reg, uint16_t data);

#endif /* MAX17049_H */
