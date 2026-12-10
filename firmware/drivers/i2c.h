#pragma once
#include <stdint.h>

#define I2C_OK           0
#define I2C_ERR_TIMEOUT -1
#define I2C_ERR_NACK    -2
#define I2C_ERR_BUS     -3
#define I2C_ERR_ARG     -4

void i2c_init(void);                                                   /* I2C1, PB8/PB9, ~381 kHz */
void i2c_recover(void);                                                /* libera SDA preso e reinicia o periferico */
int  i2c_write(uint8_t a7, uint8_t reg, const uint8_t *b, uint8_t n);
int  i2c_read (uint8_t a7, uint8_t reg, uint8_t *b, uint8_t n);        /* n >= 1; reg autoincrementa no sensor */
