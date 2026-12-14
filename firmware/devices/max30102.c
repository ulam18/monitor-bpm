#include "max30102.h"
#include "i2c.h"
#include "systick.h"

#define ADDR 0x57U
#define PART_ID_VAL 0x15U

#define REG_INT_STATUS1 0x00U
#define REG_INT_STATUS2 0x01U
#define REG_INT_ENABLE1 0x02U
#define REG_FIFO_WR_PTR 0x04U
#define REG_FIFO_OVF    0x05U
#define REG_FIFO_RD_PTR 0x06U
#define REG_FIFO_DATA   0x07U
#define REG_FIFO_CONFIG 0x08U
#define REG_MODE_CONFIG 0x09U
#define REG_SPO2_CONFIG 0x0AU
#define REG_LED1_PA     0x0CU
#define REG_LED2_PA     0x0DU
#define REG_PART_ID     0xFFU

#define MODE_RESET      0x40U

/* Configuracao (ajustar com o hardware) */
#define CFG_FIFO    0x0FU   /* sem media, rollover desligado, A_FULL = 15 (conferir no datasheet) */
#define CFG_SPO2    0x26U   /* ADC 4096 nA | 100 amostras/s | pulso 215 us (17 bits) */
#define CFG_LED1    0x3EU   /* LED vermelho, ~12,4 mA (0,2 mA por passo); 25 mA saturava o ADC, 6 mA deixava o pulso fraco demais */
#define CFG_INT1    0x80U   /* so FIFO quase cheia */
#define CFG_MODE_HR 0x02U   /* modo HR: so LED vermelho */

static int wr(uint8_t reg, uint8_t v) { return i2c_write(ADDR, reg, &v, 1); }

int max30102_init(void)
{
  static const uint8_t cfg[][2] = {
    {REG_FIFO_WR_PTR, 0}, {REG_FIFO_OVF, 0}, {REG_FIFO_RD_PTR, 0},
    {REG_FIFO_CONFIG, CFG_FIFO}, {REG_SPO2_CONFIG, CFG_SPO2},
    {REG_LED1_PA, CFG_LED1}, {REG_LED2_PA, 0}, {REG_INT_ENABLE1, CFG_INT1},
  };
  uint8_t v = 0;
  int s;

  if ((s = i2c_read(ADDR, REG_PART_ID, &v, 1))) return s;
  if (v != PART_ID_VAL) return MAX30102_ERR_ID;

  if ((s = wr(REG_MODE_CONFIG, MODE_RESET))) return s;
  for (uint32_t t0 = systick_ms();;)                         /* RESET volta a 0 sozinho */
  {
    if ((s = i2c_read(ADDR, REG_MODE_CONFIG, &v, 1))) return s;
    if (!(v & MODE_RESET)) break;
    if (systick_expired(t0, 10)) return I2C_ERR_TIMEOUT;
  }

  for (uint8_t i = 0; i < sizeof cfg / sizeof cfg[0]; i++)
    if ((s = wr(cfg[i][0], cfg[i][1]))) return s;

  if ((s = i2c_read(ADDR, REG_INT_STATUS1, &v, 1))) return s;   /* limpa PWR_RDY e solta INT */
  if ((s = i2c_read(ADDR, REG_INT_STATUS2, &v, 1))) return s;
  if ((s = wr(REG_MODE_CONFIG, CFG_MODE_HR))) return s;          /* comeca a amostrar */
  if ((s = i2c_read(ADDR, REG_MODE_CONFIG, &v, 1))) return s;    /* confere que o modo pegou (sensor nao reiniciou) */
  return (v & 0x07U) == CFG_MODE_HR ? 0 : MAX30102_ERR_ID;
}

volatile Max30102Diag max30102_diag;

int max30102_read(uint32_t *out, uint8_t max)
{
  uint8_t st, p[3], raw[32 * 3];
  int s;

  if ((s = i2c_read(ADDR, REG_INT_STATUS1, &st, 1))) { max30102_diag.erros_i2c++; return s; }   /* limpa A_FULL, INT sobe */
  if ((s = i2c_read(ADDR, REG_FIFO_WR_PTR, p, 3)))   { max30102_diag.erros_i2c++; return s; }   /* WR_PTR, OVF_COUNTER, RD_PTR */

  max30102_diag.int_status = st; max30102_diag.wr = p[0]; max30102_diag.ovf = p[1]; max30102_diag.rd = p[2];
  max30102_diag.leituras++;
  if (p[1]) max30102_diag.com_overflow++;

  uint8_t n = (uint8_t)((p[0] - p[2]) & 0x1FU);
  if (n == 0 && (p[1] || (st & 0x80U))) n = 32;                    /* FIFO cheia: ponteiros iguais, mas OVF ou A_FULL acusam */
  if (n == 32) max30102_diag.cheias++;
  if (n > max) n = max;
  max30102_diag.n_ultimo = n;
  if (n == 0) { max30102_diag.vazias++; return 0; }

  if ((s = i2c_read(ADDR, REG_FIFO_DATA, raw, (uint8_t)(n * 3)))) { max30102_diag.erros_i2c++; return s; }
  for (uint8_t i = 0; i < n; i++)
    out[i] = (((uint32_t)raw[3 * i] << 16) | ((uint32_t)raw[3 * i + 1] << 8) | raw[3 * i + 2]) & 0x3FFFFU;
  max30102_diag.amostras += n;
  return n;
}
