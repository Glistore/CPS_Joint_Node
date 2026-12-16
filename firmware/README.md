# Firmware e Bancada de Testes (`2 × NUCLEO-H723ZG`)

Este diretório contém o código-fonte dos dois firmwares e os scripts de coleta/plotagem para os ensaios em bancada sem motores, drivers, transceptores CAN externos, protoboard ou osciloscópio Hantek:

- [`nucleo1_joint_node/`](nucleo1_joint_node/) — **DUT (Device Under Test)** em Zephyr RTOS (`STM32H723ZGT6` @ 550 MHz), executando as 4 threads *Rate-Monotonic* (1 kHz `FDCAN1` *loopback*, 500 Hz `SPI1` *loopback* + `ADC1`, 200 Hz controle de impedância Eq. 1 + máquina de estados `SAFE-STOP` Fig. 4 / Eq. 4, 100 Hz `FDCAN2`/`FDCAN3` *loopback*), medindo WCET ($C_1$–$C_4$) via `DWT->CYCCNT` e gerando o pulso de temporização `M1_OUT` em `PD14` (`D10`).
- [`nucleo2_jitter_logger/`](nucleo2_jitter_logger/) — **Registrador de jitter por hardware** em STM32Cube HAL (`TIM2` 32 bits em modo *Input Capture* a 200 MHz = 5 ns/tick em `PA0`), transmitindo `idx,dt_us,jitter_us` via `USART3` ST-LINK VCP (115200 baud).
- [`scripts/collect_jitter.py`](scripts/collect_jitter.py) — Coleta amostras seriais da Nucleo #2 para CSV.
- [`scripts/plot_fig6_jitter.py`](scripts/plot_fig6_jitter.py) — Gera o histograma IEEE da Fig. 6 (`M1`).

---

## 1. Ligação Mínima de Bancada (3 Jumpers Fêmea-Fêmea)

| # | Origem (Nucleo #1 — DUT) | Pino Físico | Destino | Pino Físico | Função |
|---|---|---|---|---|---|
| 1 | `PD14` (`D10` Arduino / `M1_OUT`) | `CN7` pino 16 | Nucleo #2 `PA0` (`TIM2_CH1`) | `CN10` pino 29 | Pulso de 200 Hz (borda a cada 5000 µs) |
| 2 | `GND` | Qualquer `GND` | Nucleo #2 `GND` | Qualquer `GND` | Referência comum |
| 3 | `PB5` (`D11` / `SPI1_MOSI`) | `CN7` pino 14 | Nucleo #1 `PA6` (`D12` / `SPI1_MISO`) | `CN7` pino 12 | *Loopback* físico SPI a 500 Hz |

> **Observação:** Os três controladores `FDCAN1`, `FDCAN2` e `FDCAN3` operam em modo *loopback* interno da arquitetura `CAN FD` (`CAN_MODE_LOOPBACK | CAN_MODE_FD`), dispensando transceptores externos e terminação de barramento. Opcionalmente, `PE11` (`DBG_DEGRADED`) e `PD15` (`DBG_SAFESTOP`) espelham os estados da máquina em nível lógico alto.

---

## 2. Compilação e Gravação (PlatformIO)

Identifique as portas COM das duas placas conectadas via USB ST-LINK:

```powershell
C:\Users\henri\.platformio\penv\Scripts\pio.exe device list
```

Compile e grave cada placa (ou conecte uma placa por vez ao USB para evitar troca de porta):

```powershell
# Nucleo #1 (DUT — Zephyr RTOS)
C:\Users\henri\.platformio\penv\Scripts\pio.exe run -d "firmware/nucleo1_joint_node"
C:\Users\henri\.platformio\penv\Scripts\pio.exe run -d "firmware/nucleo1_joint_node" -t upload --upload-port COM_NUCLEO1

# Nucleo #2 (Logger TIM2 — STM32Cube HAL)
C:\Users\henri\.platformio\penv\Scripts\pio.exe run -d "firmware/nucleo2_jitter_logger"
C:\Users\henri\.platformio\penv\Scripts\pio.exe run -d "firmware/nucleo2_jitter_logger" -t upload --upload-port COM_NUCLEO2
```

---

## 3. Protocolo Experimental (Tabela I, Fig. 6, M5 e M6)

### A. Tabela I ($C_1$–$C_4$ e Utilização $U$) + Verificação M5/M6
1. Abra o monitor serial da **Nucleo #1** em **115200 baud** (`pio device monitor -p COM_NUCLEO1 -b 115200`).
2. A placa imprime uma linha `STAT` a cada 1 s com `C1..C4` (média e máximo em µs), utilização `U` (Eq. 2), contagem de *deadline misses*, `SPI ok/err` e quadros `CANrx`.
3. Comandos interativos na serial da Nucleo #1:
   - `0` — Modo `IDLE` (1 quadro/canal no backbone).
   - `1` — Modo `LOADED` (rajada de 8 quadros CAN FD de 64 B por canal a 100 Hz + carga FPU sintética). Alternativamente, o botão azul `USER` (`PC13`) alterna entre `IDLE` e `LOADED`.
   - `2` — Injeta falha M5 (perda do Canal A → transição `ACTIVE -> DEGRADED`).
   - `3` — Injeta falha M6 com $\sigma = 1$ (perda A+B em apoio → `SAFE-STOP` com rampa de 500 ms → `FAULT`).
   - `4` — Injeta falha M6 com $\sigma = 0$ (perda A+B sem apoio → corte imediato → `FAULT`).
   - `s` — Alterna comando `START` (`ACTIVE <-> STANDBY`).
   - `r` — Limpa falhas injetadas, reinicia a máquina de estados e zera as estatísticas de WCET.

### B. Medição de Jitter `M1` e Geração da Fig. 6
1. Com os 3 jumpers conectados, deixe a **Nucleo #1** em modo `IDLE` (`0`).
2. Rode no PC (substitua `COM6` pela porta da **Nucleo #2**):

```powershell
python firmware/scripts/collect_jitter.py --port COM6 --count 10000 --out firmware/data/jitter_idle.csv
```

3. Mude a **Nucleo #1** para modo `LOADED` (enviando `1` na serial da Nucleo #1 ou pressionando o botão azul `USER` da Nucleo #1).
4. Colete 10.000 ciclos com carga:

```powershell
python firmware/scripts/collect_jitter.py --port COM6 --count 10000 --out firmware/data/jitter_loaded.csv
```

5. Gere a figura da Fig. 6 em `paper/figs/jitter_m1.png`:

```powershell
python firmware/scripts/plot_fig6_jitter.py --idle firmware/data/jitter_idle.csv --loaded firmware/data/jitter_loaded.csv --out paper/figs/jitter_m1.png
```
