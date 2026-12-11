/* Testes do algoritmo de BPM no PC, com PPG sintetico a 100 amostras/s.
 * A forma de onda (pico sistolico + onda dicrotica) e simulada; o sinal do MAX30102 real
 * tera outra forma, entao estes testes validam a logica, e nao a calibracao. */
#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include "bpm.h"

#define PI 3.14159265358979
#define FS 100

typedef struct { double bpm, amp, ruido, deriva, dc, fase; int invertido; } Gen;

static uint32_t lcg = 12345;
static double rnd(void) { lcg = lcg * 1103515245u + 12345u; return ((lcg >> 16) & 0x7FFF) / 16384.0 - 1.0; }  /* [-1, 1) */

static double pulso(double f)                       /* 0..1: sistole em 0,15 e onda dicrotica em 0,45 do periodo */
{
  return exp(-pow((f - 0.15) / 0.07, 2)) + 0.4 * exp(-pow((f - 0.45) / 0.09, 2));
}

static uint32_t amostra(Gen *g, int i)
{
  g->fase += g->bpm / 60.0 / FS;
  g->fase -= floor(g->fase);
  double x = g->dc + (g->invertido ? -1 : 1) * g->amp * pulso(g->fase)
           + g->deriva * sin(2 * PI * 0.2 * i / FS) + g->ruido * rnd();
  if (x < 0) x = 0;
  if (x > 131071) x = 131071;
  return (uint32_t)x;
}

static Gen novo(double bpm) { Gen g = { bpm, 1000, 100, 0, 60000, 0, 1 }; return g; }

/* roda 'seg' segundos; devolve o ultimo BPM e o instante (s) da primeira medida */
static int roda(Gen *g, int seg, double *t_primeira, int *i0)
{
  int bpm = 0; if (t_primeira) *t_primeira = -1;
  for (int i = 0; i < seg * FS; i++)
  {
    bpm = bpm_processa(amostra(g, (i0 ? *i0 : 0) + i));
    if (bpm && t_primeira && *t_primeira < 0) *t_primeira = (double)i / FS;
  }
  if (i0) *i0 += seg * FS;
  return bpm;
}

static int falhas, total;
#define CHECK(c) do { total++; if (!(c)) { falhas++; printf("    falhou, linha %d: %s\n", __LINE__, #c); } } while (0)
static int perto(int a, int b, int tol) { return a >= b - tol && a <= b + tol; }

static void t_frequencias(void)
{
  static const int f[] = {45, 60, 72, 90, 120, 150, 180};
  for (unsigned k = 0; k < sizeof f / sizeof f[0]; k++)
  {
    bpm_reset(); Gen g = novo(f[k]); double t1;
    int r = roda(&g, 20, &t1, 0);
    if (!perto(r, f[k], 2)) printf("    %d BPM -> %d\n", f[k], r);
    CHECK(perto(r, f[k], 2));
    double per = 60.0 / f[k];
    CHECK(t1 >= 4 * per - 0.1 && t1 <= 4.15 * per + 1.0);   /* so publica com 4 intervalos (5 batimentos) */
  }
}

static void t_ruido(void)
{
  bpm_reset(); Gen g = novo(72); g.ruido = 300;
  int r = roda(&g, 30, 0, 0); if (!perto(r, 72, 2)) printf("    ruido: %d\n", r);
  CHECK(perto(r, 72, 2));
}

static void t_deriva(void)
{
  bpm_reset(); Gen g = novo(75); g.deriva = 2000;      /* linha de base de 0,2 Hz com o dobro da amplitude do pulso */
  int r = roda(&g, 30, 0, 0); if (!perto(r, 75, 3)) printf("    deriva: %d\n", r);
  CHECK(perto(r, 75, 3));
}

static void t_amplitude(void)
{
  bpm_reset(); Gen g = novo(72); g.amp = 300; g.ruido = 30;
  int r = roda(&g, 20, 0, 0); if (!perto(r, 72, 2)) printf("    amp 300: %d\n", r);
  CHECK(perto(r, 72, 2));
  bpm_reset(); g = novo(72); g.amp = 40; g.ruido = 10;      /* fraco demais: nao publica */
  CHECK(roda(&g, 20, 0, 0) == 0);
}

static void t_polaridade(void)                               /* batimento como pico no valor bruto */
{
  static const int f[] = {50, 60, 72, 100, 140};
  for (unsigned k = 0; k < sizeof f / sizeof f[0]; k++)
  {
    bpm_reset(); Gen g = novo(f[k]); g.invertido = 0; double t1;
    int r = roda(&g, 30, &t1, 0);
    if (!perto(r, f[k], 2)) printf("    oposta %d BPM -> %d\n", f[k], r);
    CHECK(perto(r, f[k], 2));
  }
}

static void t_sem_pulso(void)                                /* so ruido: nao pode publicar BPM estavel */
{
  bpm_reset(); Gen g = novo(72); g.amp = 0; g.ruido = 100;
  int publicou = 0;
  for (int i = 0; i < 120 * FS; i++) if (bpm_processa(amostra(&g, i))) publicou++;
  if (publicou) printf("    ruido puro publicou BPM em %d amostras\n", publicou);
  CHECK(publicou == 0);
}

static void t_mudanca(void)
{
  bpm_reset(); Gen g = novo(60); int i0 = 0;
  CHECK(perto(roda(&g, 20, 0, &i0), 60, 2));
  g.bpm = 100;
  int r = roda(&g, 20, 0, &i0); if (!perto(r, 100, 2)) printf("    apos mudanca: %d\n", r);
  CHECK(perto(r, 100, 2));
}

static void t_perda_e_reset(void)
{
  bpm_reset(); Gen g = novo(72); int i0 = 0;
  CHECK(perto(roda(&g, 15, 0, &i0), 72, 2));
  g.amp = 0; g.ruido = 0;                                    /* dedo saiu: sinal constante */
  CHECK(roda(&g, 4, 0, &i0) == 0);                           /* perde a medida em ate 3 s */
  g.amp = 1000; g.ruido = 100;
  roda(&g, 15, 0, &i0); CHECK(perto(roda(&g, 5, 0, &i0), 72, 2));
  bpm_reset(); CHECK(bpm_processa(60000) == 0);              /* reset zera tudo */
}

int main(void)
{
  static const struct { const char *nome; void (*f)(void); } t[] = {
    {"frequencias 45 a 180 BPM", t_frequencias}, {"ruido", t_ruido}, {"deriva da linha de base", t_deriva},
    {"amplitude baixa e sinal fraco", t_amplitude}, {"polaridade oposta (pico no bruto)", t_polaridade},
    {"so ruido, sem pulso", t_sem_pulso}, {"mudanca de frequencia", t_mudanca}, {"perda do sinal e reset", t_perda_e_reset},
  };
  for (unsigned i = 0; i < sizeof t / sizeof t[0]; i++)
  {
    int antes = falhas; t[i].f();
    printf("%s %s\n", falhas == antes ? "ok   " : "FALHA", t[i].nome);
  }
  printf("%d verificacoes, %d falhas\n", total, falhas);
  return falhas != 0;
}
