# Mapa de pinos (STM32F411, Black Pill) e tratamento de ruído nas entradas

Fonte: esquemático (`pdf_sch`), versão definitiva. Níveis lógicos de 3,3 V. J1 e J2 são os headers da Black Pill.

| Pino | Função | Dir. | Nível lógico | Header | Destino no esquemático | Periférico | Código |
|---|---|---|---|---|---|---|---|
| PA0 | Botão MODO (Botao1) | entrada | ativo em baixo (0 = apertado), pull-up externo R14 10 kΩ | J2 | SW3 via R13 1 kΩ e C4 100 nF | GPIO | drivers/botoes.c |
| PA1 | Botão AJUSTE (Botao2) | entrada | ativo em baixo, pull-up externo R12 10 kΩ | J2 | SW2 via R11 1 kΩ e C3 100 nF | GPIO | drivers/botoes.c |
| PA8 | LED verde (batimento) | saída | ativo em alto (1 = aceso) | J1 | D2 via R15 270 Ω | GPIO (BSRR) | app/main.c |
| PA9 | LED vermelho (alarme) | saída | ativo em alto | J1 | D3 via R16 270 Ω | GPIO (BSRR) | app/main.c |
| PB1 | INT do MAX30102 | entrada | ativo em baixo (dreno aberto), pull-up R7 10 kΩ; borda de descida | J2 | J3 INT | EXTI1 | drivers/exti.c |
| PB8 | I2C1_SCL | AF4, dreno aberto | pull-up externo R6 2,2 kΩ | J1 | J3 SCL | I2C1 | drivers/i2c.c |
| PB9 | I2C1_SDA | AF4, dreno aberto | pull-up externo R8 2,2 kΩ | J1 | J3 SDA | I2C1 | drivers/i2c.c |
| PB12 | OLED_CS | saída | ativo em baixo | J1 | J4 CS via R3 33 Ω | GPIO | devices/oled.c |
| PB13 | SPI2_SCK | AF5 | borda de subida amostra (modo 0) | J1 | J4 SCK (D0) via R1 33 Ω | SPI2 | drivers/spi.c |
| PB14 | OLED_DC | saída | 0 = comando, 1 = dado | J1 | J4 DC | GPIO | devices/oled.c |
| PB15 | SPI2_MOSI | AF5 | dado ativo em alto | J1 | J4 MOSI (D1) via R2 33 Ω | SPI2 | drivers/spi.c |
| PA4 | OLED_RES | saída | reset ativo em baixo | J2 | J4 RES | GPIO | devices/oled.c |
| PB4 | PWM_BUZ | AF2 (TIM3_CH1) | ativo em alto: 1 liga o transistor NPN | J1 | R4 680 Ω, Q1 (BC847 na PCB; BC547 na protoboard), BZ1 | TIM3 | a fazer |
| PA2 | USART2_TX | AF7 | ocioso em alto | J2 | J5 pino 2 | USART2 | a fazer |
| PA3 | USART2_RX | AF7 | ocioso em alto | J2 | J5 pino 3 | USART2 | a fazer |

PA13 e PA14 ficam reservados para o SWD (ST-LINK) e não são usados pelo projeto.

## Tratamento de ruído nas entradas (botões)

**Hardware.** Cada botão tem pull-up de 10 kΩ, resistor série de 1 kΩ no pino e capacitor de 100 nF no nó do botão. Ao soltar, o capacitor carrega pelo pull-up e a constante de tempo é 10 kΩ × 100 nF = 1 ms, o que suaviza o quique de abertura. Ao apertar, o capacitor descarrega pelo contato, e o resistor de 1 kΩ limita a corrente no pino.

**Software.** O nível só muda depois de 20 leituras seguidas (uma por milissegundo, no SysTick) diferentes do estado atual. Uma oscilação mais curta que 20 ms é descartada. O quique típico de botão táctil é de 1 a 10 ms, então 20 ms deixa margem, e o tempo de resposta continua imperceptível. O valor definitivo sai da medição no analisador lógico (teste T5).

**Eventos.** O aperto confirmado incrementa um contador de 8 bits na interrupção, e o laço principal consome um evento por vez, então dois apertos rápidos não se perdem enquanto o laço está ocupado desenhando o display.

**Conferência no GDB (T5).** `cont_modo` e `cont_ajuste` no `main.c` contam os eventos: 50 apertos devem dar 50.
