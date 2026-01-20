
#ifndef TM1637_H
#define TM1637_H

#include "stm32f405xx.h"

extern uint16_t code;
// TM1637
void TM1637_delay(void);
void set_pin(int pin, int value);
void TM1637_start(int dio_pin, int clk_pin);
void TM1637_stop(int dio_pin, int clk_pin);
void TM1637_write_byte(int dio_pin, int clk_pin, uint8_t b);
void TM1637_display_digit(int dio_pin, int clk_pin, int pos, int digit);
void starting_show(void);


#endif
