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
        
        /* Enable motion interrupt with very low threshold (~16mg) for high sensitivity */
        lis2du12_enable_motion_interrupt(16, 1);
        printf("[OK] Motion interrupt enabled: ~16mg threshold\n");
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
    uint8_t lo, hi;
    int ret;

    ret = i2c_read_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_OUT_X_L, (char *)&lo, 1); if (ret) return ret;
    ret = i2c_read_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_OUT_X_H, (char *)&hi, 1); if (ret) return ret;
    *x = (int)(int16_t)((hi << 8) | lo);


    ret = i2c_read_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_OUT_Y_L, (char *)&lo, 1); if (ret) return ret;
    ret = i2c_read_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_OUT_Y_H, (char *)&hi, 1); if (ret) return ret;
    *y = (int)(int16_t)((hi << 8) | lo);


    ret = i2c_read_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_OUT_Z_L, (char *)&lo, 1); if (ret) return ret;
    ret = i2c_read_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_OUT_Z_H, (char *)&hi, 1); if (ret) return ret;
    *z = (int)(int16_t)((hi << 8) | lo);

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
 * Enable wake-up (motion) detection interrupt on INT1
 * @param threshold_mg Motion threshold in mg (0-127 maps to LSB counts)
 * @param duration_ms Minimum duration for event to trigger (sample-count dependent)
 * @return 0 on success, negative on error
 */
int lis2du12_enable_motion_interrupt(uint8_t threshold_mg, uint8_t duration_ms)
{
    int ret;
    char val;
    
    /* CTRL1: Enable wake-up detection on X, Y, Z axes (bits 0-2) */
    /* Read first to preserve if_add_inc and other existing settings */
    val = 0;
    ret = i2c_read_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_CTRL1, &val, 1);
    if(ret) return ret;
    val |= 0x07;  /* wu_z_en | wu_y_en | wu_x_en */
    ret = i2c_write_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_CTRL1, &val, 1);
    if(ret) return ret;
    
    /* INTERRUPT_CFG: Enable interrupts (bit 0) */
    val = 0x01;  /* interrupts_enable */
    ret = i2c_write_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_INTERRUPT_CFG, &val, 1);
    if(ret) return ret;
    
    /* WAKE_UP_THS: Motion threshold (6 bits, 1 LSB = FS_XL / 256) */
    /* For FS=2g: 1 LSB ~= 7.8mg */
    val = (threshold_mg / 8) & 0x3F;
    ret = i2c_write_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_WAKE_UP_THS, &val, 1);
    if(ret) return ret;
    
    /* WAKE_UP_DUR: Wake-up duration (bits 5-6 = wake_dur) */
    val = (duration_ms & 0x03) << 5;
    ret = i2c_write_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_WAKE_UP_DUR, &val, 1);
    if(ret) return ret;
    
    /* MD1_CFG: Route wake-up interrupt to INT1 (bit 5 = int1_wu) */
    val = 0x20;  /* int1_wu */
    ret = i2c_write_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_MD1_CFG, &val, 1);
    
    return ret;
}

/**
 * Read interrupt status
 * @param status Pointer to 8-bit status register
 * @return 0 on success, negative on error
 */
int lis2du12_read_int1_status(uint8_t *status)
{
    char sta_val = 0;
    int ret = i2c_read_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_ALL_INT_SRC, &sta_val, 1);
    *status = (uint8_t)sta_val;
    return ret;
}