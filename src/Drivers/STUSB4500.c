/*
 * STUSB4500 Power Delivery Controller Driver
 * 
 * Refactored based on SparkFun STUSB4500 Arduino Library
 * Ported to C for Zephyr RTOS on nRF52833
 * 
 * Features:
 * - USB Power Delivery negotiation (5V to 20V)
 * - 3 configurable Power Data Objects (PDOs)
 * - Per-PDO voltage/current limits
 * - NVM (Non-Volatile Memory) sector management
 * - Soft reset capability
 */

#include "STUSB4500.h"
#include "../BSP/I2C.h"
#include <stdio.h>
#include <string.h>
#include <zephyr/kernel.h>

/* ---- Global State ---- */
static uint8_t sector[5][8];          /* NVM sectors read from device */
static uint8_t readSectors = 0;       /* Flag: NVM sectors have been read */
static uint8_t _deviceAddress = STUSB4500_I2C_ADDR;

/* ---- I2C Abstraction Functions ---- */

static uint8_t i2c_write_usb_pd(uint16_t reg, uint8_t *data, uint16_t len)
{
    return i2c_write_reg8(_deviceAddress, (uint8_t)reg, data, len);
}

static uint8_t i2c_read_usb_pd(uint16_t reg, uint8_t *data, uint16_t len)
{
    return i2c_read_reg8(_deviceAddress, (uint8_t)reg, data, len);
}

/* ---- Initialization Functions ---- */

uint8_t stusb4500_begin(uint8_t deviceAddress)
{
    uint8_t buffer[1];
    
    readSectors = 0;
    _deviceAddress = deviceAddress;
    
    /* Attempt I2C communication to verify device is present */
    uint8_t error = i2c_read_usb_pd(STUSB_REG_DEVICE_ID, buffer, 1);
    
    if(error == 0 && buffer[0] == STUSB_DEVICE_ID)
    {
        printf("STUSB4500 Detected (Device ID: 0x%02x)\n", buffer[0]);
        
        /* Read NVM sectors on first successful connection */
        if(readSectors == 0)
        {
            stusb4500_read();
            readSectors = 1;
        }
        return 1; /* Device online */
    }
    
    printf("STUSB4500 NOT detected (Got 0x%02x, expected 0x%02x)\n", 
           buffer[0], STUSB_DEVICE_ID);
    return 0; /* Device not found */
}


/* ---- NVM Management ---- */

