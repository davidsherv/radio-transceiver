#ifndef RF69_H
#define	RF69_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

#define RF69_CS_TRIS       TRISBbits.TRISB7
#define RF69_CS_LAT        LATBbits.LATB7
#define RF69_SYNC_WORD_1   0x2D
#define RF69_SYNC_WORD_2   0xD4

#define REG_FIFO           0x00
#define REG_OPMODE         0x01
#define REG_DATAMODUL      0x02
#define REG_BITRATEMSB     0x03
#define REG_BITRATELSB     0x04
#define REG_FDEVMSB        0x05
#define REG_FDEVLSB        0x06
#define REG_FRFMSB         0x07
#define REG_FRFMID         0x08
#define REG_FRFLSB         0x09
#define REG_VERSION        0x10
#define REG_IRQFLAGS1      0x27
#define REG_IRQFLAGS2      0x28
#define REG_PACKETCONFIG1  0x37
#define REG_PAYLOADLEN     0x38
#define REG_RXBW           0x19
#define REG_AFCBW          0x1A
#define REG_PREAMBLEMSB    0x2C
#define REG_PREAMBLELSB    0x2D
#define REG_SYNCCONFIG     0x2E
#define REG_SYNCVALUE1     0x2F
#define REG_SYNCVALUE2     0x30
#define REG_PACKETCONFIG2  0x3D
#define REG_FIFOTHRESH     0x3C
#define REG_PALEVEL        0x11
#define REG_TESTPA1        0x5A
#define REG_TESTPA2        0x5C
#define REG_OCP            0x13
#define REG_TESTDAGC       0x6F

#define BUF_SIZE 64

extern uint8_t tx_buf[BUF_SIZE];
extern uint8_t rx_buf[BUF_SIZE];

bool rf69_init_915mhz(void);
void rf69_set_rx(void);
void rf69_send(const uint8_t *data, const uint8_t len);
uint8_t rf69_poll_receive(uint8_t *out_buf, uint8_t max_len);

#endif