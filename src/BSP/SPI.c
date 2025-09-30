#include "SPI.h"
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/spi.h>

/* Controller (&spi1) and child (myspi@0) */
#define SPI1_NODE   DT_NODELABEL(spi1)
#define MYSPI_NODE  DT_NODELABEL(myspi)

/* SPI bus device */
static const struct device *const spi1 = DEVICE_DT_GET(SPI1_NODE);

/* Pick frequency: prefer child’s spi-max-frequency, else controller max-frequency */
#if DT_NODE_HAS_PROP(MYSPI_NODE, spi_max_frequency)
#define MYSPI_FREQ  DT_PROP(MYSPI_NODE, spi_max_frequency)
#else
#define MYSPI_FREQ  DT_PROP(SPI1_NODE, max_frequency)
#endif

/* CPOL/CPHA flags from child (if you set them in DTS) */
static inline uint32_t mode_flags(void)
{
    uint32_t op = SPI_WORD_SET(8) | SPI_TRANSFER_MSB;
#if DT_NODE_HAS_PROP(MYSPI_NODE, spi_cpol)
    op |= SPI_MODE_CPOL;
#endif
#if DT_NODE_HAS_PROP(MYSPI_NODE, spi_cpha)
    op |= SPI_MODE_CPHA;
#endif
    return op;
}

/* Manual CS (or tie CS low externally); don’t attach cs-gpios here */
static struct spi_config myspi_cfg = {
    .frequency = MYSPI_FREQ,
    .operation = 0,          /* set at runtime below */
    .slave     = 0,          /* unused on nRF SPIM */
    .cs        = NULL,       /* we’re not using Zephyr-managed CS */
};

int InitSPI(void)
{
    if (!device_is_ready(spi1)) return -ENODEV;
    myspi_cfg.operation = mode_flags();
    return 0;
}

/* Example xfer */
int myspi_txrx(const void *tx, unsigned char tx_len, void *rx, unsigned char rx_len)
{
    const struct spi_buf txb[] = {
        { .buf = (void*)tx, .len = tx_len },
        { .buf = NULL,      .len = rx_len },   /* clocks for RX tail */
    };
    const struct spi_buf rxb[] = {
        { .buf = NULL, .len = tx_len },        /* discard echo */
        { .buf = rx,   .len = rx_len },
    };
    const struct spi_buf_set txs = { .buffers = txb, .count = 2 };
    const struct spi_buf_set rxs = { .buffers = rxb, .count = 2 };

    return spi_transceive(spi1, &myspi_cfg, &txs, &rxs);
}

/* Example write */
int myspi_write(const void *tx, unsigned char tx_len)
{
    const struct spi_buf txb[] = {
        { .buf = (void*)tx, .len = tx_len },
    };
    const struct spi_buf_set txs = { .buffers = txb, .count = 1 };

    return spi_write(spi1, &myspi_cfg, &txs);
}