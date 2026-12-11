import serial
import serial.tools.list_ports
import csv
from datetime import datetime
import numpy as np
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation

# ============================================================================
# CONFIGURAÇÃO DA PORTA SERIAL
# ============================================================================
PORTA_SERIAL = None  # Ex: 'COM3' no Windows ou '/dev/ttyUSB0' no Linux. None = auto-detectar
BAUD_RATE    = 115200

def encontrar_porta_esp32():
    portas = list(serial.tools.list_ports.comports())
    for p in portas:
        if any(tag in p.description.upper() for tag in ["CP210", "CH340", "USB", "UART", "ESP32"]):
            return p.device
    if portas:
        return portas[0].device
    raise RuntimeError("Nenhuma porta serial encontrada. Conecte a ESP32.")

porta = PORTA_SERIAL if PORTA_SERIAL else encontrar_porta_esp32()
print(f"Conectando à ESP32 na porta {porta} @ {BAUD_RATE} bps...")
ser = serial.Serial(porta, BAUD_RATE, timeout=0.1)
ser.reset_input_buffer()

# Arquivo CSV de backup automático
nome_csv = f"dados_Prj2CDig_Grupo3_{datetime.now().strftime('%Y%m%d_%H%M%S')}.csv"
csv_file = open(nome_csv, mode="w", newline="", encoding="utf-8")
csv_writer = csv.writer(csv_file)
csv_writer.writerow(["t", "Ta", "Y", "R", "W_pwm", "Us", "e_sin"])
print(f"Salvando telemetria em: {nome_csv}")

# ============================================================================
# ARMAZENAMENTO DOS SINAIS
# ============================================================================
t_data, ta_data, y_data, r_data, w_data, us_data, esin_data = [], [], [], [], [], [], []

# ============================================================================
# CÁLCULO DAS MÉTRICAS DE DESEMPENHO PARA UM DEGRAU (50°C -> 60°C)
# ============================================================================
def analisar_degrau(t, y, t_inicio, t_fim):
    mask_step = (t >= t_inicio) & (t <= t_fim)
    if np.sum(mask_step) < 3:
        return None, None, None, None

    t_win = t[mask_step]
    y_win = y[mask_step]

    mask_pre = (t >= (t_inicio - 15.0)) & (t < t_inicio)
    y0 = float(np.mean(y[mask_pre])) if np.any(mask_pre) else 50.0
    yf = 60.0
    delta_y = yf - y0

    if delta_y <= 1.0:
        return None, None, None, None

    # Tempo de subida Tr (10% a 90% do degrau)
    y10 = y0 + 0.10 * delta_y
    y90 = y0 + 0.90 * delta_y
    idx10 = np.where(y_win >= y10)[0]
    idx90 = np.where(y_win >= y90)[0]
    if len(idx10) > 0 and len(idx90) > 0 and idx90[0] >= idx10[0]:
        tr = float(t_win[idx90[0]] - t_win[idx10[0]])
    else:
        tr = None

    # Sobrepasso percentual Mp (%) e instante do pico
    idx_max = int(np.argmax(y_win))
    y_max = float(y_win[idx_max])
    t_pico = float(t_win[idx_max])
    mp = max(0.0, ((y_max - yf) / delta_y) * 100.0)

    # Tempo de acomodação ts (±2% do degrau de 10°C = ±0.20 °C em torno de 60 °C)
    banda = 0.05 * delta_y
    fora_banda = np.where(np.abs(y_win - yf) > banda)[0]
    if len(fora_banda) == 0:
        ts_val = 0.0
    elif fora_banda[-1] < len(t_win) - 1:
        ts_val = float(t_win[fora_banda[-1] + 1] - t_inicio)
    else:
        ts_val = None

    return tr, mp, ts_val, (t_pico, y_max)

def calcular_todas_metricas(t_arr, y_arr, r_arr):
    if len(t_arr) < 2:
        return {}, 0.0

    t = np.array(t_arr)
    y = np.array(y_arr)
    r = np.array(r_arr)

    # ISE na janela 2100 < t < 3000 s (Roteiro Passo 8)
    mask_ise = (t > 2100.0) & (t < 3000.0)
    if np.sum(mask_ise) >= 2:
        erro_sq = (r[mask_ise] - y[mask_ise]) ** 2
        ise = float(np.trapezoid(erro_sq, t[mask_ise]))
    else:
        ise = 0.0

    # 3 Cenários de degrau (50°C -> 60°C):
    # C1: t=400s (Sem perturbação)
    # C2: t=1200s (Perturbação constante)
    # C3: t=2800s (Perturbação senoidal rejeitada pelo observador - Oficial Roteiro)
    resultados = {
        "C1 (t=400s, S/ Pert.)":  analisar_degrau(t, y, 400.0, 800.0),
        "C2 (t=1200s, Const.)":   analisar_degrau(t, y, 1200.0, 1600.0),
        "C3 (t=2800s, Sen.+Obs)": analisar_degrau(t, y, 2800.0, 3200.0),
    }
    return resultados, ise

# ============================================================================
# CONFIGURAÇÃO DOS GRÁFICOS EM TEMPO REAL (3 SUBPLOTS LIMPOS)
# ============================================================================
plt.style.use("seaborn-v0_8-whitegrid")
fig, (ax1, ax2, ax3) = plt.subplots(3, 1, figsize=(13, 9), sharex=True)
fig.canvas.manager.set_window_title("Prj2CDig - Supervisão em Tempo Real (Grupo 3)")

