"""Plota BPM x tempo a partir do CSV do logger e salva um .png ao lado.
Uso: python tools/grafico_bpm.py bpm_AAAAMMDD_HHMMSS.csv
"""
import sys
import csv
import matplotlib.pyplot as plt

t, bpm, mn, mx = [], [], [], []
for r in csv.DictReader(open(sys.argv[1], encoding="utf-8")):
    t.append(float(r["t_s"]))
    bpm.append(int(r["bpm"]))
    mn.append(int(r["min"]))
    mx.append(int(r["max"]))

plt.plot(t, bpm, label="BPM")
plt.plot(t, mn, "--", label="mín")
plt.plot(t, mx, "--", label="máx")
plt.xlabel("tempo (s)")
plt.ylabel("BPM")
plt.legend()
plt.grid(True)
plt.savefig(sys.argv[1].replace(".csv", ".png"), dpi=150)
print("gráfico salvo")
