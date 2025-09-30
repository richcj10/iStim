#ifndef BSP_SPI_H
#define BSP_SPI_H

// Initialize SPI peripheral
int InitSPI(void);

int myspi_write(const void *tx, unsigned char tx_len);
int myspi_txrx(const void *tx, unsigned char tx_len, void *rx, unsigned char rx_len);

#endif // BSP_SPI_H