# Subplot 1: Temperaturas (R, Y, Ta) + Marcadores pontuais de pico (sem retas extras)
line_r,  = ax1.plot([], [], "k--", lw=1.5, label="Referência R (°C)")
line_y,  = ax1.plot([], [], "r-",  lw=1.8, label="Processo Y / Tp (°C)")
line_ta, = ax1.plot([], [], "tab:orange", lw=1.3, label="Ambiente Ta (°C)")
pts_pico, = ax1.plot([], [], "bo", markersize=6, linestyle="None", label="Picos Mp (3 Cenários)")
ax1.set_ylabel("Temperatura [°C]")
ax1.set_ylim(20, 70)
ax1.legend(loc="upper left", ncol=4, fontsize=9)

texto_metricas = ax1.text(
    0.995, 0.96, "Aguardando dados...",
    transform=ax1.transAxes, fontsize=8.8, verticalalignment="top",
    horizontalalignment="right", family="monospace",
    bbox=dict(boxstyle="round,pad=0.4", facecolor="#f8f9fa", edgecolor="#adb5bd", alpha=0.95)
)

# Subplot 2: Controle Us e Estimação do Observador Senoidal e_sin (We)
line_us,   = ax2.plot([], [], "tab:blue",  lw=1.5, label="Controle Saturado Us (PWM 0-16384)")
line_esin, = ax2.plot([], [], "tab:green", lw=1.5, label="Observador Senoidal e_sin / We")
ax2.set_ylabel("Sinal de Controle / Obs.")
ax2.set_ylim(-2500, 18000)
ax2.legend(loc="upper left", ncol=2, fontsize=9)

# Subplot 3: Perturbação W (PWM da Ventoinha)
line_w, = ax3.plot([], [], "tab:purple", lw=1.5, label="Perturbação Ventoinha W (PWM 0-65536)")
ax3.set_ylabel("PWM Ventoinha")
ax3.set_xlabel("Tempo [s]")
ax3.set_ylim(-2000, 68000)
ax3.set_xlim(0, 3600)
ax3.legend(loc="upper left", fontsize=9)

for ax in (ax1, ax2, ax3):
    ax.axvline(1000, color="gray", linestyle=":", alpha=0.7)
    ax.axvline(1800, color="gray", linestyle=":", alpha=0.7)
    ax.axvline(2800, color="crimson", linestyle="--", alpha=0.6)

plt.tight_layout()

def fmt_val(val, sufixo):
    return f"{val:5.1f}{sufixo}" if val is not None else "  --- "

# ============================================================================
# LOOP DE ATUALIZAÇÃO DA ANIMAÇÃO
# ============================================================================
def atualizar(frame):
    while ser.in_waiting > 0:
        try:
            linha = ser.readline().decode("utf-8", errors="ignore").strip()
            if not linha or linha.startswith("t,") or linha.startswith("#"):
                continue
            partes = linha.split(",")
            if len(partes) == 7:
                t_val    = float(partes[0])
                ta_val   = float(partes[1])
                y_val    = float(partes[2])
                r_val    = float(partes[3])
                w_val    = float(partes[4])
                us_val   = float(partes[5])
                esin_val = float(partes[6])

                # Filtro estrito de monotonicidade temporal: impede qualquer linha cruzada no gráfico
                if t_data and t_val <= t_data[-1]:
                    continue

                t_data.append(t_val)
                ta_data.append(ta_val)
                y_data.append(y_val)
                r_data.append(r_val)
                w_data.append(w_val)
                us_data.append(us_val)
                esin_data.append(esin_val)

                csv_writer.writerow([t_val, ta_val, y_val, r_val, w_val, us_val, esin_val])
                csv_file.flush()
        except ValueError:
            pass

    if not t_data:
        return line_r, line_y, line_ta, pts_pico, line_us, line_esin, line_w, texto_metricas

    line_r.set_data(t_data, r_data)
    line_y.set_data(t_data, y_data)
    line_ta.set_data(t_data, ta_data)
    line_us.set_data(t_data, us_data)
    line_esin.set_data(t_data, esin_data)
    line_w.set_data(t_data, w_data)

    resultados, ise = calcular_todas_metricas(t_data, y_data, r_data)
    t_atual = t_data[-1]

    picos_x, picos_y = [], []
    linhas_txt = [
        f"t={t_atual:6.1f}s | Y={y_data[-1]:5.2f}°C | Ta={ta_data[-1]:4.1f}°C | ISE(2100-3000s)={ise:6.1f}",
        "Cenário                |   Tr   |   Mp   |   ts  "
    ]
    for nome, (tr, mp, ts_val, pico) in resultados.items():
        linhas_txt.append(
            f"{nome:<22} | {fmt_val(tr, 's')} | {fmt_val(mp, '%')} | {fmt_val(ts_val, 's')}"
        )
        if pico is not None:
            picos_x.append(pico[0])
            picos_y.append(pico[1])

    pts_pico.set_data(picos_x, picos_y)
    texto_metricas.set_text("\n".join(linhas_txt))

    return line_r, line_y, line_ta, pts_pico, line_us, line_esin, line_w, texto_metricas

ani = FuncAnimation(fig, atualizar, interval=500, blit=False, cache_frame_data=False)

try:
    plt.show()
finally:
    ser.close()
    csv_file.close()
    print(f"Conexão encerrada. Dados salvos com sucesso em {nome_csv}.")