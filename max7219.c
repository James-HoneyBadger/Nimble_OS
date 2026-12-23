#include <avr/io.h>
#include "max7219.h"
#define CS _BV(PB2)
#define DIN _BV(PB3)
#define CLK _BV(PB5)
static void reg_write(uint8_t reg, uint8_t val) {
    uint16_t word = ((uint16_t)reg << 8) | val;
    PORTB &= (uint8_t)~CS;
    for (uint8_t i=0;i<16;i++) {
        PORTB &= (uint8_t)~CLK;
        if (word & 0x8000u) PORTB |= DIN; else PORTB &= (uint8_t)~DIN;
        PORTB |= CLK;
        word <<= 1;
    }
    PORTB &= (uint8_t)~CLK;
    PORTB |= CS;
}
void matrix_show(const uint8_t rows[8]) {
    for (uint8_t y=0;y<8;y++) reg_write(y+1,rows[y]);
}
void matrix_init(void) {
    PORTB = (PORTB | CS) & (uint8_t)~(DIN|CLK);
    DDRB |= CS|DIN|CLK;
    reg_write(0x0c,0); /* shutdown while configuring */
    reg_write(0x0f,0); /* exit test mode */
    reg_write(0x09,0); /* raw pixels */
    reg_write(0x0b,7); /* all 8 rows */
    reg_write(0x0a,1); /* modest intensity */
    const uint8_t blank[8]={0};
    matrix_show(blank);
    reg_write(0x0c,1);
}
