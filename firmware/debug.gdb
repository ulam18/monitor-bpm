
# ==========================================
# MONITOR BPM - SESSAO DE DEPURACAO
# STM32F401CE - Cortex-M4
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

# Breakpoint principal
thbreak main

# Inicio da execucao
continue
