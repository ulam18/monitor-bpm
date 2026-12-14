#include "i2c.h"
#include "gpio.h"
#include "systick.h"

#define TIMEOUT_MS 5U

static void atraso_us(void) { for (volatile uint32_t i = 0; i < 20; i++); }   /* ~10 us (aprox.), so p/ recuperacao */

void i2c_init(void)
{
  gpio_af(GPIOB, 8, 4, 1);                          /* SCL, AF4, open-drain */
  gpio_af(GPIOB, 9, 4, 1);                          /* SDA */
  RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;
  (void)RCC->APB1ENR;
  I2C1->CR1   = I2C_CR1_SWRST;                      /* solta BUSY preso */
  I2C1->CR1   = 0;
  I2C1->CR2   = 16;                                 /* PCLK1 = 16 MHz */
  I2C1->CCR   = 80;                                 /* modo padrao: 16 MHz / (2 x 80) = 100 kHz (mais tolerante a fio longo e pull-up fraco) */
  I2C1->TRISE = 17;                                 /* 1000 ns / 62,5 ns + 1 */
  I2C1->CR1   = I2C_CR1_PE | I2C_CR1_ACK;
}

void i2c_recover(void)
{
  I2C1->CR1 &= ~I2C_CR1_PE;
  gpio_set(GPIOB, 8); gpio_set(GPIOB, 9);
  gpio_out_od(GPIOB, 8);                            /* SCL como GPIO */
  gpio_in(GPIOB, 9, GPIO_NOPULL);                   /* SDA so leitura */
  for (uint8_t i = 0; i < 9 && !gpio_read(GPIOB, 9); i++)   /* ate 9 pulsos ate o escravo soltar SDA */
  {
    gpio_clear(GPIOB, 8); atraso_us();
    gpio_set(GPIOB, 8);   atraso_us();
  }
  gpio_clear(GPIOB, 8); atraso_us();                /* STOP: SDA sobe com SCL alto */
  gpio_out_od(GPIOB, 9); gpio_clear(GPIOB, 9); atraso_us();
  gpio_set(GPIOB, 8); atraso_us();
  gpio_set(GPIOB, 9); atraso_us();
  i2c_init();
}

static void limpa_addr(void) { (void)I2C1->SR1; (void)I2C1->SR2; }

/* espera flag(s) de SR1; trata NACK, erro de barramento e timeout */
static int espera(uint32_t mask)
{
  uint32_t t0 = systick_ms();
  for (;;)
  {
    uint32_t s = I2C1->SR1;
    if (s & mask) return I2C_OK;
    if (s & I2C_SR1_AF)                   { I2C1->SR1 &= ~I2C_SR1_AF; return I2C_ERR_NACK; }
    if (s & (I2C_SR1_BERR | I2C_SR1_ARLO)) { I2C1->SR1 &= ~(I2C_SR1_BERR | I2C_SR1_ARLO); return I2C_ERR_BUS; }
    if (systick_expired(t0, TIMEOUT_MS))  return I2C_ERR_TIMEOUT;
  }
}

static int abortar(int s)
{
  I2C1->CR1 |= I2C_CR1_STOP;
  if (s == I2C_ERR_TIMEOUT || s == I2C_ERR_BUS) i2c_recover();
  else I2C1->CR1 = (I2C1->CR1 & ~I2C_CR1_POS) | I2C_CR1_ACK;
  return s;
}

static int fim(void)                                /* espera o STOP sair e restaura ACK/POS */
{
  uint32_t t0 = systick_ms();
  while (I2C1->CR1 & I2C_CR1_STOP)
    if (systick_expired(t0, TIMEOUT_MS)) return abortar(I2C_ERR_TIMEOUT);
  I2C1->CR1 = (I2C1->CR1 & ~I2C_CR1_POS) | I2C_CR1_ACK;
  return I2C_OK;
}

