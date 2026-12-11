#pragma once
#include <stdint.h>

/* Calculo de BPM em fluxo, so com inteiros (sem ponto flutuante, sem libc).
 * Entrada: uma amostra do sensor por chamada, a 100 amostras/s.
 * Saida: BPM atual, ou 0 enquanto nao ha medida confiavel (menos de 4 intervalos
 * concordantes, sinal fraco ou mais de 2 s sem batimento). */
void     bpm_reset(void);                 /* chame quando o dedo sai do sensor */
uint16_t bpm_processa(uint32_t amostra);
