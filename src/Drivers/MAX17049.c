/*
 * MAX17049 Fuel Gauge Driver Implementation
 * 
 * Two-Cell Lithium-Ion Battery Fuel Gauge
 * Optimized for 2S (7.4V nominal) battery packs
 */

#include "MAX17049.h"
#include "../BSP/I2C.h"
#include <stdio.h>
#include <math.h>
#include <zephyr/kernel.h>

/* ---- Global State ---- */
static uint8_t _deviceAddress = MAX17049_I2C_ADDR;
static uint16_t _lastSOC = 0;
static uint16_t _lastVoltage = 0;

/* ---- I2C Communication Functions ---- */

static uint8_t max17049_i2c_read(uint8_t reg, uint8_t *data, uint16_t len)
{
    return i2c_read_reg8(_deviceAddress, reg, data, len);
}

static uint8_t max17049_i2c_write(uint8_t reg, uint8_t *data, uint16_t len)
{
    return i2c_write_reg8(_deviceAddress, reg, data, len);
}

/* ---- Register Access Functions ---- */

uint16_t max17049_readRegister(uint8_t reg)
{
    uint8_t buffer[2];
    
    if(max17049_i2c_read(reg, buffer, 2) != 0)
        return 0;
    
    /* MAX17049 uses big-endian format for 16-bit registers */
    return ((uint16_t)buffer[0] << 8) | buffer[1];
}

void max17049_writeRegister(uint8_t reg, uint16_t data)
{
    uint8_t buffer[2];
    
    /* Big-endian format */
    buffer[0] = (data >> 8) & 0xFF;
    buffer[1] = data & 0xFF;
    
    max17049_i2c_write(reg, buffer, 2);
}

/* ---- Initialization ---- */

uint8_t max17049_begin(uint8_t deviceAddress)
{
    _deviceAddress = deviceAddress;
    
    /* Verify device presence by reading version register */
    uint16_t version = max17049_readRegister(MAX17049_REG_VERSION);
    
    if(version != 0x0000 && version != 0xFFFF)
    {
        printf("MAX17049 Detected (Version: 0x%04x)\n", version);
        
        /* Clear any existing alerts */
        max17049_writeRegister(MAX17049_REG_STATUS, 0x0000);
        
        k_msleep(100);
        
        return 1; /* Device online */
    }
    
    printf("MAX17049 NOT detected (Version: 0x%04x)\n", version);
    return 0; /* Device not found */
}

void max17049_reset(void)
{
    /* Send power-on reset command */
    max17049_writeRegister(MAX17049_REG_CMD, MAX17049_CMD_POWER_ON_RESET);
    k_msleep(200);
}

/* ---- Voltage Measurement ---- */

float max17049_getVoltage(void)
{
    return max17049_getPackVoltage();
}

float max17049_getPackVoltage(void)
{
    uint16_t raw = max17049_readRegister(MAX17049_REG_VCELL);
    
    /* VCELL Register Format:
     * Bit 15-4: ADC value (13-bit, 0-8191)
     * Bit 3-0: Unused
     * Each LSB = 1.25mV per cell
     * For 2-cell pack: multiply by 2
     * Voltage(V) = (ADC_value * 1.25mV * 2) / 1000
     */
    
    float voltage = ((float)(raw >> 4)) * 1.25f * 2.0f / 1000.0f;
    _lastVoltage = raw;
    
    return voltage;
}

float max17049_getCellVoltage(void)
{
    /* Return average voltage per cell (2 cells) */
    return max17049_getPackVoltage() / 2.0f;
}

/* ---- State of Charge Measurement ---- */

uint8_t max17049_getSOC(void)
{
    uint16_t raw = max17049_readRegister(MAX17049_REG_SOC);
    _lastSOC = raw;
    
    return (uint8_t)((raw >> 8) & 0xFF);
}

uint8_t max17049_getSOCPercentage(void)
{
    /* SOC register returns percentage directly (0-100) */
    return max17049_getSOC();
}

/* ---- Temperature Measurement ---- */

float max17049_getTemperature(void)
{
    uint8_t buffer[2];
    
    if(max17049_i2c_read(0x08, buffer, 2) != 0)
        return 0.0f;
    
    /* Temperature Register Format:
     * Byte 0 (MSB): Integer part (0-95°C, can be negative)
     * Byte 1 (LSB): Fractional part (0.0-0.5°C resolution)
     * 
     * Bit 7 of MSB: Sign bit (1 = negative)
     */
    
    int8_t temp_int = (int8_t)buffer[0];
    uint8_t temp_frac = buffer[1] >> 7;  /* 0 or 1 (represents 0.0 or 0.5) */
    
    float temperature = (float)temp_int + (temp_frac * 0.5f);
    
    return temperature;
}

/* ---- Alert Configuration ---- */

void max17049_setVoltageAlert(float voltage)
{
    /* VALERT Register: Voltage alert threshold
     * Bit 15-8: Voltage threshold (LSB = 20mV)
     * Bit 7-0: Alert min/max indicators
     */
    
    uint8_t voltage_threshold = (uint8_t)((voltage / 5.12f) * 256.0f);
    uint16_t alert_value = (voltage_threshold << 8) | 0x0000;
    
    max17049_writeRegister(MAX17049_REG_VALERT, alert_value);
}

void max17049_setSOCAlert(uint8_t soc_percent)
{
    /* SALERT Register: SOC alert threshold
     * Bit 15-8: Alert threshold (0-100)
     * Bit 7: Alert enable flag
     */
    
    if(soc_percent > 100)
        soc_percent = 100;
    
    uint16_t alert_value = (soc_percent << 8) | 0x0080;
    max17049_writeRegister(MAX17049_REG_SALERT, alert_value);
}

