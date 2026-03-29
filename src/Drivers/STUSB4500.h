#ifndef STUSB4500_H
#define STUSB4500_H

#include <stdint.h>
#include <stdbool.h>

/* Default 7-bit I2C address */
#ifndef STUSB4500_I2C_ADDR
#define STUSB4500_I2C_ADDR 0x2B
#endif

/* ---- Key registers ---- */
/* Alerts & masks */
#define STUSB_REG_ALERT_STATUS_1        0x0B
#define STUSB_REG_ALERT_STATUS_1_MASK   0x0C

/* Port/Type-C/CC status */
#define STUSB_REG_PORT_STATUS_0         0x0D
#define STUSB_REG_PORT_STATUS_1         0x0E
#define STUSB_REG_TYPEC_MON_STATUS_0    0x0F
#define STUSB_REG_TYPEC_MON_STATUS_1    0x10
#define STUSB_REG_CC_STATUS             0x11
#define STUSB_REG_CC_HW_FAULT_STATUS_0  0x12
#define STUSB_REG_PRT_STATUS            0x16

/* PD command */
#define STUSB_REG_PD_COMMAND_CTRL       0x1A
#define STUSB_PD_CMD_SEND               0x26

/* RX buffer for incoming PD messages (SRC PDOs live here at attach) */
#define STUSB_REG_RX_BUFFER_START       0x31
#define STUSB_REG_RX_BUFFER_END         0x4E

/* Soft-reset header & TX */
#define STUSB_REG_TX_HEADER_LOW         0x51
#define STUSB_SOFT_RESET_MSG            0x0D

/* DPM / PDO controls */
#define STUSB_REG_DPM_PDO_NUMB          0x70

/* Sink PDO registers (each 32-bit, little-endian) */
#define STUSB_REG_SNK_PDO1              0x85
#define STUSB_REG_SNK_PDO2              0x89
#define STUSB_REG_SNK_PDO3              0x8D

/* RDO status (active contract readback) */
#define STUSB_REG_RDO_STATUS0           0x91

/* Device ID */
#define STUSB_REG_DEVICE_ID             0x2F
#define STUSB_DEVICE_ID                 0x25

/* FTP / NVM control */
#define FTP_CUST_PASSWORD_REG           0x95
#define FTP_CUST_PASSWORD               0x47

#define FTP_CTRL_0             0x96
#define FTP_CUST_PWR           0x80 
#define FTP_CUST_RST_N         0x40
#define FTP_CUST_REQ           0x10
#define FTP_CUST_SECT          0x07
#define FTP_CTRL_1             0x97
#define FTP_CUST_SER           0xF8
#define FTP_CUST_OPCODE        0x07
#define RW_BUFFER              0x53
#define TX_HEADER_LOW          0x51
#define PD_COMMAND_CTRL        0x1A
#define DPM_PDO_NUMB           0x70

#define READ                   0x00
#define WRITE_PL               0x01
#define WRITE_SER              0x02
#define ERASE_SECTOR           0x05
#define PROG_SECTOR            0x06
#define SOFT_PROG_SECTOR       0x07

#define SECTOR_0               0x01
#define SECTOR_1               0x02
#define SECTOR_2               0x04
#define SECTOR_3               0x08
#define SECTOR_4               0x10

/* ---- Public API Functions ---- */
uint8_t stusb4500_begin(uint8_t deviceAddress);
void stusb4500_read(void);
void stusb4500_write(uint8_t defaultVals);

/* PDO voltage and current configuration */
void stusb4500_setVoltage(uint8_t pdo_numb, float voltage);
void stusb4500_setCurrent(uint8_t pdo_numb, float current);
float stusb4500_getVoltage(uint8_t pdo_numb);
float stusb4500_getCurrent(uint8_t pdo_numb);

/* Voltage limit protection */
void stusb4500_setLowerVoltageLimit(uint8_t pdo_numb, uint8_t value);
void stusb4500_setUpperVoltageLimit(uint8_t pdo_numb, uint8_t value);
uint8_t stusb4500_getLowerVoltageLimit(uint8_t pdo_numb);
uint8_t stusb4500_getUpperVoltageLimit(uint8_t pdo_numb);

/* Flexible current limit */
void stusb4500_setFlexCurrent(float value);
float stusb4500_getFlexCurrent(void);

/* PDO configuration */
void stusb4500_setPdoNumber(uint8_t value);
uint8_t stusb4500_getPdoNumber(void);

/* Power capabilities */
void stusb4500_setExternalPower(uint8_t value);
uint8_t stusb4500_getExternalPower(void);

void stusb4500_setUsbCommCapable(uint8_t value);
uint8_t stusb4500_getUsbCommCapable(void);

void stusb4500_setConfigOkGpio(uint8_t value);
uint8_t stusb4500_getConfigOkGpio(void);

void stusb4500_setGpioCtrl(uint8_t value);
uint8_t stusb4500_getGpioCtrl(void);

void stusb4500_setPowerAbove5vOnly(uint8_t value);
uint8_t stusb4500_getPowerAbove5vOnly(void);

void stusb4500_setReqSrcCurrent(uint8_t value);
uint8_t stusb4500_getReqSrcCurrent(void);

/* System control */
void stusb4500_softReset(void);

/* Legacy wrapper functions for backwards compatibility */
void InitstUSB4500(void);
void STUSB4500Config(void);
void STUSB450Debug(void);
void stusb4500_setUsbCommCapable(char value);
void stusb4500_setPowerAbove5vOnly(char value);
void stusb4500_write(char defaultVals);
char stusb4500_CUST_EnterWriteMode(unsigned char ErasedSector);
char CUST_WriteSector(char SectorNumber, char* Data);
char CUST_ExitTestMode(void);
void stusb4500_softReset(void);


#endif