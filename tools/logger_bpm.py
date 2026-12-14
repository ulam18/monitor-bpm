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
        ultimo_dado = time.time()
        mostradas = 0
        while True:
            bruto = s.readline()
            linha = bruto.decode("ascii", "ignore").strip()
            if bruto:
                ultimo_dado = time.time()
            elif time.time() - ultimo_dado > 5:
                print("nada chegou em %s ha 5 s (confira porta, TX/RX cruzados, GND e se a placa esta rodando)" % porta)
                ultimo_dado = time.time()
            if not linha.startswith("$BPM,"):
                if bruto and mostradas < 5:     # mostra o que chegou, para ver se e baud errado (lixo) ou outro formato
                    print("ignorado:", bruto)
                    mostradas += 1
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
