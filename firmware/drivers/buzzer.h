#pragma once
#include <stdint.h>

/* Buzzer passivo de 5 V no PB4, chaveado por um NPN (BC847 na PCB, BC547 na protoboard): PWM do TIM3 canal 1 (AF2).
 * Timer a 16 MHz (HSI, APB1 sem divisor); o prescaler leva o contador a 1 MHz. */
#define BUZZER_HZ        2700U     /* frequencia do tom (conferir a ressonancia do buzzer; T10 mede no osciloscopio) */
#define BUZZER_DUTY_PCT  50U       /* 50% (o consumo do T11 foi calculado com isso) */
#define BUZZER_BIP_MS    200U      /* alarme: 200 ms de tom, 200 ms de silencio */

void buzzer_init(void);                               /* PB4 em AF2 + TIM3 em PWM; comeca em silencio */
void buzzer_liga(void);                               /* tom continuo (CCR1 = duty) */
void buzzer_desliga(void);                            /* CCR1 = 0: saida em nivel baixo, transistor cortado */
void buzzer_alarme(uint8_t ativo, uint32_t agora_ms); /* chamar a cada volta do laco: bipes enquanto ativo */
