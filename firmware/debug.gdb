
# ==========================================
# MONITOR BPM - SESSAO DE DEPURACAO
# STM32F411 - Cortex-M4
# OpenOCD + ST-LINK + GDB
# ==========================================

set pagination off
set confirm off
set print pretty on
set print elements 16

# Conexao com OpenOCD
target extended-remote :3333

# Reinicializacao e carregamento
monitor reset halt
load

# ==========================================
# 1. INICIALIZACAO
# ==========================================

break main

# ==========================================
# 2. AQUISICAO DO SENSOR
# ==========================================

break exti1_handler
break i2c_read

# ==========================================
# 3. PROCESSAMENTO DO BPM
# ==========================================

break pico
break processa_amostras

# ==========================================
# 4. ATUALIZACAO DO BPM
# ==========================================

watch bpm_atual

# ==========================================
# 5. ATUACAO DO BUZZER
# ==========================================

break buzzer_liga
break buzzer_desliga

# ==========================================
# INICIO DA EXECUCAO
# ==========================================

continue
