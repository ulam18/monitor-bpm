# Roteiro do teste final na placa (Akira)

Contexto: o último teste mostrou LED vermelho aceso, OLED em "Modo de Espera" e LED verde piscando, sem BPM.
O código foi corrigido e testado no PC (`make test`: todos os testes passam). **Nada disso foi testado na placa.**

## Atualização de 13/12: novo sintoma e nova mudança

**Sintoma visto na placa (depois das correções acima):** o OLED alterna entre "Medindo..." e "Modo de Espera", o BPM nunca aparece e o **LED vermelho fica aceso fixo**.

**O que isso indica (leitura do código, ainda não confirmada na placa):** o vermelho fixo só acende por falha de leitura/re-init do I2C, porque o alarme fica mudo com BPM 0. O "Modo de Espera" aparece quando passam 3 s sem bloco de amostras. Ou seja, o sensor entrega dado por um tempo, o I2C falha, o dado para, o firmware reinicia o sensor, o dado volta e o ciclo se repete. O BPM nunca sai porque precisa de uns 5 s seguidos de sinal.

**Mudança feita:** `drivers/i2c.c`, `i2c_init()`: o I2C passou de modo rápido (~381 kHz, `CCR = 14`, `TRISE = 5`) para modo padrão de **100 kHz** (`CCR = 80`, `TRISE = 17`). É a primeira medida do item "`erros_i2c` sobe" da árvore de decisão (seção 3). Compila no WSL (`make`) e o `make test` continua passando, mas **nada disso foi testado na placa**.

**Faça nesta ordem:**

1. `cd firmware`, `make test`, `make clean`, `make`, `make flash`.
2. Desligue e religue toda a alimentação (USB e 3V3 do sensor) e **não abra o GDB** ainda.
3. Dedo sobre o sensor por 30 s. Anote: o vermelho apaga? O verde pisca? O OLED chega ao número do BPM? Quanto tempo leva?
4. **Se o vermelho continuar fixo**, o problema é físico. Confira, nesta ordem:
   1. Solda e jumpers de SDA, SCL, GND e VIN do sensor (mexa nos fios com o sistema ligado: se o vermelho muda, achou).
   2. Medir com o multímetro a tensão no VIN do sensor com o LED vermelho aceso (esperado ~3,3 V, sem queda).
   3. Pull-up de 2,2 kΩ em SCL e SDA para 3V3 (o módulo pode ter pull-up fraco ou de 1,8 V).
   4. Fios SDA/SCL curtos (menos de 10 cm) e longe do fio do buzzer.
5. Só depois: `make openocd` em um terminal e `make diag` em outro, 20 s com o dedo no sensor, e copiar a saída inteira (principalmente `erros_i2c`, `diag_reinits`, `diag_falhas_init`, `ultimo_status`, `vazias`).
6. **Se o BPM apareceu**: deixar 60 s medindo e anotar 5 valores, comparando com um relógio/oxímetro de referência (T7), além do LED vermelho apagado.

**O que devolver ao grupo:** foto do OLED, o que os LEDs fizeram nos itens 3 e 4, a saída do `make diag` (se precisou) e, se funcionou, os 5 valores do item 6.

## O que mudou no firmware

| Onde | Mudança |
|---|---|
| `app/vigia.c/.h` (novo) | Decide, só com o tempo, quando reiniciar o sensor e quando acender o verde. |
| `app/main.c` | Sem amostras por 3 s, refaz `i2c_recover()` + `max30102_init()` a cada 500 ms até o sensor voltar. O verde só pisca quando chega bloco com **amostras** (antes piscava também com a FIFO vazia). O `delay_ms(20)` do verde saiu. |
| `devices/max30102.c` | No fim da init, relê `MODE_CONFIG` e só dá sucesso se o modo HR (0x02) pegou. Se não, devolve -10. |
| `diag.gdb` | Mostra também `diag_reinits`. |
| `tests/` | `test_vigia.c` (novo) e 4 testes novos em `test_max30102.c`. |

