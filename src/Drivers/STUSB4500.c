#include "STUSB4500.h"
#include "../BSP/I2C.h"

int InitstUSB4500()
{
    char data[2];
    i2c_read_reg8(STUSB4500_I2C_ADDR, STUSB_REG_DEVICE_ID, &data, 1); // WHO_AM_I register
    if(data[0] == STUSB_DEVICE_ID){
        printf("STUSB Detected!\n");
        //lis2du12_config(LIS2DU12_ODR_100, LIS2DU12_BW_ODR_2, LIS2DU12_FS_2G);
    } else {
        printf("No STUSB Detected!\n");
        printf("Data: %02x\n", data[0]);
    }
}

int stusb4500_read_alerts(char *alert_status)
{
    char RetByte = 0;
    //i2c_read_reg8(STUSB_REG_ALERT_STATUS_1, alert_status, &RetByte, 1);
    return RetByte;
}

/* int stusb4500_read_typec_status(stusb4500_t *dev,
                                char *port0, char *port1,
                                char *mon0, char *mon1,
                                char *cc)
{
    int rc = 0;
    if (port0) rc = reg_read(dev, STUSB_REG_PORT_STATUS_0, port0, 1);
    if (rc) return rc;
    if (port1) rc = reg_read(dev, STUSB_REG_PORT_STATUS_1, port1, 1);
    if (rc) return rc;
    if (mon0) rc = reg_read(dev, STUSB_REG_TYPEC_MON_STATUS_0, mon0, 1);
    if (rc) return rc;
    if (mon1) rc = reg_read(dev, STUSB_REG_TYPEC_MON_STATUS_1, mon1, 1);
    if (rc) return rc;
    if (cc)   rc = reg_read(dev, STUSB_REG_CC_STATUS, cc, 1);
    return rc;
} */

/* int stusb4500_read_prt_status(stusb4500_t *dev, char *prt_status)
{
    return reg_read(dev, STUSB_REG_PRT_STATUS, prt_status, 1);
}

int stusb4500_read_rdo(long *rdo)
{
    char b[4];
    int rc = reg_read(dev, STUSB_REG_RDO_STATUS0, b, sizeof b);
    if (rc) return rc;
    *rdo = (long)b[0] | ((long)b[1] << 8) | ((long)b[2] << 16) | ((long)b[3] << 24);
    return 0;
} */

/* long stusb4500_encode_fixed_snk_pdo(int mv, int ma,
                                        char usb_comm_capable,
                                        char typec_current)
{
    /* UM2650 §1.4: bits:
       31..30: Fixed supply (00)
       29: DRP, 28: Higher cap, 27: Unconstrained, 26: USB comm, 25: DRD
       24..23: Type-C current (FRS/Type-C current encoding here)
       19..10: Voltage in 50 mV units
        9.. 0: Op Current in 10 mA units
     
    long pdo = 0;
    const int v_50mV = mv / 50;     /* round down 
    const int i_10mA = ma / 10;     /* round down 

    pdo |= ((long)(v_50mV & 0x3FF)) << 10;
    pdo |= ((long)(i_10mA & 0x3FF));
    if (usb_comm_capable) pdo |= (1u << 26);
    pdo |= ((long)(typec_current & 0x3)) << 23;
    /* Force "fixed supply" type = 00 in bits 31..30 (already zero) 
    return pdo;
}
 */
static char pdo_reg_base_from_index(char index)
{
    switch (index) {
        case 1: return STUSB_REG_SNK_PDO1;
        case 2: return STUSB_REG_SNK_PDO2;
        case 3: return STUSB_REG_SNK_PDO3;
        default: return 0;
    }
}

// int stusb4500_write_snk_pdo(stusb4500_t *dev, char index, long pdo)
// {
//     char base = pdo_reg_base_from_index(index);
//     if (!base) return -EINVAL;

//     char le[4] = {
//         (char)(pdo & 0xFF),
//         (char)((pdo >> 8) & 0xFF),
//         (char)((pdo >> 16) & 0xFF),
//         (char)((pdo >> 24) & 0xFF),
//     };
//     return reg_write(dev, base, le, sizeof le);
// }

// int stusb4500_set_valid_pdo_count(stusb4500_t *dev, char count)
// {
//     if (count < 1 || count > 3) return -EINVAL;
//     return reg_write_u8(dev, STUSB_REG_DPM_PDO_NUMB, count);
// }

// int stusb4500_soft_reset(stusb4500_t *dev)
// {
//     /* UM2650 §1.3: TX_HEADER_LOW=0x0D, then PD_COMMAND_CTRL=0x26 */
//     int rc = reg_write_u8(dev, STUSB_REG_TX_HEADER_LOW, STUSB_SOFT_RESET_MSG);
//     if (rc) return rc;
//     rc = reg_write_u8(dev, STUSB_REG_PD_COMMAND_CTRL, STUSB_PD_CMD_SEND);
//     return rc;
// }

// int stusb4500_force_5v(stusb4500_t *dev)
// {
//     int rc = stusb4500_set_valid_pdo_count(dev, 1);
//     if (rc) return rc;
//     return stusb4500_soft_reset(dev);
// }

// int stusb4500_read_source_caps(stusb4500_t *dev, long *src_pdos, char *num_pdos)
// {
//     /* Read RX buffer window – first 2 bytes are header, next are up to 7 DOs (4B each) */
//     char buf[2 + 7 * 4] = {0};
//     int len = sizeof(buf);
//     int rc = reg_read(dev, STUSB_REG_RX_BUFFER_START, buf, len);
//     if (rc) return rc;

//     /* PD header bits 14..12 contain number of data objects (NDO) */
//     long hdr = (long)buf[0] | ((long)buf[1] << 8);
//     char ndo = (hdr >> 12) & 0x7;
//     if (ndo > 7) ndo = 7;

//     for (char i = 0; i < ndo; ++i) {
//         char *p = &buf[2 + i * 4];
//         src_pdos[i] = (long)p[0] | ((long)p[1] << 8) |
//                       ((long)p[2] << 16) | ((long)p[3] << 24);
//     }
//     if (num_pdos) *num_pdos = ndo;
//     return 0;
// }