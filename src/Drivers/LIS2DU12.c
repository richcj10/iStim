#include "../BSP/I2C.h"
#include "LIS2DU12.h"

#include <errno.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>


int lis2du12_read_xyz_raw(int *x, int *y, int *z);
float lis2du12_mg_per_lsb(lis2du12_fs_t fs);

void InitAcc(){
    char data[2];
    i2c_read_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_WHO_AM_I, data, 1); // WHO_AM_I register
    if(data[0] == LIS2DU12_WHOAMI_VAL){
        printf("LIS2DU12 Detected!\n");
        lis2du12_config(LIS2DU12_ODR_100, LIS2DU12_BW_ODR_2, LIS2DU12_FS_2G);
    } else {
        printf("No LIS2DU12 Detected!\n");
        printf("Data: %02x\n", data[0]);
        //lis2du12_config(LIS2DU12_ODR_100, LIS2DU12_BW_ODR_2, LIS2DU12_FS_2G);
    }
}

int lis2du12_config(lis2du12_odr_t odr, lis2du12_bw_t bw, lis2du12_fs_t fs){
    // Power-down first (ODR=OFF) to be safe when changing mode
    char ctrl5 = (0 << LIS2DU12_CTRL5_ODR_SHIFT);
    int ret = i2c_write_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_CTRL5, ctrl5,1);
    if (ret) return ret;

    // Compose new CTRL5 value
    ctrl5 = ((char)odr << LIS2DU12_CTRL5_ODR_SHIFT) & LIS2DU12_CTRL5_ODR_MASK;
    ctrl5 |= ((char)bw << LIS2DU12_CTRL5_BW_SHIFT) & LIS2DU12_CTRL5_BW_MASK;
    ctrl5 |= ((char)fs << LIS2DU12_CTRL5_FS_SHIFT) & LIS2DU12_CTRL5_FS_MASK;


    return i2c_write_reg8(LIS2DU12_I2C_ADDR, LIS2DU12_REG_CTRL5, ctrl5,1);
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