void stusb4500_read(void)
{
    uint8_t buffer[1];
    readSectors = 1;
    
    /* ---- Enter Read Mode ---- */
    /* Set Password */
    buffer[0] = FTP_CUST_PASSWORD;
    i2c_write_usb_pd(FTP_CUST_PASSWORD_REG, buffer, 1);
    
    /* NVM internal controller reset */
    buffer[0] = 0;
    i2c_write_usb_pd(FTP_CTRL_0, buffer, 1);
    
    /* Set PWR and RST_N bits */
    buffer[0] = FTP_CUST_PWR | FTP_CUST_RST_N;
    i2c_write_usb_pd(FTP_CTRL_0, buffer, 1);
    
    /* ---- Read all 5 sectors (40 bytes total) ---- */
    for(uint8_t i = 0; i < 5; i++)
    {
        /* Set PWR and RST_N bits */
        buffer[0] = FTP_CUST_PWR | FTP_CUST_RST_N;
        i2c_write_usb_pd(FTP_CTRL_0, buffer, 1);
        
        /* Set Read Sectors Opcode */
        buffer[0] = (READ & FTP_CUST_OPCODE);
        i2c_write_usb_pd(FTP_CTRL_1, buffer, 1);
        
        /* Load Read Sectors Opcode with sector index */
        buffer[0] = (i & FTP_CUST_SECT) | FTP_CUST_PWR | FTP_CUST_RST_N | FTP_CUST_REQ;
        i2c_write_usb_pd(FTP_CTRL_0, buffer, 1);
        
        /* Wait for FTP_CUST_REQ to clear (operation complete) */
        do
        {
            i2c_read_usb_pd(FTP_CTRL_0, buffer, 1);
        } while(buffer[0] & FTP_CUST_REQ);
        
        /* Read 8 bytes from RW_BUFFER sector */
        i2c_read_usb_pd(RW_BUFFER, &sector[i][0], 8);
    }
    
    /* Exit test mode (clear NVM access registers) */
    buffer[0] = FTP_CUST_RST_N;
    i2c_write_usb_pd(FTP_CTRL_0, buffer, 1);
    
    buffer[0] = 0x00;
    i2c_write_usb_pd(FTP_CUST_PASSWORD_REG, buffer, 1);
    
    /* ---- Copy NVM settings to volatile PDO registers ---- */
    
    /* PDO Number */
    stusb4500_setPdoNumber((sector[3][2] & 0x06) >> 1);
    
    /* PDO1 - fixed at 5V */
    stusb4500_setVoltage(1, 5.0);
    
    uint8_t currentValue = (sector[3][2] & 0xF0) >> 4;
    if(currentValue == 0)
        stusb4500_setCurrent(1, 0);
    else if(currentValue < 11)
        stusb4500_setCurrent(1, currentValue * 0.25 + 0.25);
    else
        stusb4500_setCurrent(1, currentValue * 0.50 - 2.50);
    
    /* PDO2 */
    stusb4500_setVoltage(2, ((sector[4][1] << 2) + (sector[4][0] >> 6)) / 20.0);
    
    currentValue = (sector[3][4] & 0x0F);
    if(currentValue == 0)
        stusb4500_setCurrent(2, 0);
    else if(currentValue < 11)
        stusb4500_setCurrent(2, currentValue * 0.25 + 0.25);
    else
        stusb4500_setCurrent(2, currentValue * 0.50 - 2.50);
    
    /* PDO3 */
    stusb4500_setVoltage(3, (((sector[4][3] & 0x03) << 8) + sector[4][2]) / 20.0);
    
    currentValue = (sector[3][5] & 0xF0) >> 4;
    if(currentValue == 0)
        stusb4500_setCurrent(3, 0);
    else if(currentValue < 11)
        stusb4500_setCurrent(3, currentValue * 0.25 + 0.25);
    else
        stusb4500_setCurrent(3, currentValue * 0.50 - 2.50);
}

