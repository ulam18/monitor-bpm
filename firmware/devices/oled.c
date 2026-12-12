#include "oled.h"
#include "spi.h"
#include "systick.h"          /* AJUSTE: o seu systick.h */
#include "stm32f411xe.h"

/* ----------------------------------------------------------------------------
 *  AJUSTE AQUI: nome da sua funcao que devolve os milissegundos do systick.c
 * -------------------------------------------------------------------------- */
#define MILLIS()   systick_ms()

static void atraso_ms(uint32_t t)
{
    uint32_t inicio = MILLIS();
    while ((MILLIS() - inicio) < t) { }
}

/* ----------------------------------------------------------------------------
 *  PINOS (BSRR: bits 0..15 poem em ALTO, bits 16..31 poem em BAIXO)
 * -------------------------------------------------------------------------- */
#define CS_BAIXO()     (GPIOB->BSRR = (1U << (12 + 16)))
#define CS_ALTO()      (GPIOB->BSRR = (1U << 12))
#define DC_COMANDO()   (GPIOB->BSRR = (1U << (14 + 16)))
#define DC_DADO()      (GPIOB->BSRR = (1U << 14))
#define RES_BAIXO()    (GPIOA->BSRR = (1U << (4 + 16)))
#define RES_ALTO()     (GPIOA->BSRR = (1U << 4))

/* Framebuffer: 128 colunas x 8 paginas. fb[pagina*128 + x], bit (y % 8). */
static uint8_t fb[1024];

/* Envia bytes com o CS em baixo durante toda a transferencia */
static void enviar(const uint8_t *dados, uint16_t n)
{
    CS_BAIXO();
    spi2_enviar(dados, n);
    CS_ALTO();
}

static void comandos(const uint8_t *cmd, uint16_t n)
{
    DC_COMANDO();
    enviar(cmd, n);
}

void oled_init(void)
{
    /* Pinos de controle: CS (PB12), DC (PB14), RES (PA4) como saida */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN;
    (void)RCC->AHB1ENR;

    GPIOB->BSRR = (1U << 12);                    /* CS  inicia em alto */
    GPIOA->BSRR = (1U << 4);                     /* RES inicia em alto */

    GPIOB->MODER &= ~((3U << (12 * 2)) | (3U << (14 * 2)));
    GPIOB->MODER |=  ((1U << (12 * 2)) | (1U << (14 * 2)));
    GPIOB->OSPEEDR |= (2U << (12 * 2)) | (2U << (14 * 2));

    GPIOA->MODER &= ~(3U << (4 * 2));
    GPIOA->MODER |=  (1U << (4 * 2));

    /* Reset por hardware */
    RES_BAIXO();  atraso_ms(10);
    RES_ALTO();   atraso_ms(10);

    static const uint8_t init[] = {
        0xAE,             /* display OFF enquanto configura          */
        0xD5, 0x80,       /* clock do oscilador                      */
        0xA8, 0x3F,       /* multiplex: 64 linhas                    */
        0xD3, 0x00,       /* deslocamento vertical = 0               */
        0x40,             /* primeira linha da RAM                   */
        0x8D, 0x14,       /* liga a charge pump                      */
        0x20, 0x00,       /* enderecamento horizontal                */
        0xA1,             /* espelha colunas                         */
        0xC8,             /* espelha linhas                          */
        0xDA, 0x12,       /* pinos COM do painel 128x64              */
        0x81, 0xCF,       /* contraste                               */
        0xD9, 0xF1,       /* pre-carga                               */
        0xDB, 0x40,       /* VCOMH                                   */
        0xA4,             /* mostra a RAM                            */
        0xA6,             /* cores normais                           */
        0xAF              /* display ON                              */
    };
    comandos(init, sizeof init);
}

void oled_limpa(void)
{
    /* Laco no lugar de memset(): o projeto liga com -nostdlib (sem libc), e memset
     * daria "undefined reference" no link. */
    for (unsigned i = 0; i < sizeof fb; i++) fb[i] = 0;
}

void oled_atualiza(void)
{
    static const uint8_t janela[] = { 0x21, 0, 127,    /* colunas 0..127 */
                                      0x22, 0, 7 };    /* paginas 0..7   */
    comandos(janela, sizeof janela);
    DC_DADO();
    enviar(fb, sizeof fb);
}

/* ------------------------- Graficos basicos ------------------------- */
void oled_pixel(int x, int y)
{
    if (x < 0 || x >= 128 || y < 0 || y >= 64) return;
    fb[(y >> 3) * 128 + x] |= (uint8_t)(1U << (y & 7));
}

void oled_retangulo_cheio(int x, int y, int largura, int altura)
{
    for (int j = 0; j < altura; j++)
        for (int i = 0; i < largura; i++)
            oled_pixel(x + i, y + j);
}

void oled_retangulo_vazio(int x, int y, int largura, int altura)
{
    for (int i = 0; i < largura; i++) {
        oled_pixel(x + i, y);
        oled_pixel(x + i, y + altura - 1);
    }
    for (int j = 0; j < altura; j++) {
        oled_pixel(x, y + j);
        oled_pixel(x + largura - 1, y + j);
    }
}

