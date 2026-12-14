#pragma once
#include <stdint.h>

/* Vigia do sensor: decide, so com o tempo, (1) quando reiniciar o MAX30102 por falta de amostras
 * e (2) quando o LED verde deve ficar aceso. Sem hardware: testavel no PC (tests/test_vigia.c).
 * O main.c so executa as decisoes (i2c_recover + max30102_init, gpio do LED). */

#define VIGIA_SEM_DADO_MS  3000U   /* sem amostras por este tempo: o sensor e dado como parado */
#define VIGIA_REINIT_MS     500U   /* intervalo minimo entre duas re-inicializacoes */
#define VIGIA_VERDE_MS       20U   /* duracao do flash do LED verde */

typedef struct {
  uint32_t t_ultimo_dado;          /* chegada do ultimo bloco com amostras (ou o inicio) */
  uint32_t t_reinit;               /* ultima re-inicializacao pedida */
  uint32_t t_verde;                /* inicio do flash do verde */
  uint8_t  tem_reinit;             /* ja houve alguma re-inicializacao desde o ultimo dado */
  uint8_t  verde;                  /* flash em curso */
  uint32_t reinits;                /* total de re-inicializacoes (diagnostico) */
} Vigia;

void    vigia_init(Vigia *v, uint32_t agora);            /* da carencia de VIGIA_SEM_DADO_MS antes da 1a re-init */
void    vigia_dado(Vigia *v, uint32_t agora);            /* chegou um bloco com n > 0: zera a espera e dispara o verde */
uint8_t vigia_sem_dado(const Vigia *v, uint32_t agora);  /* 1 = passou VIGIA_SEM_DADO_MS sem amostras */
uint8_t vigia_reinit(Vigia *v, uint32_t agora);          /* 1 = reinicie o sensor agora (no maximo 1 a cada VIGIA_REINIT_MS) */
uint8_t vigia_verde(Vigia *v, uint32_t agora);           /* nivel desejado do LED verde (1 = aceso) */
