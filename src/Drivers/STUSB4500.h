#ifndef STUSB4500_H
#define STUSB4500_H

/* Default 7-bit I2C address */
#ifndef STUSB4500_I2C_ADDR
#define STUSB4500_I2C_ADDR 0x28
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


/* Initialize per UM2650 “How to initialize”.
 * - Clears sticky alerts (reads status windows)
 * - Optionally unmasks a sane default alert set (if mask != NULL, 1=masked)
 */
int InitstUSB4500(); /*size 1 or NULL*/

/* Read/clear alert status and key status windows. */
int stusb4500_read_alerts( char *alert_status);
int stusb4500_read_typec_status(char *port0, char *port1,
                                char *mon0, char *mon1,
                                char *cc);

/* Read PD protocol status and RDO (active contract). */
int stusb4500_read_prt_status(char *prt_status);
int stusb4500_read_rdo(long *rdo); /* returns 32-bit RDO value */

/* Encode a fixed-supply Sink PDO from mV/mA and flags (per USB-PD). */
long stusb4500_encode_fixed_snk_pdo(int mv, int ma,
                                        char usb_comm_capable,
                                        char typec_current /*0=def,1=def,2=1.5A@5V,3=3A@5V*/);

/* Write sink PDO (index 1..3). Will not renegotiate by itself. */
int stusb4500_write_snk_pdo(char index, long pdo);

/* Set number of valid PDOs (1..3). */
int stusb4500_set_valid_pdo_count(char count);

/* Force a PD re-negotiation by sending SOFT_RESET. */
int stusb4500_soft_reset();

/* Convenience: force 5V by limiting valid PDOs to 1, then soft-reset. */
int stusb4500_force_5v();

/* Optionally capture the latest received SRC PDOs from RX buffer.
 * Provide a buffer of at least 28 bytes (header + up to 7 data objects = 2 + 7*4).
 * Returns number of data objects parsed into src_pdos[] (max 7).
 */
int stusb4500_read_source_caps(long *src_pdos, char *num_pdos);

#endif