#ifndef LIS2DU12_H
#define LIS2DU12_H

#include <stdint.h>

#define LIS2DU12_I2C_ADDR 0x18 // SA0 grounded; use 0x19 if SA0 is Vdd

// ---- Register map (subset) ----
#define LIS2DU12_REG_IF_PU_CTRL 0x0C
#define LIS2DU12_REG_IF_CTRL 0x0E
#define LIS2DU12_REG_CTRL1 0x10
#define LIS2DU12_REG_CTRL2 0x11
#define LIS2DU12_REG_CTRL3 0x12
#define LIS2DU12_REG_CTRL4 0x13
#define LIS2DU12_REG_CTRL5 0x14
#define LIS2DU12_REG_FIFO_CTRL 0x15
#define LIS2DU12_REG_FIFO_WTM 0x16
#define LIS2DU12_REG_INTERRUPT_CFG 0x17
#define LIS2DU12_REG_TAP_THS_X 0x18
#define LIS2DU12_REG_TAP_THS_Y 0x19
#define LIS2DU12_REG_TAP_THS_Z 0x1A
#define LIS2DU12_REG_INT_DUR 0x1B
#define LIS2DU12_REG_WAKE_UP_THS 0x1C
#define LIS2DU12_REG_WAKE_UP_DUR 0x1D
#define LIS2DU12_REG_FREE_FALL 0x1E
#define LIS2DU12_REG_MD1_CFG 0x1F
#define LIS2DU12_REG_MD2_CFG 0x20
#define LIS2DU12_REG_WAKE_UP_SRC 0x21
#define LIS2DU12_REG_TAP_SRC 0x22
#define LIS2DU12_REG_SIXD_SRC 0x23
#define LIS2DU12_REG_ALL_INT_SRC 0x24
#define LIS2DU12_REG_STATUS 0x25
#define LIS2DU12_REG_FIFO_STATUS1 0x26
#define LIS2DU12_REG_FIFO_STATUS2 0x27
#define LIS2DU12_REG_OUT_X_L 0x28
#define LIS2DU12_REG_OUT_X_H 0x29
#define LIS2DU12_REG_OUT_Y_L 0x2A
#define LIS2DU12_REG_OUT_Y_H 0x2B
#define LIS2DU12_REG_OUT_Z_L 0x2C
#define LIS2DU12_REG_OUT_Z_H 0x2D
#define LIS2DU12_REG_OUT_T_L 0x2E
#define LIS2DU12_REG_OUT_T_H 0x2F
#define LIS2DU12_REG_TEMP_OUT_L 0x30
#define LIS2DU12_REG_TEMP_OUT_H 0x31
#define LIS2DU12_REG_WHO_AM_I 0x43


// ---- WHO_AM_I expected value ----
#define LIS2DU12_WHOAMI_VAL 0x45


// ---- CTRL5 bitfields ----
// ODR[3:0] -> bits 7:4 (see Table "Operating modes")
// BW[1:0] -> bits 3:2 (bandwidth selection)
// FS[1:0] -> bits 1:0 (full-scale)
#define LIS2DU12_CTRL5_ODR_SHIFT 4
#define LIS2DU12_CTRL5_ODR_MASK (0x0F << LIS2DU12_CTRL5_ODR_SHIFT)
#define LIS2DU12_CTRL5_BW_SHIFT 2
#define LIS2DU12_CTRL5_BW_MASK (0x03 << LIS2DU12_CTRL5_BW_SHIFT)
#define LIS2DU12_CTRL5_FS_SHIFT 0
#define LIS2DU12_CTRL5_FS_MASK (0x03 << LIS2DU12_CTRL5_FS_SHIFT)


// Convenient enums for full scale and ODR codes
// (match datasheet / Zephyr binding enumerations)
typedef enum {
LIS2DU12_FS_2G = 0, // ~0.976 mg/LSB
LIS2DU12_FS_4G = 1, // ~1.952 mg/LSB
LIS2DU12_FS_8G = 2, // ~3.904 mg/LSB
LIS2DU12_FS_16G = 3 // ~7.808 mg/LSB
} lis2du12_fs_t;


typedef enum {
LIS2DU12_ODR_OFF = 0x00,
LIS2DU12_ODR_1p6_ULP = 0x01,
LIS2DU12_ODR_3_ULP = 0x02,
LIS2DU12_ODR_6_ULP = 0x03,
LIS2DU12_ODR_6 = 0x04,
LIS2DU12_ODR_12p5 = 0x05,
LIS2DU12_ODR_25 = 0x06,
LIS2DU12_ODR_50 = 0x07,
LIS2DU12_ODR_100 = 0x08,
LIS2DU12_ODR_200 = 0x09,
LIS2DU12_ODR_400 = 0x0A,
LIS2DU12_ODR_800 = 0x0B,
LIS2DU12_ODR_ONESHOT_INT2 = 0x0E,
LIS2DU12_ODR_ONESHOT_SW = 0x0F,
} lis2du12_odr_t;


// Bandwidth: pick one of the valid BW codes for your ODR (see datasheet tables)
typedef enum {
LIS2DU12_BW_ODR_2 = 0, // ODR/2
LIS2DU12_BW_ODR_4 = 1, // ODR/4
LIS2DU12_BW_ODR_8 = 2, // ODR/8 (ODR >= 50 Hz)
LIS2DU12_BW_ODR_16 = 3, // ODR/16 (ODR >= 50 Hz)
} lis2du12_bw_t;

// ---- INT1/INT2 Control Bit Definitions ----
#define LIS2DU12_INT_AOI_BIT 7       /* AND/OR (0=OR for motion, 1=AND) */
#define LIS2DU12_INT_6D_BIT 6        /* 6-direction position (0=motion detection) */
#define LIS2DU12_INT_ZHIE_BIT 5      /* Z high event enable */
#define LIS2DU12_INT_ZLIE_BIT 4      /* Z low event enable */
#define LIS2DU12_INT_YHIE_BIT 3      /* Y high event enable */
#define LIS2DU12_INT_YLIE_BIT 2      /* Y low event enable */
#define LIS2DU12_INT_XHIE_BIT 1      /* X high event enable */
#define LIS2DU12_INT_XLIE_BIT 0      /* X low event enable */

void InitAcc();
int lis2du12_config(lis2du12_odr_t odr, lis2du12_bw_t bw, lis2du12_fs_t fs);
int lis2du12_read_xyz_mg(lis2du12_fs_t fs, float *x_mg, float *y_mg, float *z_mg);
int lis2du12_enable_motion_interrupt(uint8_t threshold_mg, uint8_t duration_ms);
int lis2du12_read_int1_status(uint8_t *status);

#endif // LIS2DU12_H