void stusb4500_write(uint8_t defaultVals)
{
    if(defaultVals == 0)
    {
        /* ---- Write current volatile register values to NVM ---- */
        uint8_t nvmCurrent[3] = {0, 0, 0};
        float voltage[3] = {0, 0, 0};
        uint32_t digitalVoltage = 0;
        
        /* Load current values from volatile PDO memory into NVM format */
        for(uint8_t i = 0; i < 3; i++)
        {
            uint32_t pdoData = stusb4500_readPDO(i + 1);
            float current = (pdoData & 0x3FF) * 0.01; /* 10mA resolution */
            
            if(current > 5.0)
                current = 5.0;
            
            /* Convert current to 4-bit NVM value:
             * 0.5-3.0A: 0.25A steps
             * 3.0-5.0A: 0.50A steps
             */
            if(current < 0.5)
                nvmCurrent[i] = 0;
            else if(current <= 3.0)
                nvmCurrent[i] = (4 * current) - 1;
            else
                nvmCurrent[i] = (2 * current) + 5;
            
            /* Extract voltage from PDO (bits 10:19, 50mV resolution) */
            digitalVoltage = (pdoData >> 10) & 0x3FF;
            voltage[i] = digitalVoltage / 20.0;
            
            /* Constrain voltage to 5-20V */
            if(voltage[i] < 5.0)
                voltage[i] = 5.0;
            else if(voltage[i] > 20.0)
                voltage[i] = 20.0;
        }
        
        /* ---- Update sector data with new values ---- */
        
        /* PDO1 current (sector 3, byte 2, bits 4:7) */
        sector[3][2] &= 0x0F;
        sector[3][2] |= (nvmCurrent[0] << 4);
        
        /* PDO2 current (sector 3, byte 4, bits 0:3) */
        sector[3][4] &= 0xF0;
        sector[3][4] |= nvmCurrent[1];
        
        /* PDO3 current (sector 3, byte 5, bits 4:7) */
        sector[3][5] &= 0x0F;
        sector[3][5] |= (nvmCurrent[2] << 4);
        
        /* PDO1 voltage is fixed at 5V and cannot be changed */
        
        /* PDO2 voltage (10-bit, bits 9:2 in sector[4][1], bits 0:1 in sector[4][0] bits 6:7) */
        digitalVoltage = (uint32_t)(voltage[1] * 20);
        sector[4][0] &= 0x3F;
        sector[4][0] |= ((digitalVoltage & 0x03) << 6);
        sector[4][1] = (digitalVoltage >> 2);
        
        /* PDO3 voltage (10-bit, bits 8:9 in sector[4][3], bits 0:7 in sector[4][2]) */
        digitalVoltage = (uint32_t)(voltage[2] * 20);
        sector[4][2] = 0xFF & digitalVoltage;
        sector[4][3] &= 0xFC;
        sector[4][3] |= (digitalVoltage >> 8);
        
        /* Update PDO number in NVM (sector 3, byte 2, bits 1:2) */
        uint8_t buffer[1];
        i2c_read_usb_pd(DPM_PDO_NUMB, buffer, 1);
        sector[3][2] &= 0xF9;
        sector[3][2] |= (buffer[0] << 1);
        
        /* Write updated sectors to NVM */
        uint8_t error = stusb4500_CUST_EnterWriteMode(SECTOR_0 | SECTOR_1 | 
                                                      SECTOR_2 | SECTOR_3 | SECTOR_4);
        if(error == 0)
        {
            stusb4500_CUST_WriteSector(0, &sector[0][0]);
            stusb4500_CUST_WriteSector(1, &sector[1][0]);
            stusb4500_CUST_WriteSector(2, &sector[2][0]);
            stusb4500_CUST_WriteSector(3, &sector[3][0]);
            stusb4500_CUST_WriteSector(4, &sector[4][0]);
            stusb4500_CUST_ExitTestMode();
            printf("STUSB4500 NVM write complete\n");
        }
        else
        {
            printf("STUSB4500 NVM write failed (error: %d)\n", error);
        }
    }
    else
    {
        /* Write default NVM values */
        uint8_t default_sector[5][8] = 
        {
            {0x00, 0x00, 0xB0, 0xAA, 0x00, 0x45, 0x00, 0x00},
            {0x10, 0x40, 0x9C, 0x1C, 0xFF, 0x01, 0x3C, 0xDF},
            {0x02, 0x40, 0x0F, 0x00, 0x32, 0x00, 0xFC, 0xF1},
            {0x00, 0x19, 0x56, 0xAF, 0xF5, 0x35, 0x5F, 0x00},
            {0x00, 0x4B, 0x90, 0x21, 0x43, 0x00, 0x40, 0xFB}
        };
        
        uint8_t error = stusb4500_CUST_EnterWriteMode(SECTOR_0 | SECTOR_1 | 
                                                      SECTOR_2 | SECTOR_3 | SECTOR_4);
        if(error == 0)
        {
            stusb4500_CUST_WriteSector(0, &default_sector[0][0]);
            stusb4500_CUST_WriteSector(1, &default_sector[1][0]);
            stusb4500_CUST_WriteSector(2, &default_sector[2][0]);
            stusb4500_CUST_WriteSector(3, &default_sector[3][0]);
            stusb4500_CUST_WriteSector(4, &default_sector[4][0]);
            stusb4500_CUST_ExitTestMode();
            printf("STUSB4500 default settings written to NVM\n");
        }
    }
}

void STUSB4500Config()
{
  /* Set PDO2 to 9V/2A with overvoltage protection at 20% */
  stusb4500_setVoltage(2, 9.0);
  stusb4500_setCurrent(2, 2.0);
  stusb4500_setUpperVoltageLimit(2, 20);  /* OVP */
  stusb4500_setLowerVoltageLimit(2, 20);  /* UVP */
  
  /* Set PDO3 to 9V/2A with overvoltage protection */
  stusb4500_setVoltage(3, 9.0);
  stusb4500_setCurrent(3, 2.0);
  stusb4500_setUpperVoltageLimit(3, 20);  /* OVP */
  stusb4500_setLowerVoltageLimit(3, 20);  /* UVP */
  
  /* Enable 3 PDOs */
  stusb4500_setPdoNumber(3);
}

void STUSB450Debug(void)
{
    printf("STUSB4500 Debug Info:\n");
    printf("  PDO Count: %d\n", stusb4500_getPdoNumber());
    printf("  PDO1: %.1fV @ %.2fA\n", (double)stusb4500_getVoltage(1), (double)stusb4500_getCurrent(1));
    printf("  PDO2: %.1fV @ %.2fA\n", (double)stusb4500_getVoltage(2), (double)stusb4500_getCurrent(2));
    printf("  PDO3: %.1fV @ %.2fA\n", (double)stusb4500_getVoltage(3), (double)stusb4500_getCurrent(3));
    printf("  Flex Current: %.2fA\n", (double)stusb4500_getFlexCurrent());
    
    stusb4500_softReset();
}


