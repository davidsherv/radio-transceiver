#include "lcd.h"

#define FCY 16000000UL
#include <libpic30.h>

#define I2C_ADDRESS 0b01111000
#define CONTRAST 50

void lcd_cmd(const uint8_t command)
{
    //I2C start
    I2C1CONbits.SEN = 1;
    while (I2C1CONbits.SEN);
    
    //transmit the address
    I2C1TRN = I2C_ADDRESS;
    while (I2C1STATbits.TRSTAT);
    if (I2C1STATbits.ACKSTAT != 0)
    {
        I2C1CONbits.PEN = 1;
        while (I2C1CONbits.PEN);
        return;
    }
    
    //transmit the control byte
    I2C1TRN = 0;
    while (I2C1STATbits.TRSTAT);
    if (I2C1STATbits.ACKSTAT != 0)
    {
        I2C1CONbits.PEN = 1;
        while (I2C1CONbits.PEN);
        return;
    }
    
    //transmit command
    I2C1TRN = command;
    while (I2C1STATbits.TRSTAT);
    if (I2C1STATbits.ACKSTAT != 0)
    {
        I2C1CONbits.PEN = 1;
        while (I2C1CONbits.PEN);
        return;
    }
    
    //I2C stop
    I2C1CONbits.PEN = 1;
    while (I2C1CONbits.PEN);
    
    __delay_us(30);
}

void lcd_init(void)
{
    I2C1CON = 0;
    I2C1BRG = 155;
    I2C1CONbits.DISSLW = 1;
    I2C1CONbits.I2CEN = 1;

    //configure reset pin
    TRISBbits.TRISB6 = 0;

    //reset the LCD
    LATBbits.LATB6 = 0;
    __delay_ms(10);
    LATBbits.LATB6 = 1;
    __delay_ms(50);

    //extended instruction table
    lcd_cmd(0x3A);

    //four-line display
    lcd_cmd(0x09);

    //entry mode bottom view
    lcd_cmd(0x06);

    //bias setting
    lcd_cmd(0x1E);

    //select instruction table 1
    lcd_cmd(0x39);

    //internal oscillator
    lcd_cmd(0x1B);

    //follower control
    lcd_cmd(0x6E);

    //power control and contrast high bits
    lcd_cmd(0x54 | ((CONTRAST >> 4) & 0x03));

    //contrast low bits
    lcd_cmd(0x70 | (CONTRAST & 0x0F));

    __delay_ms(200);

    //return to normal instruction table
    lcd_cmd(0x38);

    //display on and cursor off
    lcd_cmd(0x0C);

    //clear display
    lcd_cmd(0x01);
    __delay_ms(2);

    //entry mode
    lcd_cmd(0x06);
}

void lcd_set_cursor(char row, char col)
{
    uint8_t address;

    //change cursor
    switch (row)
    {
        case 0: address = 0x00 + col; break;
        case 1: address = 0x20 + col; break;
        case 2: address = 0x40 + col; break;
        case 3: address = 0x60 + col; break;
        default: return;
    }

    //set cursor
    lcd_cmd(0x80 | address);
}

void lcd_print_char(const uint8_t c)
{
    //I2C start
    I2C1CONbits.SEN = 1;
    while (I2C1CONbits.SEN);

    //transmit the address
    I2C1TRN = I2C_ADDRESS;
    while (I2C1STATbits.TRSTAT);
    if (I2C1STATbits.ACKSTAT != 0)
    { 
        I2C1CONbits.PEN = 1; 
        while (I2C1CONbits.PEN); 
        return; 
    }

    //Co = 0 (Last control byte), RS = 1 (Data/RAM register)
    I2C1TRN = 0x40; 
    while (I2C1STATbits.TRSTAT);
    if (I2C1STATbits.ACKSTAT != 0)
    { 
        I2C1CONbits.PEN = 1; 
        while (I2C1CONbits.PEN); 
        return; 
    }
    
    //transmit char byte
    I2C1TRN = c;
    while (I2C1STATbits.TRSTAT);
    if (I2C1STATbits.ACKSTAT != 0)
    { 
        I2C1CONbits.PEN = 1; 
        while (I2C1CONbits.PEN); 
        return; 
    }
    
    //I2C stop
    I2C1CONbits.PEN = 1;
    while (I2C1CONbits.PEN);
    
    __delay_us(30);
}

void lcd_print_str(const char *str)
{
    //get null terminated string length
    uint16_t len = 0;
    for (; str[len]; ++len);
    
    int char_index = 0;
    int row = 0;

    //print string
    for (uint16_t i = 0; i < len; ++i) 
    {
        if(char_index > 9)
        {
            //change cursor
            switch (row)
            {
                case 0: lcd_set_cursor(1, 0); break;
                case 1: lcd_set_cursor(2, 0); break;
                case 2: lcd_set_cursor(3, 0); break;
                default: return;
            }
            row++;
            char_index = 0;
        }
        //print char
        lcd_print_char(str[i]);
        char_index++;
    }
}