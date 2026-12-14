#include "vigia.h"

static uint8_t passou(uint32_t agora, uint32_t t0, uint32_t dt)   /* seguro contra overflow do contador */
{
  return (uint32_t)(agora - t0) >= dt;
}

void vigia_init(Vigia *v, uint32_t agora)
{
  v->t_ultimo_dado = agora; v->t_reinit = agora; v->t_verde = agora;
  v->tem_reinit = 0; v->verde = 0; v->reinits = 0;
}

void vigia_dado(Vigia *v, uint32_t agora)
{
  v->t_ultimo_dado = agora;
  v->tem_reinit = 0;                  /* voltou a entregar: a proxima falha comeca nova contagem de 3 s */
  v->verde = 1; v->t_verde = agora;
}

uint8_t vigia_sem_dado(const Vigia *v, uint32_t agora)
{
  return passou(agora, v->t_ultimo_dado, VIGIA_SEM_DADO_MS);
}

uint8_t vigia_reinit(Vigia *v, uint32_t agora)
{
  if (!vigia_sem_dado(v, agora)) return 0;
  if (v->tem_reinit && !passou(agora, v->t_reinit, VIGIA_REINIT_MS)) return 0;
  v->tem_reinit = 1; v->t_reinit = agora; v->reinits++;
  return 1;
}

uint8_t vigia_verde(Vigia *v, uint32_t agora)
{
  if (v->verde && passou(agora, v->t_verde, VIGIA_VERDE_MS)) v->verde = 0;
  return v->verde;
}