/* ------------------------- Texto (fonte 5x7) ------------------------- */
typedef struct {
    char    c;
    uint8_t col[5];       /* 5 colunas; bit 0 = linha de cima */
} Glifo;

/* So os caracteres usados. Para novos caracteres, acrescente linhas aqui. */
static const Glifo fonte[] = {
    {' ', {0x00,0x00,0x00,0x00,0x00}},
    {'.', {0x00,0x60,0x60,0x00,0x00}},
    {'-', {0x08,0x08,0x08,0x08,0x08}},
    {'0', {0x3E,0x51,0x49,0x45,0x3E}},
    {'1', {0x00,0x42,0x7F,0x40,0x00}},
    {'2', {0x42,0x61,0x51,0x49,0x46}},
    {'3', {0x21,0x41,0x45,0x4B,0x31}},
    {'4', {0x18,0x14,0x12,0x7F,0x10}},
    {'5', {0x27,0x45,0x45,0x45,0x39}},
    {'6', {0x3C,0x4A,0x49,0x49,0x30}},
    {'7', {0x01,0x71,0x09,0x05,0x03}},
    {'8', {0x36,0x49,0x49,0x49,0x36}},
    {'9', {0x06,0x49,0x49,0x29,0x1E}},
    {'B', {0x7F,0x49,0x49,0x49,0x36}},
    {'E', {0x7F,0x49,0x49,0x49,0x41}},
    {'M', {0x7F,0x02,0x0C,0x02,0x7F}},
    {'P', {0x7F,0x09,0x09,0x09,0x06}},
    {'S', {0x46,0x49,0x49,0x49,0x31}},
    {'a', {0x20,0x54,0x54,0x54,0x78}},
    {'d', {0x38,0x44,0x44,0x48,0x7F}},
    {'e', {0x38,0x54,0x54,0x54,0x18}},
    {'i', {0x00,0x44,0x7D,0x40,0x00}},
    {'l', {0x00,0x41,0x7F,0x40,0x00}},
    {'m', {0x7C,0x04,0x18,0x04,0x78}},
    {'n', {0x7C,0x08,0x04,0x04,0x78}},
    {'o', {0x38,0x44,0x44,0x44,0x38}},
    {'p', {0x7C,0x14,0x14,0x14,0x08}},
    {'r', {0x7C,0x08,0x04,0x04,0x08}},
    {'s', {0x48,0x54,0x54,0x54,0x20}},
    {'A', {0x7E,0x11,0x11,0x11,0x7E}},
    {'F', {0x7F,0x09,0x09,0x09,0x01}},
    {'I', {0x00,0x41,0x7F,0x41,0x00}},
    {'L', {0x7F,0x40,0x40,0x40,0x40}},
    {'N', {0x7F,0x04,0x08,0x10,0x7F}},
    {'X', {0x63,0x14,0x08,0x14,0x63}},
    {'t', {0x04,0x3F,0x44,0x40,0x20}},
    {'x', {0x44,0x28,0x10,0x28,0x44}},
};

static void desenha_char(int x, int y, char c, int escala)
{
    for (unsigned i = 0; i < sizeof fonte / sizeof fonte[0]; i++) {
        if (fonte[i].c != c) continue;
        for (int col = 0; col < 5; col++)
            for (int lin = 0; lin < 7; lin++)
                if (fonte[i].col[col] & (1U << lin))
                    oled_retangulo_cheio(x + col * escala, y + lin * escala,
                                         escala, escala);
        return;
    }
}

void oled_texto(int x, int y, const char *texto, int escala)
{
    while (*texto) {
        desenha_char(x, y, *texto++, escala);
        x += 6 * escala;
    }
}

void oled_texto_centro(int y, const char *texto, int escala)
{
    int n = 0;                          /* comprimento sem strlen(): mesmo motivo do oled_limpa */
    while (texto[n]) n++;
    int largura = n * 6 * escala - escala;
    oled_texto((128 - largura) / 2, y, texto, escala);
}

/* ------------------------- Icones ------------------------- */
static const char *const coracao[10] = {
    "..XX...XX..",
    ".XXXX.XXXX.",
    "XXXXXXXXXXX",
    "XXXXXXXXXXX",
    "XXXXXXXXXXX",
    ".XXXXXXXXX.",
    "..XXXXXXX..",
    "...XXXXX...",
    "....XXX....",
    ".....X....."
};

void oled_coracao(int x, int y, int escala)
{
    for (int lin = 0; lin < 10; lin++)
        for (int col = 0; col < 11; col++)
            if (coracao[lin][col] == 'X')
                oled_retangulo_cheio(x + col * escala, y + lin * escala,
                                     escala, escala);
}

void oled_barras(int x, int y_base, uint8_t nivel)
{
    for (int i = 0; i < 4; i++) {
        int altura = 5 + i * 4;                    /* 5, 9, 13, 17 px */
        int bx = x + i * 7;                        /* largura 5 + espaco 2 */
        int by = y_base - altura + 1;

        if (i < nivel) oled_retangulo_cheio(bx, by, 5, altura);
        else           oled_retangulo_vazio(bx, by, 5, altura);
    }
}