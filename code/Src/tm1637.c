#include "tm1637.h"

#include <stdlib.h>

void TM1637_delay() {
	for (volatile int i = 0; i < 100; i++);
}

uint8_t segment_digit[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07,
		0x7F, 0x6F };

void set_pin(int pin, int value) {
	if (value)
		GPIOA->ODR |= (1 << pin);
	else
		GPIOA->ODR &= ~(1 << pin);
}

void TM1637_start(int dio_pin, int clk_pin) {
	set_pin(clk_pin, 1);
	set_pin(dio_pin, 1);
	TM1637_delay();
	set_pin(dio_pin, 0);
	TM1637_delay();
}

void TM1637_stop(int dio_pin, int clk_pin) {
	set_pin(clk_pin, 0);
	TM1637_delay();
	set_pin(dio_pin, 0);
	TM1637_delay();
	set_pin(clk_pin, 1);
	TM1637_delay();
	set_pin(dio_pin, 1);
	TM1637_delay();
}

void TM1637_write_byte(int dio_pin, int clk_pin, uint8_t b) {
	for (int i = 0; i < 8; i++) {
		set_pin(clk_pin, 0);
		set_pin(dio_pin, b & 0x01);
		TM1637_delay();
		set_pin(clk_pin, 1);
		TM1637_delay();
		b >>= 1;
	}
	// Skip ACK
	set_pin(clk_pin, 0);
	TM1637_delay();
	set_pin(clk_pin, 1);
	TM1637_delay();
	set_pin(clk_pin, 0);
	TM1637_delay();
}

void TM1637_display_digit(int dio_pin, int clk_pin, int pos, int digit) {
	TM1637_start(dio_pin, clk_pin);
	TM1637_write_byte(dio_pin, clk_pin, 0x44); // Command 1: set data
	TM1637_stop(dio_pin, clk_pin);

	TM1637_start(dio_pin, clk_pin);
	TM1637_write_byte(dio_pin, clk_pin, 0xC0 | pos); // Command 2: set address
	TM1637_write_byte(dio_pin, clk_pin, segment_digit[digit]);
	TM1637_stop(dio_pin, clk_pin);

	TM1637_start(dio_pin, clk_pin);
	TM1637_write_byte(dio_pin, clk_pin, 0x8F); // Command 3: control display
	TM1637_stop(dio_pin, clk_pin);
}


void starting_show1(void) {
    TM1637_display_digit(8, 9, 0, 0); // Tens
    TM1637_display_digit(8, 9, 1, 0); // Units

    // Blank digits 2 and 3
    TM1637_start(8, 9);
    TM1637_write_byte(8, 9, 0x44); // Set data to fixed address mode
    TM1637_stop(8, 9);

    TM1637_start(8, 9);
    TM1637_write_byte(8, 9, 0xC2); // Address for digit 2
    TM1637_write_byte(8, 9, 0x00); // Blank
    TM1637_stop(8, 9);

    TM1637_start(8, 9);
    TM1637_write_byte(8, 9, 0xC3); // Address for digit 3
    TM1637_write_byte(8, 9, 0x00); // Blank
    TM1637_stop(8, 9);

    // Optional: turn on display (brightness 15)
    TM1637_start(8, 9);
    TM1637_write_byte(8, 9, 0x8F);
    TM1637_stop(8, 9);
}