/* ---- PDO Read/Write Functions ---- */

uint32_t stusb4500_readPDO(uint8_t pdo_numb)
{
    uint32_t pdoData = 0;
    uint8_t buffer[4];
    
    /* PDO registers: PDO1@0x85, PDO2@0x89, PDO3@0x8D */
    i2c_read_usb_pd(0x85 + ((pdo_numb - 1) * 4), buffer, 4);
    
    /* Combine 4 bytes into 32-bit little-endian value */
    for(uint8_t i = 0; i < 4; i++)
    {
        uint32_t temp = buffer[i];
        pdoData |= (temp << (i * 8));
    }
    
    return pdoData;
}

void stusb4500_writePDO(uint8_t pdo_numb, uint32_t pdoData)
{
    uint8_t buffer[4];
    
    buffer[0] = (pdoData) & 0xFF;
    buffer[1] = (pdoData >> 8) & 0xFF;
    buffer[2] = (pdoData >> 16) & 0xFF;
    buffer[3] = (pdoData >> 24) & 0xFF;
    
    i2c_write_usb_pd(0x85 + ((pdo_numb - 1) * 4), buffer, 4);
}

/* ---- PDO Voltage Configuration ---- */

void stusb4500_setVoltage(uint8_t pdo_numb, float voltage)
{
    if(pdo_numb < 1)
        pdo_numb = 1;
    else if(pdo_numb > 3)
        pdo_numb = 3;
    
    /* Constrain voltage to 5-20V (50mV resolution) */
    if(voltage < 5)
        voltage = 5;
    else if(voltage > 20)
        voltage = 20;
    
    /* PDO1 is fixed at 5V */
    if(pdo_numb == 1)
        voltage = 5;
    
    /* Convert to register format (50mV units) */
    voltage *= 20;
    
    /* Read current PDO, replace voltage bits, write back */
    uint32_t pdoData = stusb4500_readPDO(pdo_numb);
    pdoData &= ~(0xFFC00);  /* Clear bits 10:19 */
    pdoData |= ((uint32_t)voltage << 10);
    stusb4500_writePDO(pdo_numb, pdoData);
}

float stusb4500_getVoltage(uint8_t pdo_numb)
{
    float voltage = 0;
    uint32_t pdoData = stusb4500_readPDO(pdo_numb);
    
    pdoData = (pdoData >> 10) & 0x3FF;  /* Extract voltage bits */
    voltage = pdoData / 20.0;           /* Convert to volts */
    
    return voltage;
}

/* ---- PDO Current Configuration ---- */

void stusb4500_setCurrent(uint8_t pdo_numb, float current)
{
    /* Convert current to 10mA resolution */
    current /= 0.01;
    
    uint32_t intCurrent = (uint32_t)current;
    intCurrent &= 0x3FF;  /* Mask to 10 bits */
    
    /* Read current PDO, replace current bits, write back */
    uint32_t pdoData = stusb4500_readPDO(pdo_numb);
    pdoData &= ~(0x3FF);  /* Clear bits 0:9 */
    pdoData |= intCurrent;
    stusb4500_writePDO(pdo_numb, pdoData);
}

float stusb4500_getCurrent(uint8_t pdo_numb)
{
    uint32_t pdoData = stusb4500_readPDO(pdo_numb);
    pdoData &= 0x3FF;  /* Extract current bits (10mA resolution) */
    
    return pdoData * 0.01;
}


/* ---- Voltage Limit Protection ---- */

void stusb4500_setLowerVoltageLimit(uint8_t pdo_numb, uint8_t value)
{
    /* Constrain to 5-20% (1% steps) */
    if(value < 5)
        value = 5;
    else if(value > 20)
        value = 20;
    
    /* PDO1 lower limit is fixed at 3.3V */
    
    if(pdo_numb == 2)  /* UVLO2 */
    {
        /* Sector 3, byte 4, bits 4:7 */
        sector[3][4] &= 0x0F;
        sector[3][4] |= ((value - 5) << 4);
    }
    else if(pdo_numb == 3)  /* UVLO3 */
    {
        /* Sector 3, byte 6, bits 0:3 */
        sector[3][6] &= 0xF0;
        sector[3][6] |= (value - 5);
    }
}

