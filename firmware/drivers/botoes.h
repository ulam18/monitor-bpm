#pragma once
#include <stdint.h>

#define BOTAO_MODO   0U     /* PA0, "Botao1" no esquemático (SW3) */
#define BOTAO_AJUSTE 1U     /* PA1, "Botao2" no esquemático (SW2) */

void    botoes_init(void);                  /* PA0/PA1 como entrada; amostragem a cada 1 ms no SysTick */
uint8_t botao_evento(uint8_t id);           /* 1 por aperto confirmado (debounce de 20 ms) */
uint8_t botao_pressionado(uint8_t id);      /* nivel ja filtrado: 1 = pressionado */