void max17049_setTemperatureAlert(int8_t temp_celsius)
{
    /* TALERT Register: Temperature alert threshold
     * Bit 15-8: Alert threshold (signed)
     * Bit 7: Alert enable flag
     */
    
    uint16_t alert_value = ((((uint16_t)temp_celsius) & 0xFF) << 8) | 0x0080;
    max17049_writeRegister(MAX17049_REG_TALERT, alert_value);
}

/* ---- Alert Status ---- */

uint16_t max17049_getStatus(void)
{
    return max17049_readRegister(MAX17049_REG_STATUS);
}

bool max17049_isVoltageAlert(void)
{
    uint16_t status = max17049_getStatus();
    return (status & 0x0001) != 0;
}

bool max17049_isSOCAlert(void)
{
    uint16_t status = max17049_getStatus();
    return (status & 0x0002) != 0;
}

bool max17049_isTemperatureAlert(void)
{
    uint16_t status = max17049_getStatus();
    return (status & 0x0004) != 0;
}

bool max17049_isBatteryLow(void)
{
    /* Battery low: SOC < 10% or Voltage < 5.0V (min for 2S) */
    uint8_t soc = max17049_getSOCPercentage();
    float voltage = max17049_getPackVoltage();
    
    return (soc < 10) || (voltage < MAX17049_PACK_MIN_VOLTAGE);
}

/* ---- Compensation and Configuration ---- */

void max17049_setRCOMP(uint8_t rcomp)
{
    /* RCOMP Register: Temperature compensation
     * 
     * For 2S Li+ at 25°C nominal, typical RCOMP = 0x5F
     * Adjustments for temperature:
     * RCOMP(T) = RCOMP_0 + (T - 25) * Temp_Coefficient
     * 
     * Common values:
     * 0x97: -10°C
     * 0x9C: -5°C
     * 0xA1: 0°C
     * 0x5F: 25°C
     * 0x4F: 50°C
     */
    
    uint8_t buffer[1];
    buffer[0] = rcomp;
    max17049_i2c_write(MAX17049_REG_RCOMP, buffer, 1);
}

uint8_t max17049_getRCOMP(void)
{
    uint8_t buffer[1];
    
    if(max17049_i2c_read(MAX17049_REG_RCOMP, buffer, 1) != 0)
        return 0;
    
    return buffer[0];
}

/* ---- Device Information ---- */

uint16_t max17049_getVersion(void)
{
    return max17049_readRegister(MAX17049_REG_VERSION);
}

uint8_t max17049_getMode(void)
{
    uint8_t buffer[1];
    
    if(max17049_i2c_read(MAX17049_REG_MODE, buffer, 1) != 0)
        return 0;
    
    return buffer[0];
}

/* ---- Battery Health and Diagnostics ---- */

bool max17049_isBatteryHealthy(void)
{
    /* Battery is healthy if:
     * 1. No temperature alerts
     * 2. No voltage alerts
     * 3. Voltage within operating range
     * 4. Temperature within operating range
     */
    
    float voltage = max17049_getPackVoltage();
    float temperature = max17049_getTemperature();
    
    bool voltage_ok = (voltage >= MAX17049_PACK_MIN_VOLTAGE) && 
                      (voltage <= MAX17049_PACK_MAX_VOLTAGE);
    bool temp_ok = (temperature >= -10.0f) && (temperature <= 60.0f);
    bool no_alerts = !max17049_isTemperatureAlert() && 
                     !max17049_isVoltageAlert();
    
    return voltage_ok && temp_ok && no_alerts;
}

uint8_t max17049_getHealthPercentage(void)
{
    /* Return overall battery health as percentage (0-100)
     * Based on: SOC, voltage, and temperature deviations
     */
    
    uint8_t soc = max17049_getSOCPercentage();
    float voltage = max17049_getPackVoltage();
    float temperature = max17049_getTemperature();
    
    /* Start with SOC value */
    uint8_t health = soc;
    
    /* Penalize for voltage below nominal */
    if(voltage < MAX17049_PACK_MAX_VOLTAGE - 1.0f)
        health = (health * 90) / 100;
    
    /* Penalize for temperature extremes */
    if(temperature < 0.0f || temperature > 50.0f)
        health = (health * 80) / 100;
    
    return health;
}

void max17049_printStatus(void)
{
    printf("=== MAX17049 Battery Status ===\n");
    printf("Voltage:     %.2fV\n", (double)max17049_getPackVoltage());
    printf("Cell Voltage: %.2fV\n", (double)max17049_getCellVoltage());
    printf("SOC:         %d%%\n", max17049_getSOCPercentage());
    printf("Temperature: %.1f°C\n", (double)max17049_getTemperature());
    printf("Health:      %d%%\n", max17049_getHealthPercentage());
    printf("Status:      0x%04x\n", max17049_getStatus());
    printf("RCOMP:       0x%02x\n", max17049_getRCOMP());
    
    if(max17049_isBatteryLow())
        printf("⚠️  BATTERY LOW\n");
    if(max17049_isVoltageAlert())
        printf("⚠️  VOLTAGE ALERT\n");
    if(max17049_isSOCAlert())
        printf("⚠️  SOC ALERT\n");
    if(max17049_isTemperatureAlert())
        printf("⚠️  TEMPERATURE ALERT\n");
    printf("===============================\n");
}
