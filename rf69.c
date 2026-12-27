#include "rf69.h"
#include "spi.h"

uint8_t tx_buf[BUF_SIZE];
uint8_t rx_buf[BUF_SIZE];

//for reading commands/configs
uint8_t rf69_read_reg(uint8_t reg)
{
    uint8_t val;
    RF69_CS_LAT = 0;                     //enable SPI transfer
    spi1_transfer(reg & 0x7F);           //MSB = 0 for read
    val = spi1_transfer(0x00);           //dummy byte clocks back register contents
    RF69_CS_LAT = 1;                     //disable SPI transfer
    return val;
}

//for setting commands/configs 
void rf69_write_reg(uint8_t reg, uint8_t val)
{
    RF69_CS_LAT = 0;                     //enable SPI transfer
    spi1_transfer(reg | 0x80);           //MSB = 1 for write
    spi1_transfer(val);                  //send out val
    RF69_CS_LAT = 1;                     //disable SPI transfer
}

void io_and_pps_init(void)
{
    //digital mode
    AD1PCFG = 0xFFFF;

    //set CS as output and set high (active-low)
    RF69_CS_TRIS = 0;
    RF69_CS_LAT  = 1;

    //set SCK1 (RB3) as output  
    TRISBbits.TRISB3 = 0;

    //assign PPS
    __builtin_write_OSCCONL(OSCCON & 0xBF);
    RPOR1bits.RP3R = 8;                  //SCK1
    RPOR5bits.RP11R = 7;                 //SDO1
    RPINR20bits.SDI1R = 2;               //SDI1
    __builtin_write_OSCCONL(OSCCON | 0x40);
}

bool rf69_init_915mhz(void)
{
    io_and_pps_init();

    //reset and enable the radio
    LATBbits.LATB10 = 0;
    RF69_CS_LAT = 1;

    //verify SPI communication
    if (rf69_read_reg(REG_VERSION) != 0x24)
    {
        return false;
    }
    
    //single write/read: assert CS (low), address byte, command byte, deassert CS (high)
    //burst write/read: assert CS (low), address byte, data byte 1, 2, 3 etc, deassert CS (high)
    //air packet: preamble, sync word, length byte, payload, CRC checksum
    
    //enter standby
    rf69_write_reg(REG_OPMODE, 0x04);

    while ((rf69_read_reg(REG_IRQFLAGS1) & 0x80) == 0);

    //MODULATION CONFIG
    
    //set packet mode, FSK, no modulation shaping
    rf69_write_reg(REG_DATAMODUL, 0x00);

    //set bitrate to 9600 bps
    rf69_write_reg(REG_BITRATEMSB, 0x0D);
    rf69_write_reg(REG_BITRATELSB, 0x05);

    //set frequency deviation to 5 kHz
    rf69_write_reg(REG_FDEVMSB, 0x00);
    rf69_write_reg(REG_FDEVLSB, 0x52);

    //FREQUENCY CONFIG

    //set carrier frequency to 915.000 MHz (matches 915 MHz antenna)
    rf69_write_reg(REG_FRFMSB, 0xE4);
    rf69_write_reg(REG_FRFMID, 0xC0);
    rf69_write_reg(REG_FRFLSB, 0x00);

    //RECIEVER CONFIG

    //set 200 ohm input impedance, AGC enabled
    rf69_write_reg(0x18, 0x88);

    //set RX bandwidth to 31.25 kHz (channel bandwidth filter)
    rf69_write_reg(REG_RXBW, 0x44);

    //set automatic frequency correction bandwidth to recommended setting
    rf69_write_reg(REG_AFCBW, 0x8B);

    //set improved DAGC setting
    rf69_write_reg(REG_TESTDAGC, 0x30);

    //SYNC WORD CONFIG

    //enable sync word for 2-byte length
    rf69_write_reg(REG_SYNCCONFIG, 0x88);

    //custom sync word
    rf69_write_reg(REG_SYNCVALUE1, 0x2D);
    rf69_write_reg(REG_SYNCVALUE2, 0xD4);

    //PACKET CONFIG

    //set preamble to 3 bytes
    rf69_write_reg(REG_PREAMBLEMSB, 0x00);
    rf69_write_reg(REG_PREAMBLELSB, 0x03);

    //variable length, CRC enabled,
    //address filtering disabled
    rf69_write_reg(REG_PACKETCONFIG1, 0x90);

    //set maximum payload to 64 bytes
    rf69_write_reg(REG_PAYLOADLEN, 64);

    //FIFO TX starts when FIFO is not empty
    rf69_write_reg(REG_FIFOTHRESH, 0x8F);

    //set default packet handling, AES encryption disabled
    rf69_write_reg(REG_PACKETCONFIG2, 0x02);

    //TRANSMITTER CONFIG

    //power output approximately +20 dBm or 100mW
    rf69_write_reg(REG_PALEVEL, 0x7F);
    rf69_write_reg(REG_TESTPA1, 0x5D);
    rf69_write_reg(REG_TESTPA2, 0x7C);

    //over current protection enabled
    rf69_write_reg(REG_OCP, 0x1A);

    //exit standby
    rf69_write_reg(REG_OPMODE, 0x04);
    
    while ((rf69_read_reg(REG_IRQFLAGS1) & 0x80) == 0);

    return true;
}

//switch radio mode to standby
void rf69_set_standby(void)
{
    rf69_write_reg(REG_OPMODE, 0x04);
}

//switch radio mode to receive
void rf69_set_rx(void)
{
    //set RX mode bits to 100
    rf69_write_reg(REG_OPMODE, 0x10);
}

//sends data bytes (text strings)
void rf69_send(const uint8_t *data, const uint8_t len)
{
    rf69_set_standby();

    //burst write FIFO address, length byte, and payload into FIFO
    RF69_CS_LAT = 0;
    spi1_transfer(REG_FIFO | 0x80);
    spi1_transfer(len);
    for (uint8_t i = 0; i < len; i++)
    {
        spi1_transfer(data[i]);
    }
    RF69_CS_LAT = 1;

    //switch to TX mode
    rf69_write_reg(REG_OPMODE, 0x0C);

    //poll RegIrqFlags2 until PacketSent happens
    while ((rf69_read_reg(REG_IRQFLAGS2) & 0x08) == 0);

    rf69_set_standby();
}

//receives data bytes (text strings)
uint8_t rf69_poll_receive(uint8_t *out_buf, uint8_t max_len)
{
    //check if there is data to receive
    if ((rf69_read_reg(REG_IRQFLAGS2) & 0x04) == 0)
    {
        return 0;
    }

    //enable SPI transfer
    RF69_CS_LAT = 0;
    spi1_transfer(REG_FIFO & 0x7F);

    //receive length byte and manipulate if necessary
    uint8_t pkt_len = spi1_transfer(0x00);
    
    uint8_t to_copy;
    if (pkt_len < (max_len - 1))
    {
        to_copy = pkt_len;
    }
    else
    {
        to_copy = (max_len - 1);
    }

    //get data bytes
    for (uint8_t i = 0; i < pkt_len; i++)
    {
        uint8_t b = spi1_transfer(0x00);

        if (i < to_copy)
        {
            out_buf[i] = b;
        }
    }

    //append null terminator
    out_buf[to_copy] = '\0';

    //disable SPI transfer
    RF69_CS_LAT = 1;

    rf69_set_rx();

    return to_copy;
}