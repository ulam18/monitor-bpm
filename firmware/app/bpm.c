#include "bpm.h"

/* ---- Parametros (100 amostras/s, 1 amostra = 10 ms) ---- */
#define MS_AMOSTRA     10
#define DC_SHIFT       5      /* passa-altas de 1a ordem (media movel exponencial de 32 amostras, ~0,5 Hz); */
                              /* usada duas vezes em cascata: tira o nivel DC e a deriva lenta da linha de base */
#define MA_N           5      /* passa-baixas: media de 5 amostras (50 ms) */
#define ENV_SHIFT      7      /* decaimento da envoltoria dos picos: 1/128 por amostra */
#define MIN_PICO       500    /* pico minimo do sinal filtrado (soma de 5 amostras, ~100 LSB de AC) */
#define REFRATARIO     30     /* amostras (300 ms) entre picos: no maximo 200 BPM */
#define IV_MAX_MS      1500   /* intervalo maximo valido: 40 BPM */
#define PERDA_AMOSTRAS 300    /* 3 s sem pico: perde a medida */
#define N_IV           8      /* intervalos guardados */
#define N_MIN          4      /* intervalos concordantes para publicar (~5 s) */
#define TOL_PCT        20     /* concordante = ate 20% da mediana */

/* Dois detectores em paralelo, um para cada polaridade do sinal filtrado y (y = nivel medio - bruto):
 *   d[0]: picos de y   = vales do valor bruto (como o MAX30102 reflexivo costuma entregar)
 *   d[1]: picos de -y  = picos do valor bruto
 * A polaridade certa da um pico por batimento (intervalos regulares). A errada pode pegar tambem a
 * incisura dicrotica e sai irregular, nao publicando. Vale o d[0] se ele publicar, senao o d[1]. */
typedef struct {
  int32_t  env;                 /* envoltoria dos picos */
  uint32_t ultimo;              /* instante do ultimo pico */
  uint8_t  tem_pico;
  uint16_t iv[N_IV];            /* intervalos em ms */
  uint8_t  n_iv, i_iv;
  uint16_t bpm;
} Det;

static struct {
  int32_t  dc1s, dc2s;          /* niveis medios x 2^DC_SHIFT (um por estagio) */
  int32_t  ma[MA_N], soma;      /* janela da media movel */
  uint8_t  im;
  int32_t  y1, y2;              /* filtrado em n-1 e n-2 */
  uint32_t n;                   /* contador de amostras */
  Det      d[2];
} s;

volatile BpmDiag bpm_diag;
static int32_t dg_max, dg_min;

void bpm_reset(void)
{
  uint8_t *p = (uint8_t *)&s;                       /* sem memset: o link e -nostdlib */
  for (unsigned i = 0; i < sizeof s; i++) p[i] = 0;
}

static uint16_t calcula(const Det *d)
{
  if (d->n_iv < N_MIN) return 0;

  uint16_t a[N_IV];
  for (uint8_t i = 0; i < d->n_iv; i++)             /* ordena uma copia (insercao) */
  {
    uint16_t v = d->iv[i]; int j = i;
    while (j > 0 && a[j - 1] > v) { a[j] = a[j - 1]; j--; }
    a[j] = v;
  }
  uint32_t med = a[d->n_iv / 2], soma = 0, k = 0;
  for (uint8_t i = 0; i < d->n_iv; i++)             /* media so dos concordantes com a mediana */
  {
    uint32_t dif = a[i] > med ? a[i] - med : med - a[i];
    if (dif * 100 <= med * TOL_PCT) { soma += a[i]; k++; }
  }
  uint32_t need = (d->n_iv * 3u + 3u) / 4u;          /* pelo menos 3/4 dos intervalos guardados concordam */
  if (need < N_MIN) need = N_MIN;
  if (k < need) return 0;
  uint32_t media = soma / k;
  return (uint16_t)((60000 + media / 2) / media);   /* BPM = 60000 / intervalo medio */
}

static void pico(Det *d, uint32_t t)
{
  if (d->tem_pico)
  {
    uint32_t dist = t - d->ultimo;
    if (dist < REFRATARIO) return;                  /* muito perto do anterior: ignora */
    uint32_t ms = dist * MS_AMOSTRA;
    if (ms <= IV_MAX_MS)                            /* batimento perdido (intervalo longo demais): nao entra na lista */
    {
      d->iv[d->i_iv] = (uint16_t)ms;
      d->i_iv = (uint8_t)((d->i_iv + 1) % N_IV);
      if (d->n_iv < N_IV) d->n_iv++;
    }
  }
  d->ultimo = t; d->tem_pico = 1;
  d->bpm = calcula(d);
}

uint16_t bpm_processa(uint32_t amostra)
{
  int32_t v = (int32_t)amostra;

  /* 1. tira a parte constante e a deriva lenta (duas passa-altas) e inverte: batimento vira pico */
  if (s.n == 0) { s.dc1s = v << DC_SHIFT; s.dc2s = 0; }
  s.dc1s += v - (s.dc1s >> DC_SHIFT);
  int32_t ac = (s.dc1s >> DC_SHIFT) - v;
  s.dc2s += ac - (s.dc2s >> DC_SHIFT);
  ac -= s.dc2s >> DC_SHIFT;

  /* 2. passa-baixas: media movel de MA_N amostras (mantida como soma) */
  s.soma += ac - s.ma[s.im];
  s.ma[s.im] = ac;
  s.im = (uint8_t)((s.im + 1) % MA_N);
  int32_t y0 = s.soma;

  /* 3. cada detector: envoltoria, limiar adaptativo (5/8 da envoltoria, no minimo MIN_PICO) e maximo local */
  for (int k = 0; k < 2; k++)
  {
    Det *d = &s.d[k];
    int32_t sg = k ? -1 : 1, z0 = sg * y0, z1 = sg * s.y1, z2 = sg * s.y2;

    if (z0 > d->env) d->env = z0; else d->env -= d->env >> ENV_SHIFT;

    if (d->tem_pico && s.n - d->ultimo > PERDA_AMOSTRAS)
    {
      d->bpm = 0; d->n_iv = 0; d->i_iv = 0; d->tem_pico = 0;
    }

    if (s.n >= 2 && z1 > z2 && z1 >= z0)            /* maximo local em n-1 */
    {
      int32_t lim = d->env * 5 / 8;
      if (lim < MIN_PICO) lim = MIN_PICO;
      if (z1 > lim) { pico(d, s.n - 1); bpm_diag.picos[k]++; }
    }

    bpm_diag.env[k] = d->env;                       /* diagnostico */
    bpm_diag.n_iv[k] = d->n_iv;
    for (uint8_t j = 0; j < N_IV; j++) bpm_diag.iv[k][j] = d->iv[j];
  }

  if (y0 > dg_max) dg_max = y0;                     /* diagnostico: amplitude do filtrado por janela de 256 */
  if (y0 < dg_min) dg_min = y0;
  if ((s.n & 0xFFU) == 0xFFU) { bpm_diag.y_max = dg_max; bpm_diag.y_min = dg_min; dg_max = dg_min = 0; }

  s.y2 = s.y1; s.y1 = y0; s.n++;
  return s.d[0].bpm ? s.d[0].bpm : s.d[1].bpm;
}
