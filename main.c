//CW1: FLASH CONFIGURATION WORD 1 (see PIC24 Family Reference Manual 24.1)
#pragma config ICS = PGx1            //Comm Channel Select (Emulator EMUC1/EMUD1 pins are shared with PGC1/PGD1)
#pragma config FWDTEN = OFF          //Watchdog Timer Enable (Watchdog Timer is disabled)
#pragma config GWRP = OFF            //General Code Segment Write Protect (Writes to program memory are allowed)
#pragma config GCP = OFF             //General Code Segment Code Protect (Code protection is disabled)
#pragma config JTAGEN = OFF          //JTAG Port Enable (JTAG port is disabled)

//CW2: FLASH CONFIGURATION WORD 2 (see PIC24 Family Reference Manual 24.1)
#pragma config POSCMOD = NONE        //Primary Oscillator Select (Primary oscillator disabled. 
                                     //Primary Oscillator refers to an external osc connected to the OSC1 and OSC2 pins)
#pragma config I2C1SEL = PRI         //I2C1 Pin Location Select (Use default SCL1/SDA1 pins)
#pragma config IOL1WAY = OFF         //IOLOCK Protection (IOLOCK may be changed via unlocking seq)
#pragma config OSCIOFNC = ON         //OSC2/CLKO/RC15 functions as port I/O (RC15)
#pragma config FCKSM = CSECME        //Clock Switching and Monitor (Clock switching is enabled, 
                                     //Fail-Safe Clock Monitor is enabled)
#pragma config FNOSC = FRCPLL        //Oscillator Select (Fast RC Oscillator with PLL module (FRCPLL))

#include "xc.h"
#include "rf69.h"
#include "spi.h"
#include "lcd.h"
#include <stdint.h>

#define FCY 16000000UL
#include <libpic30.h>

void pic_init(void)
{    
    AD1PCFG = 0xFFFF;                //all pins to digital
    
    TRISBbits.TRISB10 = 0;           //RB10 RF69 Reset 
    TRISBbits.TRISB11 = 0;           //RB11 data from PIC to RF69 (MOSI)
    TRISBbits.TRISB2 = 1;            //RB2 data input from RF69 (MISO)
    TRISBbits.TRISB3 = 0;            //RB3 RF69 SCLK
    TRISBbits.TRISB7 = 0;            //RB7 RF69 CS - required for communication
    TRISBbits.TRISB12 = 1;           //RB12 checks flag from RF69 if ready to get info into MCU
    
    TRISBbits.TRISB5 = 0;            //RB5 LED 
    TRISBbits.TRISB6 = 0;            //RB6 LCD reset
    TRISBbits.TRISB8 = 0;            //RB8/SCL1 LCD SCLK
    TRISBbits.TRISB9 = 0;            //RB9 LCD data output
    
    LATBbits.LATB5 = 0;              //Start LED low
    LATBbits.LATB6 = 1;              //LCD reset (active low)
}

//receive mode
int main(void)
{
    CLKDIVbits.RCDIV = 0;
    
    pic_init();
    spi1_init();
    lcd_init();

    if (!rf69_init_915mhz())
    {
        lcd_print_str("RX Failed");
        while(1);
    }

    lcd_print_str("RX Ready");

    rf69_set_rx();

    while(1)
    {
        uint8_t n = rf69_poll_receive(rx_buf, sizeof(rx_buf));
        
        
        if (n > 0)
        {
            LATBbits.LATB5 = 1;

            lcd_cmd(0x01);
            __delay_ms(2);

            //decryption 
            for (uint8_t i = 0; i < n; i++)
            {
                rx_buf[i] ^= 0x80;
            }

            lcd_print_str((char *)rx_buf);

            LATBbits.LATB5 = 0;

            rf69_set_rx();
        }
    }
    return 0;
}

//transmit mode
/*int main(void)
   {
    CLKDIVbits.RCDIV = 0;

    pic_init();
    spi1_init();
    lcd_init();

    if (!rf69_init_915mhz())
   {
        lcd_print_str("TX Failed");
        while (1);
    }

    char message[] = "Kia";
    
    //encryption
    for (int i = 0; message[i]; i++)
    {
        message[i] ^= 0x80;
    }

    lcd_print_str("TX Ready");

    while(1)
   {
        rf69_send((const uint8_t *)message, sizeof(message) - 1);

        LATBbits.LATB5 = !LATBbits.LATB5;

        lcd_cmd(0x01);
        __delay_ms(2);
        lcd_print_str("Sent!");

        __delay_ms(2000);
    }
    return 0;
}*/