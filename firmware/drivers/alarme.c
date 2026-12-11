#include "alarme.h"

static struct {
  uint16_t     min, max;
  AlarmeEdicao ed;
  uint32_t     t_aperto;      /* ultimo aperto, para o tempo limite da edicao */
  uint32_t     t0;            /* inicio da mudanca pendente do alarme */
  uint8_t      ativo, pend;
} s;

void alarme_init(void)
{
  s.min = FAIXA_INICIAL_MIN; s.max = FAIXA_INICIAL_MAX;
  s.ed = EDICAO_NENHUMA; s.ativo = 0; s.pend = 0;
}

void alarme_modo(uint32_t agora)
{
  s.ed = (s.ed == EDICAO_MIN) ? EDICAO_MAX : EDICAO_MIN;      /* nenhuma -> minimo -> maximo -> minimo ... */
  s.t_aperto = agora;
}

void alarme_ajuste(uint32_t agora)
{
  if (s.ed == EDICAO_NENHUMA) return;                         /* fora da edicao, AJUSTE nao faz nada */
  s.t_aperto = agora;
  if (s.ed == EDICAO_MIN)
  {
    s.min += PASSO_BPM;
    if (s.min > s.max - PASSO_BPM) s.min = BPM_LIMITE_MIN;    /* passou do maximo menos um passo: volta ao piso */
  }
  else
  {
    s.max += PASSO_BPM;
    if (s.max > BPM_LIMITE_MAX) s.max = s.min + PASSO_BPM;    /* passou do teto: volta ao minimo mais um passo */
  }
}

void alarme_atualiza(uint16_t bpm, uint32_t agora)
{
  if (s.ed != EDICAO_NENHUMA && (uint32_t)(agora - s.t_aperto) >= EDICAO_TIMEOUT_MS)
    s.ed = EDICAO_NENHUMA;

  if (bpm == 0) { s.ativo = 0; s.pend = 0; return; }          /* sem medida valida (sem dedo ou medindo): silencio */

  uint8_t fora = (bpm < s.min || bpm > s.max);
  if (fora == s.ativo) { s.pend = 0; return; }                /* nada a mudar */
  if (!s.pend) { s.pend = 1; s.t0 = agora; }
  if ((uint32_t)(agora - s.t0) >= (fora ? ALARME_CONFIRMA_MS : ALARME_LIBERA_MS)) { s.ativo = fora; s.pend = 0; }
}

uint8_t      alarme_ativo(void)  { return s.ativo; }
uint16_t     alarme_min(void)    { return s.min; }
uint16_t     alarme_max(void)    { return s.max; }
AlarmeEdicao alarme_edicao(void) { return s.ed; }