uint8_t stusb4500_getLowerVoltageLimit(uint8_t pdo_numb)
{
    if(pdo_numb == 1)
    {
        return 0;  /* PDO1 has fixed 3.3V lower limit */
    }
    else if(pdo_numb == 2)
    {
        return (sector[3][4] >> 4) + 5;
    }
    else  /* PDO3 */
    {
        return (sector[3][6] & 0x0F) + 5;
    }
}

void stusb4500_setUpperVoltageLimit(uint8_t pdo_numb, uint8_t value)
{
    /* Constrain to 5-20% (1% steps) */
    if(value < 5)
        value = 5;
    else if(value > 20)
        value = 20;
    
    if(pdo_numb == 1)  /* OVLO1 */
    {
        /* Sector 3, byte 3, bits 4:7 */
        sector[3][3] &= 0x0F;
        sector[3][3] |= ((value - 5) << 4);
    }
    else if(pdo_numb == 2)  /* OVLO2 */
    {
        /* Sector 3, byte 5, bits 0:3 */
        sector[3][5] &= 0xF0;
        sector[3][5] |= (value - 5);
    }
    else if(pdo_numb == 3)  /* OVLO3 */
    {
        /* Sector 3, byte 6, bits 4:7 */
        sector[3][6] &= 0x0F;
        sector[3][6] |= ((value - 5) << 4);
    }
}

uint8_t stusb4500_getUpperVoltageLimit(uint8_t pdo_numb)
{
    if(pdo_numb == 1)
    {
        return (sector[3][3] >> 4) + 5;
    }
    else if(pdo_numb == 2)
    {
        return (sector[3][5] & 0x0F) + 5;
    }
    else  /* PDO3 */
    {
        return (sector[3][6] >> 4) + 5;
    }
}

/* ---- Flexible Current Limit ---- */

void stusb4500_setFlexCurrent(float value)
{
    /* Constrain to 0-5A (10mA resolution) */
    if(value > 5)
        value = 5;
    else if(value < 0)
        value = 0;
    
    uint16_t flex_val = (uint16_t)(value * 100);
    
    /* Sector 4, byte 3, bits 2:8 and sector 4, byte 4, bits 0:3 */
    sector[4][3] &= 0x03;
    sector[4][3] |= ((flex_val & 0x3F) << 2);
    
    sector[4][4] &= 0xF0;
    sector[4][4] |= ((flex_val & 0x3C0) >> 6);
}

float stusb4500_getFlexCurrent(void)
{
    uint16_t digitalValue = ((sector[4][4] & 0x0F) << 6) + 
                            ((sector[4][3] & 0xFC) >> 2);
    return digitalValue / 100.0;
}


/* ---- PDO Configuration ---- */

void stusb4500_setPdoNumber(uint8_t value)
{
    uint8_t buffer[1];
    
    if(value > 3)
        value = 3;
    
    buffer[0] = value;
    i2c_write_usb_pd(DPM_PDO_NUMB, buffer, 1);
}

uint8_t stusb4500_getPdoNumber(void)
{
    uint8_t buffer[1];
    i2c_read_usb_pd(DPM_PDO_NUMB, buffer, 1);
    
    return buffer[0] & 0x07;
}

/* ---- Power Capabilities ---- */

void stusb4500_setExternalPower(uint8_t value)
{
    if(value != 0)
        value = 1;
    
    /* Sector 3, byte 2, bit 3 */
    sector[3][2] &= 0xF7;
    sector[3][2] |= (value << 3);
}

uint8_t stusb4500_getExternalPower(void)
{
    return (sector[3][2] & 0x08) >> 3;
}

void stusb4500_setUsbCommCapable(uint8_t value)
{
    if(value != 0)
        value = 1;
    
    /* Sector 3, byte 2, bit 0 */
    sector[3][2] &= 0xFE;
    sector[3][2] |= value;
}

uint8_t stusb4500_getUsbCommCapable(void)
{
    return sector[3][2] & 0x01;
}

