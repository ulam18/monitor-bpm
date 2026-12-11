/* Testes do debounce no PC: o nivel lido (1 = pressionado) entra a cada 1 ms, como no SysTick. */
#include <stdio.h>
#include <stdint.h>
#include "debounce.h"

static int falhas, total;
#define CHECK(c) do { total++; if (!(c)) { falhas++; printf("    falhou, linha %d: %s\n", __LINE__, #c); } } while (0)

static uint32_t lcg = 2024;
static unsigned rnd(unsigned n) { lcg = lcg * 1103515245u + 12345u; return (lcg >> 16) % n; }

static void nivel(Deb *d, uint8_t p, int ms) { while (ms-- > 0) deb_amostra(d, p); }
static void quique(Deb *d, int ms) { while (ms-- > 0) deb_amostra(d, (uint8_t)rnd(2)); }   /* oscilacao aleatoria */

static void t_aperto_limpo(void)
{
  Deb d = {0};
  nivel(&d, 1, 19);
  CHECK(!d.estavel && !deb_evento(&d));                    /* 19 ms: ainda nao */
  nivel(&d, 1, 1);
  CHECK(d.estavel && deb_evento(&d) && !deb_evento(&d));   /* 20 ms: confirma, um evento so */
  nivel(&d, 1, 200);
  CHECK(d.estavel && !deb_evento(&d));                     /* segurar nao repete */
}

static void t_pulso_curto(void)
{
  Deb d = {0};
  nivel(&d, 1, 19); nivel(&d, 0, 50);
  CHECK(!d.estavel && !deb_evento(&d));                    /* 19 ms de pulso: descartado */
  nivel(&d, 1, 20); nivel(&d, 0, 50);
  CHECK(deb_evento(&d));                                   /* 20 ms: vale */
}

static void t_quique_no_aperto(void)
{
  Deb d = {0};
  quique(&d, 6);
  nivel(&d, 1, 13);                                        /* sequencia seguida de 1 no maximo 6 + 13 = 19 ms */
  CHECK(!d.estavel && d.n_press == 0);
  nivel(&d, 1, 30);
  CHECK(d.estavel && d.n_press == 1);                      /* um aperto so, apesar do quique */
}

static void t_soltar(void)
{
  Deb d = {0};
  nivel(&d, 1, 50); deb_evento(&d);
  nivel(&d, 0, 19); CHECK(d.estavel);                      /* 19 ms soltado: ainda apertado */
  nivel(&d, 0, 1);  CHECK(!d.estavel && !deb_evento(&d));  /* 20 ms: solto, sem evento */
}

static void t_nunca_chega_a_20(void)
{
  Deb d = {0};
  for (int i = 0; i < 100; i++) { nivel(&d, 1, 19); nivel(&d, 0, 1); }   /* 19 ms de 1 e 1 ms de 0, sempre */
  CHECK(d.n_press == 0 && !d.estavel);
  Deb e = {0};
  for (int i = 0; i < 2000; i++) deb_amostra(&e, i & 1);                  /* 1,0,1,0... */
  CHECK(e.n_press == 0 && !e.estavel);
}

static void t_50_apertos(void)                                            /* T5: 50 apertos = 50 eventos */
{
  Deb d = {0}; int eventos = 0;
  for (int k = 0; k < 50; k++)
  {
    quique(&d, (int)rnd(9) + 1);                           /* quique ao apertar: ate 9 ms */
    nivel(&d, 1, 60 + (int)rnd(140));
    for (int j = 0; j < 3; j++) { nivel(&d, 0, (int)rnd(8) + 1); nivel(&d, 1, (int)rnd(8) + 1); }  /* quique no meio do aperto */
    nivel(&d, 1, 25);
    nivel(&d, 0, (int)rnd(8) + 1); nivel(&d, 1, (int)rnd(5) + 1);         /* quique ao soltar (curto) */
    nivel(&d, 0, 60 + (int)rnd(90));
    while (deb_evento(&d)) eventos++;
  }
  if (eventos != 50) printf("    eventos = %d\n", eventos);
  CHECK(eventos == 50);
}

static void t_acumulo_e_volta_do_contador(void)
{
  Deb d = {0};
  for (int i = 0; i < 3; i++) { nivel(&d, 1, 30); nivel(&d, 0, 30); }
  CHECK(deb_evento(&d) && deb_evento(&d) && deb_evento(&d) && !deb_evento(&d));   /* 3 apertos sem ler: 3 eventos */
  int eventos = 0;
  for (int i = 0; i < 300; i++) { nivel(&d, 1, 30); nivel(&d, 0, 30); while (deb_evento(&d)) eventos++; }
  CHECK(eventos == 300);                                                          /* contador de 8 bits deu a volta */
}

static void t_dois_botoes(void)
{
  Deb a = {0}, b = {0};
  for (int i = 0; i < 100; i++) { deb_amostra(&a, 1); deb_amostra(&b, 0); }
  CHECK(deb_evento(&a) && !deb_evento(&b));
}

int main(void)
{
  static const struct { const char *nome; void (*f)(void); } t[] = {
    {"aperto limpo (20 ms)", t_aperto_limpo}, {"pulso curto descartado", t_pulso_curto},
    {"quique no aperto", t_quique_no_aperto}, {"soltar", t_soltar}, {"nunca chega a 20 ms", t_nunca_chega_a_20},
    {"50 apertos = 50 eventos (T5)", t_50_apertos}, {"acumulo e volta do contador", t_acumulo_e_volta_do_contador},
    {"dois botoes independentes", t_dois_botoes},
  };
  for (unsigned i = 0; i < sizeof t / sizeof t[0]; i++)
  {
    int antes = falhas; t[i].f();
    printf("%s %s\n", falhas == antes ? "ok   " : "FALHA", t[i].nome);
  }
  printf("%d verificacoes, %d falhas\n", total, falhas);
  return falhas != 0;
}