static int livre(void)
{
  uint32_t t0 = systick_ms();
  while (I2C1->SR2 & I2C_SR2_BUSY)
    if (systick_expired(t0, TIMEOUT_MS))
    {
      i2c_recover();
      return (I2C1->SR2 & I2C_SR2_BUSY) ? I2C_ERR_BUS : I2C_OK;
    }
  return I2C_OK;
}

static int endereco(uint8_t a)                      /* START (ou START repetido) + byte de endereco */
{
  int s;
  I2C1->CR1 |= I2C_CR1_START;
  if ((s = espera(I2C_SR1_SB))) return s;
  I2C1->DR = a;
  return I2C_OK;
}

static int inicio_escrita(uint8_t a7, uint8_t reg)  /* START + end(W) + registrador */
{
  int s;
  if ((s = livre()) || (s = endereco(a7 << 1)) || (s = espera(I2C_SR1_ADDR))) return s;
  limpa_addr();
  if ((s = espera(I2C_SR1_TXE))) return s;
  I2C1->DR = reg;
  return I2C_OK;
}

int i2c_write(uint8_t a7, uint8_t reg, const uint8_t *b, uint8_t n)
{
  int s = inicio_escrita(a7, reg);
  for (uint8_t i = 0; !s && i < n; i++)
    if (!(s = espera(I2C_SR1_TXE))) I2C1->DR = b[i];
  if (!s) s = espera(I2C_SR1_BTF);
  if (s) return abortar(s);
  I2C1->CR1 |= I2C_CR1_STOP;
  return fim();
}

/* Leitura: sequencia dos ultimos bytes conforme RM0383 (master receiver), casos N=1, N=2 e N>=3 */
int i2c_read(uint8_t a7, uint8_t reg, uint8_t *b, uint8_t n)
{
  int s;
  if (n == 0) return I2C_ERR_ARG;
  if ((s = inicio_escrita(a7, reg)) || (s = espera(I2C_SR1_BTF))) return abortar(s);
  if ((s = endereco((a7 << 1) | 1U))) return abortar(s);        /* START repetido, end(R) */
  if (n == 2) I2C1->CR1 |= I2C_CR1_POS | I2C_CR1_ACK;
  if ((s = espera(I2C_SR1_ADDR))) return abortar(s);

  if (n == 1)
  {
    __disable_irq();
    I2C1->CR1 &= ~I2C_CR1_ACK;
    limpa_addr();
    I2C1->CR1 |= I2C_CR1_STOP;
    __enable_irq();
    if ((s = espera(I2C_SR1_RXNE))) return abortar(s);
    b[0] = (uint8_t)I2C1->DR;
  }
  else if (n == 2)
  {
    __disable_irq();
    limpa_addr();
    I2C1->CR1 &= ~I2C_CR1_ACK;
    __enable_irq();
    if ((s = espera(I2C_SR1_BTF))) return abortar(s);
    __disable_irq();
    I2C1->CR1 |= I2C_CR1_STOP;
    b[0] = (uint8_t)I2C1->DR;
    __enable_irq();
    if ((s = espera(I2C_SR1_RXNE))) return abortar(s);
    b[1] = (uint8_t)I2C1->DR;
  }
  else
  {
    limpa_addr();
    for (uint8_t i = 0; i + 3 < n; i++)                         /* bytes 1 a N-3 */
    {
      if ((s = espera(I2C_SR1_RXNE))) return abortar(s);
      b[i] = (uint8_t)I2C1->DR;
    }
    if ((s = espera(I2C_SR1_BTF))) return abortar(s);           /* N-2 no DR, N-1 no registrador de deslocamento */
    __disable_irq();
    I2C1->CR1 &= ~I2C_CR1_ACK;
    b[n - 3] = (uint8_t)I2C1->DR;
    I2C1->CR1 |= I2C_CR1_STOP;
    __enable_irq();
    if ((s = espera(I2C_SR1_RXNE))) return abortar(s);
    b[n - 2] = (uint8_t)I2C1->DR;
    if ((s = espera(I2C_SR1_RXNE))) return abortar(s);
    b[n - 1] = (uint8_t)I2C1->DR;
  }
  return fim();
}
