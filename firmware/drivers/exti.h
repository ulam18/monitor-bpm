#pragma once
#include <stdint.h>

extern volatile uint8_t exti1_pendente;   /* 1 = sensor sinalizou dados; o laco principal limpa */
void exti1_init(void);                    /* PB1, borda de descida (INT ativo em baixo) */
