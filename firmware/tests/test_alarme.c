/* Testes da faixa do alarme e da logica dos botoes, no PC. O tempo e simulado em ms. */
#include <stdio.h>
#include <stdint.h>
#include "alarme.h"

static int falhas, total;
#define CHECK(c) do { total++; if (!(c)) { falhas++; printf("    falhou, linha %d: %s\n", __LINE__, #c); } } while (0)

static uint32_t t;
static void passa(uint16_t bpm, uint32_t ms) { for (uint32_t i = 0; i < ms; i += 10) { t += 10; alarme_atualiza(bpm, t); } }
static void zera(void) { alarme_init(); t = 100000; }

static void t_inicial(void)
{
  zera();
  CHECK(alarme_min() == 60 && alarme_max() == 100 && alarme_edicao() == EDICAO_NENHUMA && !alarme_ativo());
}

static void t_alarme_liga_e_desliga(void)
{
  zera();
  passa(110, 1400); CHECK(!alarme_ativo());                  /* fora, mas ainda nao 1,5 s */
  passa(110, 200);  CHECK(alarme_ativo());                   /* confirmou */
  passa(90, 1400);  CHECK(alarme_ativo());                   /* voltou, ainda nao liberou */
  passa(90, 200);   CHECK(!alarme_ativo());
}

static void t_fora_curto_nao_liga(void)
{
  zera();
  passa(110, 1000); passa(90, 100); passa(110, 1000);        /* interrompido: a contagem recomeca */
  CHECK(!alarme_ativo());
  passa(110, 600);  CHECK(alarme_ativo());
}

static void t_limites_inclusivos(void)
{
  zera();
  passa(60, 5000);  CHECK(!alarme_ativo());                  /* 60 e 100 estao dentro */
  passa(100, 5000); CHECK(!alarme_ativo());
  passa(59, 2000);  CHECK(alarme_ativo());
  passa(100, 2000); CHECK(!alarme_ativo());
  passa(101, 2000); CHECK(alarme_ativo());
}

static void t_sem_medida_silencia(void)
{
  zera();
  passa(120, 3000); CHECK(alarme_ativo());
  passa(0, 10);     CHECK(!alarme_ativo());                  /* dedo saiu: silencio na hora */
  passa(0, 5000);   CHECK(!alarme_ativo());
}

static void t_modo(void)
{
  zera();
  alarme_modo(t); CHECK(alarme_edicao() == EDICAO_MIN);
  alarme_modo(t); CHECK(alarme_edicao() == EDICAO_MAX);
  alarme_modo(t); CHECK(alarme_edicao() == EDICAO_MIN);
}

static void t_ajuste_minimo(void)
{
  zera();
  alarme_ajuste(t); CHECK(alarme_min() == 60);               /* fora da edicao: nada */
  alarme_modo(t);
  alarme_ajuste(t); CHECK(alarme_min() == 65);
  for (int i = 0; i < 6; i++) alarme_ajuste(t);              /* 70, 75, 80, 85, 90, 95 */
  CHECK(alarme_min() == 95);
  alarme_ajuste(t); CHECK(alarme_min() == 40);               /* 100 nao cabe (maximo e 100): volta ao piso */
  CHECK(alarme_max() == 100);
}

static void t_ajuste_maximo(void)
{
  zera();
  alarme_modo(t); alarme_modo(t);
  alarme_ajuste(t); CHECK(alarme_max() == 105);
  for (int i = 0; i < 19; i++) alarme_ajuste(t);             /* ate 200 */
  CHECK(alarme_max() == 200);
  alarme_ajuste(t); CHECK(alarme_max() == 65);               /* passou do teto: minimo (60) + 5 */
}

static void t_timeout_da_edicao(void)
{
  zera();
  alarme_modo(t);
  passa(80, 4900); CHECK(alarme_edicao() == EDICAO_MIN);
  alarme_ajuste(t);                                          /* aperto reinicia o tempo */
  passa(80, 4900); CHECK(alarme_edicao() == EDICAO_MIN);
  passa(80, 200);  CHECK(alarme_edicao() == EDICAO_NENHUMA);
  alarme_ajuste(t); CHECK(alarme_min() == 65);               /* o ajuste feito antes ficou valendo */
}

static void t_nova_faixa_reavalia(void)
{
  zera();
  passa(110, 2000); CHECK(alarme_ativo());
  alarme_modo(t); alarme_modo(t);                            /* edita o maximo */
  for (int i = 0; i < 3; i++) alarme_ajuste(t);              /* 115 */
  CHECK(alarme_max() == 115);
  passa(110, 1000); CHECK(alarme_ativo());
  passa(110, 1000); CHECK(!alarme_ativo());                  /* 110 agora esta dentro: libera */
}

static unsigned rnd(void) { static uint32_t s = 7; s = s * 1103515245u + 12345u; return (s >> 16) & 0x7FFF; }
static void t_invariantes(void)
{
  zera();
  int ok = 1;
  for (int i = 0; i < 20000; i++)
  {
    switch (rnd() % 3) { case 0: alarme_modo(t); break; case 1: alarme_ajuste(t); break; default: t += rnd() % 3000; alarme_atualiza(rnd() % 250, t); }
    if (alarme_min() < BPM_LIMITE_MIN || alarme_max() > BPM_LIMITE_MAX || alarme_min() + PASSO_BPM > alarme_max()) ok = 0;
    if (alarme_min() % PASSO_BPM || alarme_max() % PASSO_BPM) ok = 0;
  }
  CHECK(ok);                                                 /* minimo + 5 <= maximo, dentro de 40 a 200, sempre em passos de 5 */
}

int main(void)
{
  static const struct { const char *nome; void (*f)(void); } tb[] = {
    {"faixa inicial 60 a 100", t_inicial}, {"alarme liga e desliga com atraso", t_alarme_liga_e_desliga},
    {"fora da faixa por pouco tempo nao liga", t_fora_curto_nao_liga}, {"limites inclusivos", t_limites_inclusivos},
    {"sem medida silencia", t_sem_medida_silencia}, {"MODO alterna minimo e maximo", t_modo},
    {"AJUSTE do minimo", t_ajuste_minimo}, {"AJUSTE do maximo", t_ajuste_maximo},
    {"tempo limite da edicao", t_timeout_da_edicao}, {"nova faixa reavalia o alarme", t_nova_faixa_reavalia},
    {"invariantes com apertos aleatorios", t_invariantes},
  };
  for (unsigned i = 0; i < sizeof tb / sizeof tb[0]; i++)
  {
    int antes = falhas; tb[i].f();
    printf("%s %s\n", falhas == antes ? "ok   " : "FALHA", tb[i].nome);
  }
  printf("%d verificacoes, %d falhas\n", total, falhas);
  return falhas != 0;
}
