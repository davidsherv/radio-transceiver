#ifndef LCD_H
#define LCD_H

#include <xc.h>
#include <stdint.h>

void lcd_cmd(const uint8_t command);
void lcd_init(void);
void lcd_set_cursor(char row, char col);
void lcd_print_char(const uint8_t c);
void lcd_print_str(const char *str);

#endif