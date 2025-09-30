#ifndef BSP_SPI_H
#define BSP_SPI_H

// Initialize SPI peripheral
int InitSPI(void);

int myspi_write_c(const char *tx, int len);
int myspi_read_c(char *rx, int len, char pad_byte);
int myspi_write_then_read_c(const char *tx, int tx_len,
                            char *rx, int rx_len);

/* 8-bit register map helpers using char/long */
int myspi_reg_write_char(char reg, char val);
int myspi_reg_read_char(char reg, char *val);

/* Burst read where count is long (per your request) */
int myspi_burst_read_c(char start_reg, char *buf, long count);

/* Optional async (same signature style) */
int myspi_transceive_async_c(const char *tx, int tx_len,
                             char *rx, int rx_len,
                             int timeout_ms);

#endif // BSP_SPI_H