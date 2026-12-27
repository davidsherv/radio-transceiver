#include "spi.h"

void spi1_init(void)
{
    SPI1STATbits.SPIEN = 0;          //disable SPI1

    SPI1CON1bits.DISSCK = 0;         //allow SPI1 module to drive SCK1 pin
    SPI1CON1bits.DISSDO = 0;         //allow SPI1 module to drive SDO1 pin
    SPI1CON1bits.MODE16 = 0;         //8-bit transfers
    SPI1CON1bits.SMP    = 0;         //sample input near middle of bit window

    SPI1CON1bits.CKP    = 0;         //clock idles low (0V)
    SPI1CON1bits.CKE    = 1;         //output data shifts on active-to-idle transition

    //SCK = Fcy / (PPRE * SPRE)
    //Fcy = 16 MHz, 4:1 * 2:1 = 2 MHz SCK
    SPI1CON1bits.MSTEN  = 1;         //set PIC as master
    SPI1CON1bits.PPRE   = 0b10;      //4:1 primary prescaler
    SPI1CON1bits.SPRE   = 0b110;     //2:1 secondary prescaler

    SPI1CON2 = 0x0000;               //standard unframed, non-enhanced buffer mode
    SPI1STATbits.SPIROV = 0;         //clear receive overflow flag
    SPI1STATbits.SPIEN  = 1;         //enable SPI1
}

uint8_t spi1_transfer(uint8_t tx_byte)
{
    //PIC sends out data immediately
    SPI1BUF = tx_byte;
    
    //wait until 8 bits shift out and 8 bits shift in
    while (!SPI1STATbits.SPIRBF);
    return SPI1BUF;
}