## 0. Antes de gravar

```
cd firmware
make test          # tudo deve terminar em "0 falhas"
make clean
make               # sem warnings
make flash
```

Depois de qualquer sessão de GDB (`make diag`), **desligue e religue toda a alimentação** (USB e 3V3 do sensor). O depurador pode parar a CPU no meio de uma transação I2C e deixar o sensor segurando o SDA.

## 1. Como ler os LEDs agora

| Verde (PA8) | Vermelho (PA9) | OLED | Significa |
|---|---|---|---|
| pisca ~6 vezes por segundo | apagado | sai de "Modo de Espera" em 1 a 2 s | **OK**: amostras chegando |
| apagado | aceso | Modo de Espera | init do sensor falhando (ver `ultimo_status`) |
| apagado | apagado | Modo de Espera | I2C responde, mas a FIFO vem vazia; após 3 s o firmware tenta re-init (`diag_reinits` sobe) |
| apagado | aceso | Modo de Espera | re-init também falhou: fiação, alimentação ou pull-up |

O verde **não pisca mais** com a FIFO vazia. Se ele pisca, há dado.

## 2. Sequência de teste

1. Cold start, sem GDB. Esperado: verde pisca em até ~1 s; OLED mostra "Sem dedo".
2. Dedo sobre o sensor, parado: "Medindo..." e depois o BPM (cerca de 5 s).
3. Tirar o dedo: volta a "Sem dedo" e o BPM some.
4. Teste de recuperação: com o sistema funcionando, desligue só o 3V3 do sensor por 1 s e religue. Esperado: verde para, OLED vai a "Modo de Espera" após 3 s, e em poucos segundos o verde volta e o OLED sai da espera sozinho. `diag_reinits` terá subido.
5. Botões MODO e AJUSTE e o alarme (faixa 60 a 100): conferir como antes (`cont_modo`, `cont_ajuste`).

## 3. Se ainda não funcionar: o que ler no GDB (`make diag`)

| Variável | Leitura |
|---|---|
| `ultimo_status` | 0 = ok; `0xfffffffe` NACK; `0xffffffff` timeout; `0xfffffffd` erro de barramento; `0xfffffff6` ID errado **ou modo HR não pegou** |
| `diag_falhas_init` | tentativas de init no boot que falharam |
| `diag_reinits` | quantas vezes o sensor ficou 3 s sem dado e foi reiniciado |
| `max30102_diag.vazias` / `.amostras` | `vazias` subindo com `amostras` em 0: sensor não amostra |
| `max30102_diag.wr` / `.rd` | parados com o sensor aceso: ver alimentação |
| `max30102_diag.erros_i2c` | leituras que falharam no I2C |

Árvore de decisão:
- `diag_reinits` sobe e `vazias` sobe: o sensor não amostra. Alimentar pela USB da Black Pill, capacitor de ~10 µF entre VIN e GND do módulo, testar `CFG_LED1 = 0x24` (menos corrente).
- `erros_i2c` sobe: pull-up de 2,2 kΩ em SCL e SDA, fios curtos, baixar o I2C para 100 kHz (`CCR = 80`, `TRISE = 17` em `i2c_init`).
- `ultimo_status = 0xfffffff6`: ler o Part ID (hipótese H6 de `Hipoteses_Diagnostico_Monitor_BPM.pdf`).
- Dado chegando mas sem BPM: `diag_media` com e sem dedo (limiar `LIMIAR_DEDO`, 20000) e `bpm_diag` (hipóteses H11 e H12).

## 4. O que **não** foi verificado

- Nenhum teste com a placa: o laço do `main.c` e o I2C real só se validam aí.
- Os valores de `LIMIAR_DEDO` e `MIN_PICO` seguem sem calibração com dedo real.
- O CSV `docs/capturas/bpm_20261212_113725.csv` veio do simulador (`tools/simula_placa.py`), não do sensor.
