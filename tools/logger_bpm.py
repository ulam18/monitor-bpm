"""Le a telemetria da placa pela UART e grava num CSV.
Uso: python tools/logger_bpm.py COM5      (Ctrl+C para parar)
Linha esperada (115200 8N1): $BPM,bpm,min,max,alarme,dedo,qualidade,ir_medio
"""
import sys
import time
import serial

porta = sys.argv[1] if len(sys.argv) > 1 else "COM5"
arq = open("bpm_%s.csv" % time.strftime("%Y%m%d_%H%M%S"), "w", encoding="utf-8")
arq.write("t_s,bpm,min,max,alarme,dedo,qualidade,ir_medio\n")
t0 = time.time()
try:
    with serial.Serial(porta, 115200, timeout=1) as s:
        while True:
            linha = s.readline().decode("ascii", "ignore").strip()
            if not linha.startswith("$BPM,"):
                continue                       # descarta lixo ou linha cortada
            campos = linha[5:].split(",")
            if len(campos) != 7 or not all(c.isdigit() for c in campos):
                continue
            arq.write("%.2f,%s\n" % (time.time() - t0, ",".join(campos)))
            arq.flush()
            print(linha)
except KeyboardInterrupt:
    print("\nparado")
finally:
    arq.close()
