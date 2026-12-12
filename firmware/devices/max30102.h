#pragma once
#include <stdint.h>

#define MAX30102_ERR_ID -10

/* Diagnostico da FIFO (so leitura, para inspecionar no GDB: p max30102_diag) */
typedef struct {
  uint8_t  int_status, wr, ovf, rd;     /* ultimo INT_STATUS1 e ponteiros lidos */
  uint8_t  n_ultimo;                    /* amostras disponiveis na ultima leitura */
  uint32_t leituras;                    /* chamadas de max30102_read() sem erro de I2C */
  uint32_t vazias;                      /* leituras que acharam a FIFO vazia (n = 0) */
  uint32_t com_overflow;                /* leituras com OVF_COUNTER != 0 (amostras perdidas) */
  uint32_t cheias;                      /* leituras com a FIFO cheia (32 amostras) */
  uint32_t erros_i2c;                   /* leituras que falharam no I2C */
  uint32_t amostras;                    /* total de amostras entregues ao algoritmo */
} Max30102Diag;
extern volatile Max30102Diag max30102_diag;

int max30102_init(void);                            /* 0 ou erro (i2c.h / MAX30102_ERR_ID) */
int max30102_read(uint32_t *out, uint8_t max);      /* le ate max amostras da FIFO; retorna quantas ou erro */
