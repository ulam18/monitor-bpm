#pragma once
#include <stdint.h>

#define MAX30102_ERR_ID -10

int max30102_init(void);                            /* 0 ou erro (i2c.h / MAX30102_ERR_ID) */
int max30102_read(uint32_t *out, uint8_t max);      /* le ate max amostras da FIFO; retorna quantas ou erro */
