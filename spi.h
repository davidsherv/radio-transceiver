#ifndef SPI_H
#define	SPI_H

#include <xc.h>
#include <stdint.h>

void spi1_init(void);
uint8_t spi1_transfer(uint8_t tx_byte);

#endif