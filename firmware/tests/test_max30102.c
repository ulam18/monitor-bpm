/* Testes do driver do MAX30102 no PC: I2C e tempo substituidos por um sensor simulado.
 * Suposicoes do modelo (conferir no datasheet/hardware): FIFO de 32 amostras sem rollover;
 * ponteiros iguais com a FIFO cheia; A_FULL dispara com (32 - A_FULL) amostras;
 * OVF satura em 15 e zera no primeiro pop; ler INT_STATUS_1 limpa o registrador. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include "i2c.h"
#include "systick.h"
#include "max30102.h"

/* ---- tempo falso: cada consulta avanca 1 ms ---- */
static uint32_t t_ms;
uint32_t systick_ms(void)     { return t_ms++; }
void     systick_init(void)   { }
void     delay_ms(uint32_t n) { t_ms += n; }

/* ---- sensor simulado ---- */
static struct {
  uint8_t reg[256], fifo[32][3], wr, rd, ovf, st1, part_id;
  int count, nack, reset_travado, fifo_falha, modo_ignora, nw, nr;
  struct { uint8_t reg, val; } wlog[64];
  uint8_t rlog[64];
} s;

static void regs_padrao(void) { memset(s.reg, 0, sizeof s.reg); s.wr = s.rd = s.ovf = 0; s.count = 0; s.st1 = 0x01; }
static void sensor_novo(void) { memset(&s, 0, sizeof s); s.part_id = 0x15; regs_padrao(); t_ms = 0; }

static void push(uint32_t v)
{
  if (s.count == 32) { if (s.ovf < 15) s.ovf++; return; }
  s.fifo[s.wr][0] = (uint8_t)(v >> 16); s.fifo[s.wr][1] = (uint8_t)(v >> 8); s.fifo[s.wr][2] = (uint8_t)v;
  s.wr = (s.wr + 1) & 31; s.count++;
  if ((s.reg[0x02] & 0x80) && s.count >= 32 - (s.reg[0x08] & 0x0F)) s.st1 |= 0x80;
}

int i2c_write(uint8_t a7, uint8_t reg, const uint8_t *b, uint8_t n)
{
  if (s.nack || a7 != 0x57) return I2C_ERR_NACK;
  for (uint8_t i = 0; i < n; i++)
  {
    uint8_t r = (uint8_t)(reg + i);
    if (s.nw < 64) { s.wlog[s.nw].reg = r; s.wlog[s.nw].val = b[i]; s.nw++; }
    if (r == 0x09 && (b[i] & 0x40)) { regs_padrao(); s.reg[0x09] = s.reset_travado ? 0x40 : 0; }
    else if (r == 0x04) { s.wr = b[i] & 31; s.count = (s.wr - s.rd) & 31; }
    else if (r == 0x05) s.ovf = b[i] & 15;
    else if (r == 0x06) { s.rd = b[i] & 31; s.count = (s.wr - s.rd) & 31; }
    else if (r == 0x09 && s.modo_ignora) s.reg[r] = 0;      /* sensor aceita a escrita mas nao entra no modo */
    else s.reg[r] = b[i];
  }
  return I2C_OK;
}

int i2c_read(uint8_t a7, uint8_t reg, uint8_t *b, uint8_t n)
{
  if (s.nr < 64) s.rlog[s.nr++] = reg;
  if (s.nack || a7 != 0x57) return I2C_ERR_NACK;
  if (n == 0) return I2C_ERR_ARG;
  if (reg == 0x07)                                    /* FIFO_DATA: nao autoincrementa, cada amostra sai em 3 bytes */
  {
    if (s.fifo_falha) return I2C_ERR_TIMEOUT;
    for (uint8_t i = 0; i < n; i++)
    {
      if (s.count == 0) { b[i] = 0; continue; }
      b[i] = s.fifo[s.rd][i % 3];
      if (i % 3 == 2) { s.rd = (s.rd + 1) & 31; s.count--; s.ovf = 0; }
    }
    return I2C_OK;
  }
  for (uint8_t i = 0; i < n; i++)
  {
    uint8_t r = (uint8_t)(reg + i);
    switch (r)
    {
      case 0x00: b[i] = s.st1; s.st1 = 0; break;
      case 0x04: b[i] = s.wr; break;
      case 0x05: b[i] = s.ovf; break;
      case 0x06: b[i] = s.rd; break;
      case 0xFF: b[i] = s.part_id; break;
      default:   b[i] = s.reg[r];
    }
  }
  return I2C_OK;
}

