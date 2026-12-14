/* Testes do vigia (app/vigia.c) no PC: so tempo, sem hardware.
 * Cobrem o sintoma "LED verde pisca, mas o OLED fica em Modo de Espera": o verde so pode
 * piscar com amostras, e o sensor calado por 3 s tem de ser reiniciado a cada 500 ms. */
#include <stdio.h>
#include <stdint.h>
#include "vigia.h"

static int falhas, total;
#define CHECK(c) do { total++; if (!(c)) { falhas++; printf("    falhou, linha %d: %s\n", __LINE__, #c); } } while (0)

static void t_carencia_no_boot(void)                       /* nao reinicia um sensor que acabou de subir */
{
  Vigia v; vigia_init(&v, 1000);
  CHECK(!vigia_sem_dado(&v, 1000));
  CHECK(!vigia_reinit(&v, 1000 + VIGIA_SEM_DADO_MS - 1));
  CHECK(vigia_reinit(&v, 1000 + VIGIA_SEM_DADO_MS));
}

static void t_reinit_a_cada_500(void)
{
  Vigia v; vigia_init(&v, 0);
  uint32_t t = VIGIA_SEM_DADO_MS;
  CHECK(vigia_reinit(&v, t));                              /* 1a: aos 3 s */
  CHECK(!vigia_reinit(&v, t + 1));
  CHECK(!vigia_reinit(&v, t + VIGIA_REINIT_MS - 1));
  CHECK(vigia_reinit(&v, t + VIGIA_REINIT_MS));            /* 2a: 500 ms depois */
  CHECK(!vigia_reinit(&v, t + VIGIA_REINIT_MS + 100));
  CHECK(vigia_reinit(&v, t + 2 * VIGIA_REINIT_MS));        /* 3a */
  CHECK(v.reinits == 3);
}

static void t_dado_cancela_reinit(void)                    /* sensor voltou: para de reiniciar e recomeca a contagem */
{
  Vigia v; vigia_init(&v, 0);
  CHECK(vigia_reinit(&v, 3000));
  vigia_dado(&v, 3200);                                    /* chegou bloco */
  CHECK(!vigia_sem_dado(&v, 3200 + VIGIA_SEM_DADO_MS - 1));
  CHECK(!vigia_reinit(&v, 3700));
  CHECK(!vigia_reinit(&v, 3200 + VIGIA_SEM_DADO_MS - 1));
  CHECK(vigia_reinit(&v, 3200 + VIGIA_SEM_DADO_MS));       /* nova falha: espera 3 s completos, sem herdar o limite de 500 ms */
}

static void t_dado_regular_nunca_reinicia(void)            /* 1 bloco a cada 170 ms por 60 s */
{
  Vigia v; vigia_init(&v, 0);
  int reinits = 0;
  for (uint32_t t = 0; t < 60000; t++)
  {
    if (t % 170 == 0) vigia_dado(&v, t);
    reinits += vigia_reinit(&v, t);
  }
  CHECK(reinits == 0 && v.reinits == 0);
}

static void t_verde_so_com_dado(void)
{
  Vigia v; vigia_init(&v, 0);
  for (uint32_t t = 0; t < 10000; t++) CHECK(!vigia_verde(&v, t));   /* leituras vazias nunca acendem o verde */
}

static void t_verde_flash_de_20ms(void)
{
  Vigia v; vigia_init(&v, 0);
  vigia_dado(&v, 500);
  CHECK(vigia_verde(&v, 500));
  CHECK(vigia_verde(&v, 500 + VIGIA_VERDE_MS - 1));
  CHECK(!vigia_verde(&v, 500 + VIGIA_VERDE_MS));
  CHECK(!vigia_verde(&v, 5000));
  vigia_dado(&v, 6000);                                    /* novo bloco, novo flash */
  CHECK(vigia_verde(&v, 6001));
}

static void t_verde_pisca_no_ritmo_dos_blocos(void)        /* ~5,9 piscadas/s com blocos de 170 ms */
{
  Vigia v; vigia_init(&v, 0);
  int subidas = 0, antes = 0;
  for (uint32_t t = 0; t < 10000; t++)
  {
    if (t % 170 == 0) vigia_dado(&v, t);
    int agora = vigia_verde(&v, t);
    if (agora && !antes) subidas++;
    antes = agora;
  }
  CHECK(subidas == 59);                                    /* 10000 / 170 = 58,8 -> blocos em t = 0, 170, ..., 9996 (59) */
}

static void t_overflow_do_contador(void)                   /* systick de 32 bits dando a volta */
{
  Vigia v; vigia_init(&v, 0xFFFFFF00u);
  CHECK(!vigia_sem_dado(&v, 0xFFFFFF00u + 100));
  CHECK(!vigia_reinit(&v, 0xFFFFFF00u + VIGIA_SEM_DADO_MS - 1));
  CHECK(vigia_reinit(&v, 0xFFFFFF00u + VIGIA_SEM_DADO_MS));          /* cruza o zero */
  vigia_dado(&v, 0xFFFFFFF0u);
  CHECK(vigia_verde(&v, 0xFFFFFFF0u + 10));
  CHECK(!vigia_verde(&v, 0xFFFFFFF0u + VIGIA_VERDE_MS));
}

int main(void)
{
  static const struct { const char *nome; void (*f)(void); } t[] = {
    {"carencia no boot", t_carencia_no_boot}, {"re-init a cada 500 ms", t_reinit_a_cada_500},
    {"dado cancela re-init", t_dado_cancela_reinit}, {"dado regular nao reinicia", t_dado_regular_nunca_reinicia},
    {"verde so com dado", t_verde_so_com_dado}, {"verde flash 20 ms", t_verde_flash_de_20ms},
    {"verde no ritmo dos blocos", t_verde_pisca_no_ritmo_dos_blocos}, {"overflow do contador", t_overflow_do_contador},
  };
  for (unsigned i = 0; i < sizeof t / sizeof t[0]; i++)
  {
    int antes = falhas; t[i].f();
    printf("%s %s\n", falhas == antes ? "ok   " : "FALHA", t[i].nome);
  }
  printf("%d verificacoes, %d falhas\n", total, falhas);
  return falhas != 0;
}
