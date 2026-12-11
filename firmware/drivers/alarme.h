#pragma once
#include <stdint.h>

/* Faixa do alarme de BPM, ajuste pelos botoes e decisao de alarme. Logica pura (sem hardware):
 * o tempo entra por parametro (ms) e o teste roda no PC (tests/test_alarme.c). Valores ilustrativos,
 * sem finalidade diagnostica. */
#define FAIXA_INICIAL_MIN  60U
#define FAIXA_INICIAL_MAX  100U
#define BPM_LIMITE_MIN     40U      /* o limite minimo nao desce disto */
#define BPM_LIMITE_MAX     200U     /* o limite maximo nao passa disto */
#define PASSO_BPM          5U
#define EDICAO_TIMEOUT_MS  5000U    /* sem apertos por este tempo, sai da edicao */
#define ALARME_CONFIRMA_MS 1500U    /* fora da faixa por este tempo liga o alarme (T9: ate 3 s) */
#define ALARME_LIBERA_MS   1500U    /* dentro da faixa por este tempo desliga */

typedef enum { EDICAO_NENHUMA = 0, EDICAO_MIN, EDICAO_MAX } AlarmeEdicao;

void         alarme_init(void);
void         alarme_modo(uint32_t agora_ms);       /* aperto de MODO: entra na edicao / alterna minimo e maximo */
void         alarme_ajuste(uint32_t agora_ms);     /* aperto de AJUSTE: soma um passo ao limite em edicao */
void         alarme_atualiza(uint16_t bpm, uint32_t agora_ms);   /* chamar a cada volta do laco; bpm 0 = sem medida */

uint8_t      alarme_ativo(void);
uint16_t     alarme_min(void);
uint16_t     alarme_max(void);
AlarmeEdicao alarme_edicao(void);