/* ---- testes ---- */
static int falhas, total;
#define CHECK(c) do { total++; if (!(c)) { falhas++; printf("    falhou, linha %d: %s\n", __LINE__, #c); } } while (0)

static uint32_t out[32];
static void init_ok(void) { sensor_novo(); CHECK(max30102_init() == 0); s.nr = 0; }

static void t_id_errado(void) { sensor_novo(); s.part_id = 0x16; CHECK(max30102_init() == MAX30102_ERR_ID); CHECK(s.nw == 0); }
static void t_nack(void)      { sensor_novo(); s.nack = 1; CHECK(max30102_init() == I2C_ERR_NACK); }
static void t_reset_travado(void) { sensor_novo(); s.reset_travado = 1; CHECK(max30102_init() == I2C_ERR_TIMEOUT); }

static void t_config(void)
{
  sensor_novo();
  CHECK(max30102_init() == 0);
  CHECK(s.wlog[0].reg == 0x09 && s.wlog[0].val == 0x40);                       /* reset primeiro */
  CHECK(s.wlog[s.nw - 1].reg == 0x09 && s.wlog[s.nw - 1].val == 0x02);         /* modo HR por ultimo */
  CHECK(s.reg[0x08] == 0x0F && s.reg[0x0A] == 0x26 && s.reg[0x0C] == 0x3E);
  CHECK(s.reg[0x0D] == 0 && s.reg[0x02] == 0x80 && s.reg[0x09] == 0x02);
  CHECK(s.st1 == 0 && s.wr == 0 && s.rd == 0 && s.ovf == 0);
}

static void t_vazio(void)
{
  init_ok();
  CHECK(max30102_read(out, 32) == 0);
  CHECK(s.rlog[0] == 0x00 && s.rlog[1] == 0x04);                               /* status antes dos ponteiros */
}

static void t_valores(void)
{
  static const uint32_t in[] = {1, 0x1ABCD, 0x3FFFF, 0xFFFFFF, 0x20000};
  static const uint32_t ex[] = {1, 0x1ABCD, 0x3FFFF, 0x3FFFF, 0x20000};      /* mascara de 18 bits */
  init_ok();
  for (int i = 0; i < 5; i++) push(in[i]);
  CHECK(max30102_read(out, 32) == 5);
  for (int i = 0; i < 5; i++) CHECK(out[i] == ex[i]);
}

static void t_volta_ponteiros(void)
{
  init_ok();
  for (uint32_t b = 1; b <= 2; b++)                                            /* 2o bloco cruza o fim da FIFO */
  {
    for (uint32_t i = 0; i < 20; i++) push(b * 1000 + i);
    CHECK(max30102_read(out, 32) == 20);
    for (uint32_t i = 0; i < 20; i++) CHECK(out[i] == b * 1000 + i);
  }
}

static void t_limite_max(void)
{
  init_ok();
  for (uint32_t i = 0; i < 20; i++) push(100 + i);
  CHECK(max30102_read(out, 8) == 8);
  for (uint32_t i = 0; i < 8; i++) CHECK(out[i] == 100 + i);
  CHECK(max30102_read(out, 32) == 12);
  for (uint32_t i = 0; i < 12; i++) CHECK(out[i] == 108 + i);
}

static void t_fifo_cheia(void)
{
  init_ok();
  for (uint32_t i = 0; i < 32; i++) push(500 + i);
  CHECK(s.wr == s.rd && s.ovf == 0);                                           /* cheia e sem perdas: ponteiros iguais */
  CHECK(max30102_read(out, 32) == 32);
  for (uint32_t i = 0; i < 32; i++) CHECK(out[i] == 500 + i);
}

static void t_overflow(void)
{
  init_ok();
  for (uint32_t i = 0; i < 50; i++) push(3000 + i);
  CHECK(s.ovf == 15);
  CHECK(max30102_read(out, 32) == 32);
  for (uint32_t i = 0; i < 32; i++) CHECK(out[i] == 3000 + i);
  CHECK(s.ovf == 0 && max30102_read(out, 32) == 0);                            /* esvaziou: nao pode ler lixo */
}

static void t_erros(void)
{
  init_ok(); push(1);
  s.fifo_falha = 1; CHECK(max30102_read(out, 32) == I2C_ERR_TIMEOUT);
  s.fifo_falha = 0; s.nack = 1; CHECK(max30102_read(out, 32) == I2C_ERR_NACK);
}

