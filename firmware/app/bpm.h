#pragma once
#include <stdint.h>

/* Calculo de BPM em fluxo, so com inteiros (sem ponto flutuante, sem libc).
 * Entrada: uma amostra do sensor por chamada, a 100 amostras/s.
 * Saida: BPM atual, ou 0 enquanto nao ha medida confiavel (menos de 4 intervalos
 * concordantes, sinal fraco ou mais de 3 s sem batimento). */
/* Diagnostico (so leitura, GDB: p bpm_diag). Nao altera o calculo. */
typedef struct {
  int32_t  env[2];            /* envoltoria de cada detector (d[0]: vales do bruto, d[1]: picos do bruto) */
  uint32_t picos[2];          /* picos aceitos pelo limiar, por detector (acumulado) */
  uint8_t  n_iv[2];           /* intervalos guardados agora */
  uint16_t iv[2][8];          /* intervalos (ms) guardados agora */
  int32_t  y_max, y_min;      /* extremos do sinal filtrado na ultima janela de 256 amostras */
} BpmDiag;
extern volatile BpmDiag bpm_diag;

void     bpm_reset(void);               /* chame quando o dedo sai do sensor */
uint16_t bpm_processa(uint32_t amostra);
