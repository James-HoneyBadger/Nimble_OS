#ifndef HB_MAX7219_H
#define HB_MAX7219_H
#include <stdint.h>
void matrix_init(void);
void matrix_show(const uint8_t rows[8]);
void life_step(uint8_t rows[8]);
#endif