void stusb4500_setConfigOkGpio(uint8_t value)
{
    if(value < 2)
        value = 0;
    else if(value > 3)
        value = 3;
    
    /* Sector 4, byte 4, bits 5:6 */
    sector[4][4] &= 0x9F;
    sector[4][4] |= (value << 5);
}

uint8_t stusb4500_getConfigOkGpio(void)
{
    return (sector[4][4] & 0x60) >> 5;
}

void stusb4500_setGpioCtrl(uint8_t value)
{
    if(value > 3)
        value = 3;
    
    /* Sector 1, byte 0, bits 4:5 */
    sector[1][0] &= 0xCF;
    sector[1][0] |= (value << 4);
}

uint8_t stusb4500_getGpioCtrl(void)
{
    return (sector[1][0] & 0x30) >> 4;
}

void stusb4500_setPowerAbove5vOnly(uint8_t value)
{
    if(value != 0)
        value = 1;
    
    /* Sector 4, byte 6, bit 3 */
    sector[4][6] &= 0xF7;
    sector[4][6] |= (value << 3);
}

uint8_t stusb4500_getPowerAbove5vOnly(void)
{
    return (sector[4][6] & 0x08) >> 3;
}

void stusb4500_setReqSrcCurrent(uint8_t value)
{
    if(value != 0)
        value = 1;
    
    /* Sector 4, byte 6, bit 4 */
    sector[4][6] &= 0xEF;
    sector[4][6] |= (value << 4);
}

uint8_t stusb4500_getReqSrcCurrent(void)
{
    return (sector[4][6] & 0x10) >> 4;
}


/* ---- System Control ---- */

void stusb4500_softReset(void)
{
    uint8_t buffer[1];
    
    /* Send soft reset command */
    buffer[0] = STUSB_SOFT_RESET_MSG;
    i2c_write_usb_pd(TX_HEADER_LOW, buffer, 1);
    
    /* Send command to execute */
    buffer[0] = STUSB_PD_CMD_SEND;
    i2c_write_usb_pd(PD_COMMAND_CTRL, buffer, 1);
}

/* ---- NVM Write Mode Functions ---- */

uint8_t stusb4500_CUST_EnterWriteMode(unsigned char erasedSector)
{
    uint8_t buffer[1];
    
    /* Set password */
    buffer[0] = FTP_CUST_PASSWORD;
    if(i2c_write_usb_pd(FTP_CUST_PASSWORD_REG, buffer, 1) != 0)
        return -1;
    
    /* Clear RW_BUFFER */
    buffer[0] = 0;
    if(i2c_write_usb_pd(RW_BUFFER, buffer, 1) != 0)
        return -1;
    
    /* NVM Power-up Sequence */
    buffer[0] = 0;
    if(i2c_write_usb_pd(FTP_CTRL_0, buffer, 1) != 0)
        return -1;
    
    buffer[0] = FTP_CUST_PWR | FTP_CUST_RST_N;
    if(i2c_write_usb_pd(FTP_CTRL_0, buffer, 1) != 0)
        return -1;
    
    /* Erase sectors */
    buffer[0] = ((erasedSector << 3) & FTP_CUST_SER) | (WRITE_SER & FTP_CUST_OPCODE);
    if(i2c_write_usb_pd(FTP_CTRL_1, buffer, 1) != 0)
        return -1;
    
    buffer[0] = FTP_CUST_PWR | FTP_CUST_RST_N | FTP_CUST_REQ;
    if(i2c_write_usb_pd(FTP_CTRL_0, buffer, 1) != 0)
        return -1;
    
    /* Wait for erase to complete */
    do
    {
        k_msleep(500);
        if(i2c_read_usb_pd(FTP_CTRL_0, buffer, 1) != 0)
            return -1;
    } while(buffer[0] & FTP_CUST_REQ);
    
    /* Soft program sector */
    buffer[0] = SOFT_PROG_SECTOR & FTP_CUST_OPCODE;
    if(i2c_write_usb_pd(FTP_CTRL_1, buffer, 1) != 0)
        return -1;
    
    buffer[0] = FTP_CUST_PWR | FTP_CUST_RST_N | FTP_CUST_REQ;
    if(i2c_write_usb_pd(FTP_CTRL_0, buffer, 1) != 0)
        return -1;
    
    /* Wait for soft program to complete */
    do
    {
        if(i2c_read_usb_pd(FTP_CTRL_0, buffer, 1) != 0)
            return -1;
    } while(buffer[0] & FTP_CUST_REQ);
    
    /* Erase sector operation */
    buffer[0] = ERASE_SECTOR & FTP_CUST_OPCODE;
    if(i2c_write_usb_pd(FTP_CTRL_1, buffer, 1) != 0)
        return -1;
    
    buffer[0] = FTP_CUST_PWR | FTP_CUST_RST_N | FTP_CUST_REQ;
    if(i2c_write_usb_pd(FTP_CTRL_0, buffer, 1) != 0)
        return -1;
    
    /* Wait for erase to complete */
    do
    {
        if(i2c_read_usb_pd(FTP_CTRL_0, buffer, 1) != 0)
            return -1;
    } while(buffer[0] & FTP_CUST_REQ);
    
    return 0;
}

