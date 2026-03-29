#include "../BSP/I2C.h"
#include "LIS2DU12.h"
#include <stdio.h>

int lis2du12_read_xyz_raw(int *x, int *y, int *z);
float lis2du12_mg_per_lsb(lis2du12_fs_t fs);

void InitAcc(){
    char data[2];
    i2c_read_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_WHO_AM_I, data, 1); // WHO_AM_I register
    if(data[0] == LIS2DU12_WHOAMI_VAL){
        printf("[OK] LIS2DU12 Detected\n");
        /* Configure for maximum sensitivity: 800 Hz ODR, minimal bandwidth filter, 2G range */
        lis2du12_config(LIS2DU12_ODR_800, LIS2DU12_BW_ODR_16, LIS2DU12_FS_2G);
        printf("[OK] LIS2DU12 configured: 800Hz ODR, 2G range, max sensitivity\n");
        
        /* Enable motion interrupt with low threshold (50mg) for high sensitivity */
        lis2du12_enable_motion_interrupt(50, 5);
        printf("[OK] Motion interrupt enabled: 50mg threshold\n");
    } else {
        printf("[ERROR] LIS2DU12 not detected (expected 0x45, got 0x%02x)\n", data[0]);
    }
}

int lis2du12_config(lis2du12_odr_t odr, lis2du12_bw_t bw, lis2du12_fs_t fs){
    // Power-down first (ODR=OFF) to be safe when changing mode
    char ctrl5 = (0 << LIS2DU12_CTRL5_ODR_SHIFT);
    int ret = i2c_write_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_CTRL5, &ctrl5, 1);
    if (ret) return ret;

    // Compose new CTRL5 value
    ctrl5 = ((char)odr << LIS2DU12_CTRL5_ODR_SHIFT) & LIS2DU12_CTRL5_ODR_MASK;
    ctrl5 |= ((char)bw << LIS2DU12_CTRL5_BW_SHIFT) & LIS2DU12_CTRL5_BW_MASK;
    ctrl5 |= ((char)fs << LIS2DU12_CTRL5_FS_SHIFT) & LIS2DU12_CTRL5_FS_MASK;


    return i2c_write_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_CTRL5, &ctrl5, 1);
}

int lis2du12_read_xyz_mg(lis2du12_fs_t fs, float *x_mg, float *y_mg, float *z_mg){
    int rx, ry, rz;
    int ret = lis2du12_read_xyz_raw(&rx, &ry, &rz);
    if (ret) return ret;

    const float scale = lis2du12_mg_per_lsb(fs);
    *x_mg = rx * scale;
    *y_mg = ry * scale;
    *z_mg = rz * scale;
    return 0;
}

int lis2du12_read_xyz_raw(int *x, int *y, int *z){
    char lo, hi;
    int ret;

    ret = i2c_read_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_OUT_X_L, &lo, 1); if (ret) return ret;
    ret = i2c_read_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_OUT_X_H, &hi, 1); if (ret) return ret;
    //printf("Data: %02x %02x\n", lo, hi);
    *x = (int)((hi << 8) | lo);


    ret = i2c_read_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_OUT_Y_L, &lo, 1); if (ret) return ret;
    ret = i2c_read_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_OUT_Y_H, &hi, 1); if (ret) return ret;
    //printf("Data: %02x %02x\n", lo, hi);
    *y = (int)((hi << 8) | lo);


    ret = i2c_read_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_OUT_Z_L, &lo, 1); if (ret) return ret;
    ret = i2c_read_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_OUT_Z_H, &hi, 1); if (ret) return ret;
    //printf("Data: %02x %02x\n", lo, hi);
    *z = (int)((hi << 8) | lo);

    return 0;
}

// Convert raw counts to mg using typical So (mg/LSB) from datasheet
float lis2du12_mg_per_lsb(lis2du12_fs_t fs){
    switch (fs) {
        case LIS2DU12_FS_2G: return 0.976f; // mg/LSB
        case LIS2DU12_FS_4G: return 1.952f;
        case LIS2DU12_FS_8G: return 3.904f;
        case LIS2DU12_FS_16G: return 7.808f;
        default: return 0.976f;
    }
}

/**
 * Enable motion detection interrupt on INT1
 * @param threshold_mg Motion threshold in mg (0-127 maps to LSB counts)
 * @param duration_ms Minimum duration for event to trigger (sample-count dependent)
 * @return 0 on success, negative on error
 */
int lis2du12_enable_motion_interrupt(uint8_t threshold_mg, uint8_t duration_ms)
{
    int ret;
    char ctrl_val;
    char ths_val;
    char dur_val;
    
    /* INT1_CTRL: Enable X, Y, Z motion detection (low+high events, OR logic) */
    /* Bit 7=0 (OR logic), Bit 6=0 (6D disabled), Bits 5-0 enable all axes */
    ctrl_val = (1 << 5) | (1 << 4) | (1 << 3) | (1 << 2) | (1 << 1) | (1 << 0);  /* ZHIE | ZLIE | YHIE | YLIE | XHIE | XLIE */
    ret = i2c_write_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_INT1_CTRL, &ctrl_val, 1);
    if(ret) return ret;
    
    /* INT1_THS: Motion threshold in LSBs (1 LSB = ~1mg for 2G range) */
    ths_val = threshold_mg & 0x7F;  /* 7 bits for threshold */
    ret = i2c_write_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_INT1_THS, &ths_val, 1);
    if(ret) return ret;
    
    /* INT1_DUR: Minimum duration (1 count = 1/ODR, e.g. 12.5ms at 80Hz) */
    dur_val = duration_ms & 0x7F;
    ret = i2c_write_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_INT1_DUR, &dur_val, 1);
    
    return ret;
}

/**
 * Read INT1 status to check if motion event occurred
 * @param status Pointer to 8-bit status register
 * @return 0 on success, negative on error
 */
int lis2du12_read_int1_status(uint8_t *status)
{
    char sta_val = 0;
    int ret = i2c_read_reg8(LIS2DU12_I2C_ADDR, 0x07, &sta_val, 1);  /* INT1_SRC register at 0x07 */
    *status = (uint8_t)sta_val;
    return ret;
}