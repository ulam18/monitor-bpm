#include "spi.h"
#include "stm32f411xe.h"

/* ----------------------------------------------------------------------------
 *  DIVISOR DO CLOCK DO SPI  (AJUSTE CONFORME O CLOCK DO SEU PROJETO)
 *
 *  Frequencia do SPI2 = (clock do APB1) / divisor
 *      SPI2_BR = 0 -> /2     1 -> /4     2 -> /8      3 -> /16
 *                4 -> /32    5 -> /64    6 -> /128    7 -> /256
 *
 *  Exemplos:
 *    APB1 = 16 MHz (HSI sem PLL)  -> SPI2_BR = 1  -> 4 MHz   (o valor pedido)
 *    APB1 = 50 MHz (100 MHz de CPU)-> SPI2_BR = 3  -> 3,1 MHz
 *    APB1 = 42 MHz (84 MHz de CPU) -> SPI2_BR = 3  -> 2,6 MHz
 *  O SSD1306 aceita ate ~10 MHz, entao qualquer um desses funciona.
 * -------------------------------------------------------------------------- */
#define SPI2_BR  1U

void spi2_init(void)
{
    /* Clock da porta B e do SPI2 */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;
    (void)RCC->APB1ENR;                          /* atraso para o clock subir */

    /* PB13 (SCK) e PB15 (MOSI) em funcao alternativa (MODER = 10) */
    GPIOB->MODER &= ~((3U << (13 * 2)) | (3U << (15 * 2)));
    GPIOB->MODER |=  ((2U << (13 * 2)) | (2U << (15 * 2)));

    /* Velocidade "fast" nas bordas */
    GPIOB->OSPEEDR |= (2U << (13 * 2)) | (2U << (15 * 2));

    /* AF5 = SPI2 (pinos 8..15 ficam em AFR[1], 4 bits por pino) */
    GPIOB->AFR[1] &= ~((0xFU << ((13 - 8) * 4)) | (0xFU << ((15 - 8) * 4)));
    GPIOB->AFR[1] |=  ((5U   << ((13 - 8) * 4)) | (5U   << ((15 - 8) * 4)));

    /* Mestre, NSS por software, modo 0 (CPOL=0, CPHA=0), divisor SPI2_BR */
    SPI2->CR1 = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI | (SPI2_BR << 3);
    SPI2->CR1 |= SPI_CR1_SPE;                    /* liga o SPI (sempre por ultimo) */
}

void spi2_enviar(const uint8_t *dados, uint16_t n)
{
    while (n--) {
        while (!(SPI2->SR & SPI_SR_TXE)) { }          /* buffer de envio livre? */
        *(volatile uint8_t *)&SPI2->DR = *dados++;    /* 1 byte -> MOSI         */
    }
    while (!(SPI2->SR & SPI_SR_TXE)) { }
    while (SPI2->SR & SPI_SR_BSY)    { }              /* ultimo bit saiu        */

    (void)SPI2->DR;                                   /* limpa flag de overrun  */
    (void)SPI2->SR;
}