static void t_ppg_sintetico(void)                                              /* 10 s, 72 BPM, ruido, blocos de 17 */
{
  enum { N = 1000 };
  static uint32_t in[N], got[N];
  uint32_t seed = 1; int n = 0;
  for (int i = 0; i < N; i++)
  {
    seed = seed * 1103515245u + 12345u;
    double ruido = (double)((seed >> 16) % 1001) - 500.0;
    in[i] = (uint32_t)(60000.0 + 20000.0 * sin(2 * 3.14159265358979 * 1.2 * i / 100.0) + ruido);
  }
  init_ok();
  for (int i = 0; i < N; i += 17)
  {
    int blk = (N - i < 17) ? N - i : 17;
    for (int k = 0; k < blk; k++) push(in[i + k]);
    int r = max30102_read(out, 32);
    CHECK(r == blk);
    for (int k = 0; k < r && n < N; k++) got[n++] = out[k];
  }
  CHECK(n == N && memcmp(in, got, sizeof in) == 0);                            /* sem perda, duplicata ou troca de ordem */
}

/* ---- recuperacao: o sintoma "verde pisca, OLED em Modo de Espera" ---- */

static void t_modo_nao_pegou(void)                                             /* init nao pode dar sucesso com o sensor parado */
{
  sensor_novo(); s.modo_ignora = 1;
  CHECK(max30102_init() == MAX30102_ERR_ID);
  s.modo_ignora = 0;
  CHECK(max30102_init() == 0 && s.reg[0x09] == 0x02);                          /* e funciona quando o modo pega */
}

static void t_modo_confere_apos_escrita(void)                                  /* a releitura vem depois da escrita do modo */
{
  init_ok();
  sensor_novo(); s.nr = 0;
  CHECK(max30102_init() == 0);
  CHECK(s.rlog[s.nr - 1] == 0x09);
}

static void t_sensor_reinicia_e_volta(void)                                    /* queda de tensao: registradores voltam ao padrao */
{
  init_ok();
  for (uint32_t i = 0; i < 20; i++) push(100 + i);
  CHECK(max30102_read(out, 32) == 20);

  regs_padrao();                                                               /* sensor reiniciou sozinho: modo 0, FIFO parada */
  CHECK(max30102_read(out, 32) == 0);                                          /* leitura "ok" com n = 0: o verde antigo piscava aqui */
  CHECK(max30102_read(out, 32) == 0);
  CHECK(s.reg[0x09] != 0x02);                                                  /* e o sensor nao esta amostrando */

  CHECK(max30102_init() == 0);                                                 /* a re-init do main.c */
  for (uint32_t i = 0; i < 17; i++) push(900 + i);
  CHECK(s.st1 & 0x80);                                                         /* INT volta a disparar */
  CHECK(max30102_read(out, 32) == 17);
  for (uint32_t i = 0; i < 17; i++) CHECK(out[i] == 900 + i);
}

static void t_reinit_repetida(void)                                            /* varias re-inits seguidas nao corrompem a config */
{
  init_ok();
  for (int k = 0; k < 5; k++)
  {
    CHECK(max30102_init() == 0);
    CHECK(s.reg[0x08] == 0x0F && s.reg[0x0A] == 0x26 && s.reg[0x0C] == 0x3E && s.reg[0x09] == 0x02);
    CHECK(max30102_read(out, 32) == 0);
  }
  for (uint32_t i = 0; i < 5; i++) push(7 + i);
  CHECK(max30102_read(out, 32) == 5 && out[0] == 7 && out[4] == 11);
}

int main(void)
{
  static const struct { const char *nome; void (*f)(void); } t[] = {
    {"id errado", t_id_errado}, {"nack", t_nack}, {"reset travado", t_reset_travado}, {"configuracao", t_config},
    {"fifo vazia", t_vazio}, {"valores e mascara", t_valores}, {"volta dos ponteiros", t_volta_ponteiros},
    {"limite max", t_limite_max}, {"fifo cheia", t_fifo_cheia}, {"overflow", t_overflow}, {"erros i2c", t_erros},
    {"ppg sintetico", t_ppg_sintetico},
    {"modo nao pegou", t_modo_nao_pegou}, {"modo conferido no fim", t_modo_confere_apos_escrita},
    {"sensor reinicia e volta", t_sensor_reinicia_e_volta}, {"re-init repetida", t_reinit_repetida},
  };
  for (unsigned i = 0; i < sizeof t / sizeof t[0]; i++)
  {
    int antes = falhas; t[i].f();
    printf("%s %s\n", falhas == antes ? "ok   " : "FALHA", t[i].nome);
  }
  printf("%d verificacoes, %d falhas\n", total, falhas);
  return falhas != 0;
}