uint8_t stusb4500_CUST_WriteSector(uint8_t sectorNum, uint8_t *sectorData)
{
    uint8_t buffer[1];
    
    /* Write 8 bytes of data to RW_BUFFER */
    if(i2c_write_usb_pd(RW_BUFFER, sectorData, 8) != 0)
        return -1;
    
    /* Set PWR and RST_N bits */
    buffer[0] = FTP_CUST_PWR | FTP_CUST_RST_N;
    if(i2c_write_usb_pd(FTP_CTRL_0, buffer, 1) != 0)
        return -1;
    
    /* Set Write to PL Opcode */
    buffer[0] = WRITE_PL & FTP_CUST_OPCODE;
    if(i2c_write_usb_pd(FTP_CTRL_1, buffer, 1) != 0)
        return -1;
    
    /* Load Write to PL Opcode */
    buffer[0] = FTP_CUST_PWR | FTP_CUST_RST_N | FTP_CUST_REQ;
    if(i2c_write_usb_pd(FTP_CTRL_0, buffer, 1) != 0)
        return -1;
    
    /* Wait for write to PL to complete */
    do
    {
        if(i2c_read_usb_pd(FTP_CTRL_0, buffer, 1) != 0)
            return -1;
    } while(buffer[0] & FTP_CUST_REQ);
    
    /* Set Prog Sectors Opcode */
    buffer[0] = PROG_SECTOR & FTP_CUST_OPCODE;
    if(i2c_write_usb_pd(FTP_CTRL_1, buffer, 1) != 0)
        return -1;
    
    /* Load Prog Sectors Opcode with sector number */
    buffer[0] = (sectorNum & FTP_CUST_SECT) | FTP_CUST_PWR | FTP_CUST_RST_N | FTP_CUST_REQ;
    if(i2c_write_usb_pd(FTP_CTRL_0, buffer, 1) != 0)
        return -1;
    
    /* Wait for program to complete */
    do
    {
        if(i2c_read_usb_pd(FTP_CTRL_0, buffer, 1) != 0)
            return -1;
    } while(buffer[0] & FTP_CUST_REQ);
    
    return 0;
}

uint8_t stusb4500_CUST_ExitTestMode(void)
{
    uint8_t buffer[1];
    
    /* Clear RW_BUFFER */
    buffer[0] = 0;
    if(i2c_write_usb_pd(RW_BUFFER, buffer, 1) != 0)
        return -1;
    
    /* NVM internal controller reset */
    buffer[0] = 0;
    if(i2c_write_usb_pd(FTP_CTRL_0, buffer, 1) != 0)
        return -1;
    
    /* Set PWR and RST_N bits */
    buffer[0] = FTP_CUST_PWR | FTP_CUST_RST_N;
    if(i2c_write_usb_pd(FTP_CTRL_0, buffer, 1) != 0)
        return -1;
    
    /* Exit test mode */
    buffer[0] = FTP_CUST_RST_N;
    if(i2c_write_usb_pd(FTP_CTRL_0, buffer, 1) != 0)
        return -1;
    
    /* Clear password */
    buffer[0] = 0x00;
    if(i2c_write_usb_pd(FTP_CUST_PASSWORD_REG, buffer, 1) != 0)
        return -1;
    
    return 0;
}

/* ---- Legacy Compatibility Functions ---- */

void InitstUSB4500(void)
{
    if(stusb4500_begin(STUSB4500_I2C_ADDR))
    {
        printf("STUSB4500 initialized successfully\n");
    }
    else
    {
        printf("STUSB4500 initialization failed\n");
    }
}