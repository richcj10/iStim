#ifndef STUSB4500_H
#define STUSB4500_H

/* Default 7-bit I2C address */
#ifndef STUSB4500_I2C_ADDR
#define STUSB4500_I2C_ADDR 0x2B
#endif

/* ---- Key registers (subset) ---- */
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
#define STUSB_REG_DPM_PDO_NUMB          0x70   /* number of valid sink PDOs (1..3) */

/* Sink PDO registers (each 32-bit, little-endian) */
#define STUSB_REG_SNK_PDO1              0x85   /* 0x85..0x88 */
#define STUSB_REG_SNK_PDO2              0x89   /* 0x89..0x8C */
#define STUSB_REG_SNK_PDO3              0x8D   /* 0x8D..0x90 */

/* RDO status (active contract readback) */
#define STUSB_REG_RDO_STATUS0           0x91   /* ..0x94 */

/* Devicve ID */
#define STUSB_REG_DEVICE_ID             0x2F   /* ..BLOCK Base + 0x2F */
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

#define MAX_CURRENT 5.0 //5A max current for PDOs


void InitstUSB4500();
void STUSB450Debug();
void STUSB4500Config();

/*internal functions*/
void stusb4500_setLowerVoltageLimit(char pdo_numb, char value);
void stusb4500_setUpperVoltageLimit(char pdo_numb, char value);
long stusb4500_readPDO(char pdo_numb);
void stusb4500_writePDO(char pdo_numb, long pdoData);

void stusb4500_setVoltage(char pdo_numb, float voltage);
void stusb4500_setCurrent(char pdo_numb, double current);
float stusb4500_getVoltage(char pdo_numb);
float stusb4500_getCurrent(char pdo_numb);
void stusb4500_setFlexCurrent(float value);

void stusb4500setPdoNumber(char value);
void stusb4500_setUsbCommCapable(char value);
void stusb4500_setPowerAbove5vOnly(char value);
void stusb4500_write(char defaultVals);
char stusb4500_CUST_EnterWriteMode(unsigned char ErasedSector);
char CUST_WriteSector(char SectorNumber, char* Data);
char CUST_ExitTestMode(void);
void stusb4500_softReset(void);


#endif