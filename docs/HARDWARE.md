# Documentação de Hardware — Nó CPS de Junta (rev A)

Resumo técnico da placa de circuito impresso do nó de junta, consolidado a partir de `hardware_cps_node/LEIAME.md`, `hardware_cps_node/easyeda/LEIAME_EasyEDA.md`, `hardware_cps_node/cps_node_revA_BOM.csv`, `hardware_cps_node/cps_node_revA_DRC.txt`, relatórios SPICE em `hardware_cps_node/cps_node_revA_spice.zip` e das conversas originais.

---

## 1. Especificações Físicas e Regras de Projeto

- **Dimensões:** `82 × 62 mm`, furos de montagem M3 nos cantos.
- **Empilhamento:** 2 camadas, FR-4 `1,6 mm`, cobre `1 oz`.
- **Montagem:** componentes apenas na face superior (*top*).
- **Total de componentes:** **108 componentes** na BOM revisada (`cps_node_revA_BOM.csv`: 58 linhas, soma das quantidades = 108) e **105 posições** no arquivo pick-and-place (`cps_node_revA_posicao.csv`). `[INFERÊNCIA]`: os 3 itens de diferença correspondem aos 3 *solder jumpers* `JP1`, `JP2` e `JP3`, que não são componentes montados no pick-and-place.
- **Conectores:** **nenhum conector Molex** — alimentação em `XT30` (`XT30PW-M`), sinais/CAN em `JST GH 1,25 mm` com trava e debug em `STDC14`.
- **Regras de layout:**
  - Trilha e folga padrão: `0,15 mm`.
  - Folga mínima local: `0,127 mm` (exigida pelo *land pattern* da ST para o `LPS22DF`, `U8`).
  - Redes de potência (`VIN` e `VIN_RAW`): folga de `0,4 mm` e largura de trilha de `0,8 mm`.
  - Vias: `0,6 / 0,3 mm`.
  - Planos de GND nas duas camadas.

---

## 2. Blocos Funcionais e Componentes Principais

| Bloco | Referências / Peças principais | Função e observações |
|---|---|---|
| **Entrada e proteção** | `J1` (`XT30PW-M`), `D1` (`B1100` 100 V / 1 A), `D2` (`SMBJ58A`), `C1` (`47 µF / 100 V`), `C2`/`C3` (`2,2 µF / 100 V`) | Aceita `12–48 V` nominais; proteção contra polaridade invertida e surtos; UVLO do buck liga em ~`9 V`; `PA3` lê `VSENSE` (`VIN / 20,6`) |
| **Conversor 5 V** | `U1` (`LM5164DDAR`, 6–100 V, 1 A síncrono COT), `L1` (`33 µH`, `SRN8040TA-330M`), `R6` (`180 kΩ`), `C5` (`3,3 nF`), `C6` (`220 pF`), `C7`/`C8` (`22 µF / 16 V`) | Regula `5 V` a ~`300 kHz` com injeção de ripple tipo 3 (`R6`/`C5`/`C6`); `PGOOD_5V → PE10`; `D3` LED verde de alimentação |
| **Regulador 3,3 V e filtro `VDDA`** | `U2` (`LD1117S33TR`, SOT-223), `C9` (`10 µF`), `C10` (`22 µF`), `FL1` (`BLM18KG601SN1D`, 600 Ω @ 100 MHz), `C21` (`4,7 µF` X5R 0603), `R31` (`0,47 Ω` 0402), 2× `100 nF` | Gera `3,3 V`; `VDDA`/`VREF+` filtrados por ferrite `FL1` + ramo amortecido (`C21` + `R31` em série ao GND) |
| **Microcontrolador** | `U3` (`STM32H723VET6`, LQFP-100), `Y1` (`25 MHz` HSE, `C24`/`C25` `10 pF`), `C19`/`C20` (`2,2 µF` VCAP), `SW1` (Reset), `D4`/`D5` (LEDs status/falha) | 3 controladores CAN FD, FPU, DMA; alimentação do núcleo pelo LDO interno (`VCAP`) |
| **CAN FD (3 canais)** | `U5`, `U6`, `U7` (3× `MCP2562FD-E/SN`), `D6`–`D8` (`NUP2105L`), `R15`/`R17`/`R19` (`120 Ω`), `JP1`–`JP3`, `J2` (link local), `J3`/`J4` (backbone A in/out), `J5`/`J6` (backbone B in/out) | Conectores JST GH 3 vias (`CANH`, `CANL`, `GND`). Terminação `120 Ω`: `JP1` vem fechado; `JP2`/`JP3` vêm abertos (fechar apenas nas pontas). Pinos `STBY` têm pull-up (transceptores ficam em standby até o firmware liberar) |
| **IMU** | `U4` (`LSM6DSV32XTR`, LGA-14), `SPI1` (`PA4`–`PA7`) | `INT1 → PC4`, `INT2 → PC5` |
| **Barômetro (rev A pós-U8)** | `U8` (`LPS22DFTR`, HLGA-10), `I2C1` (`PB6`/`PB7`, pull-ups `R29`/`R30` `4,7 kΩ`) | Endereço I2C **`0x5D`** (`SA0` ligado a `+3V3`), `INT_DRDY → PB9`. Canto superior esquerdo; prever furo de ventilação se usar gabinete |
| **Encoder de saída** | `J7` (JST GH 6 vias), `R20`–`R22` (`33 Ω` série) | `SPI4` (`PE11`–`PE14`) operando em `3,3 V` |
| **Entrada de torque (2 canais)** | `J8` (JST GH 5 vias: 5 V, 3,3 V, `AIN1`, `AIN2`, GND), `R23`/`R25` (`1 kΩ`), `R24`/`R26` (`1,8 kΩ`), `C36`/`C37` (`10 nF`), `D9`/`D10` (`BAT54S`) | Divisor `1 kΩ / 1,8 kΩ` mapeia `0–5,05 V` → `0–3,19 V` (para sinal `0–3,3 V`, não montar `R24`/`R26`). Firmware: amostragem ADC $\ge 25\;\mu\text{s}$ (16 bits) ou $\ge 8\;\mu\text{s}$ (12 bits) |
| **BMS / Subtensão** | `J9` (JST GH 2 vias), `C38` (`1 nF`), pull-up `10 kΩ` | Entra em `PA2` (`BMS_UV`); espera saída *open-drain* ativa em nível baixo |
| **AUX, Debug e ID** | `J10` (`I2C1` + `PB8`), `J11` (`STDC14`), `SW2` (DIP 4 vias `CHS-04B` em `PE0`–`PE3`) | `J11` expõe SWD, SWO e VCP (`USART1` `PA9`/`PA10`). `SW2` requer pull-ups internos do MCU habilitados |

---

## 3. Pinagem do MCU (`STM32H723VET6`)

Transcrição exata de `hardware_cps_node/LEIAME.md`:
- **CAN FD:** `PD0`/`PD1` (`FDCAN1`, local), `PD3` (`STBY_L`) · `PB12`/`PB13` (`FDCAN2`, backbone A), `PD10` (`STBY_A`) · `PD12`/`PD13` (`FDCAN3`, backbone B), `PD11` (`STBY_B`)
- **SPI:** `PA4`–`PA7` (`SPI1` — IMU, com `PC4`/`PC5` para `INT1`/`INT2`) · `PE11`–`PE14` (`SPI4` — encoder de saída)
- **Analógico:** `PC0`/`PC1` (`AIN1`/`AIN2` — torque) · `PA3` (`VSENSE`, `VIN/20,6`)
- **I2C e auxiliar:** `PB6`/`PB7` (`I2C1` — `J10` e `LPS22DF`) · `PB8` (`AUX` no `J10`) · `PB9` (`BARO_INT` do `LPS22DF`)
- **Controle, estado e debug:** `PA2` (`BMS_UV`) · `PE0`–`PE3` (DIP `NODE_ID`) · `PE7`/`PE8` (LEDs de status/falha) · `PE10` (`PGOOD_5V`) · `PA9`/`PA10` (`USART1` VCP) · `PA13`/`PA14`/`PB3` (`SWD`/`SWO`)

---

## 4. Verificação em SPICE e Alterações Aplicadas (03/12/2026)

As simulações rodaram em **ngspice 42** (com XSPICE) sobre 5 blocos funcionais (modelos comportamentais de datasheet, sem parasitas de layout):

1. **Buck `LM5164` (`1_buck`):** regulou `5,032–5,063 V` de `12` a `48 V` ($f_{sw} = 302\text{--}314\text{ kHz}$, ripple `4,2–7,1 mVpp`, degrau `0,35 → 0,6 A` com `-17` a `-18 mV`). Em `12 V`, o ripple no `FB` foi `16,2 mV` (mínimo do datasheet `12 mV`, típico ~`20 mV`): **`R6` permaneceu em `180 kΩ`**; só trocar para `150 kΩ` se o sistema operar em `12 V`.
2. **Entrada e proteção (`2_entrada`):** *hot-plug* a `54,6 V` teve pico de `120 A` por ~`50 µs` ($I^2t = 0{,}19\text{ A}^2\text{s} \ll 3{,}7\text{ A}^2\text{s}$ do `B1100`); polaridade invertida (`-48 V`) manteve `0 V` na placa; surto de `80 V` por `2 ms` foi grampeado em `78,5 V` (`0,50 J` na `SMBJ58A`, próximo do limite → surtos longos exigem grampeamento na placa de potência); sustentação apenas pelos capacitores da placa durou **`27 ms` a `2 W`** (**`13,5 ms` a `4 W`**), confirmando que o buffer de *hot-swap* deve ficar na placa de potência.
3. **LDO 3,3 V e filtro `VDDA` (`3_ldo_vdda`):** `3,291 V` estável (dissipação de `0,26 W` a `150 mA` e `0,53 W` a `300 mA`). O filtro inicial (`FL1` + `1 µF`) apresentou **ressonância de `+18,6 dB` a `145 kHz`**.
4. **Entrada analógica de torque e ADC (`4_adc_torque`):** o divisor inicial (`1 kΩ / 2 kΩ`) levava `5,05 V` para `3,311 V` (acima de `VREF+ ≈ 3,29 V`), saturando o topo da escala. O compartilhamento de carga com `C_ADC = 4 pF` gerava até `25 LSB` (16 bits) para amostragem curta. Um curto do cabo do sensor em `24 V` ou `48 V` é grampeado pelo `BAT54S`, mas faz `R23` (0603) exceder `0,1 W` acima de ~`14 V`.
5. **Barramento CAN FD (`5_can`):** 7 nós em `2,8 m` de par trançado de `120 Ω` mantiveram olho aberto até `8 Mbit/s` (janela válida de `94%` nominal, `87%` com `60 pF`/nó), mas sem terminação em uma das pontas a `8 Mbit/s` (`60 pF`) a janela caiu para `64%` e o recessivo encostou no limiar de `0,5 V`.

### Alterações aplicadas após o SPICE (eco em `03/12/2026`, `verificacao_eco.json`)
- **`R24` e `R26`:** `2 kΩ` → **`1,8 kΩ`** (`5,00 V → 3,158 V`; `5,05 V → 3,190 V`; não linearidade `0,2 LSB16`; $\tau = 6{,}63\;\mu\text{s}$).
- **`C21`:** `1 µF` → **`4,7 µF`** (X5R 0603) + novo **`R31` de `0,47 Ω` (0402)** em série com o GND. Pico do `VDDA` cai de `+18,6 dB @ 145 kHz` para **`+1,9 dB @ 56,9 kHz`** (`+3,1 dB @ 76,8 kHz` com *derating* DC para `3,0 µF`), atenuação de `-11,7 dB` a `300 kHz` e `-38,4 dB` a `3 MHz`.
- **Roteamento:** três redes (`VSENSE`, `AIN1`, `BMS_UV`) foram rerroteadas perto do canto inferior esquerdo do MCU para acomodar `R31`.
- **Evolução de componentes:** `104` (inicial, `01/12`) → `107` (com `LPS22DF`) → **`108`** (com `R31`, versão final).

---

## 5. Localização dos Arquivos de Hardware

### Versão oficial mais recente (pós-barômetro e pós-SPICE): `hardware_cps_node/`
- **Documentação principal:** `hardware_cps_node/LEIAME.md`
- **Projeto KiCad 7 (abre no 8/9):** `hardware_cps_node/kicad/` (`cps_node.kicad_pro`, `cps_node.kicad_sch` em A3, `cps_node_A2_alternativo.kicad_sch`, `cps_node.kicad_pcb`)
- **Pacote EasyEDA Pro:** `hardware_cps_node/easyeda/` (`cps_node_revA_easyeda_projeto.zip`, `cps_node_revA_easyeda_pcb.zip`, `LEIAME_EasyEDA.md`)
- **Fabricação e montagem:** `hardware_cps_node/cps_node_revA_gerbers.zip`, `cps_node_revA_BOM.csv`, `cps_node_revA_posicao.csv`, `cps_node_revA_DRC.txt`
- **Esquemáticos e visualizações:** `hardware_cps_node/cps_node_revA_esquematico_A3.pdf`, `_A2.pdf`, `_cobre_topo.png`, `_cobre_fundo.png`, `_render_topo.png`, `_render_iso.png`
- **Simulações SPICE completas:** `hardware_cps_node/cps_node_revA_spice.zip` (contém `1_buck/` a `5_can/`, `LEIAME_SIMULACOES.md`, `verificacao_eco.json`) e `hardware_cps_node/cps_node_revA.zip` (pacote completo)
- **Figuras e netlists usados no artigo:** `figs/board_initial_top.png`, `figs/board_revised_top.png`, `figs/spice_torque_input.png`, `figs/spice_vdda_filter.png`, e netlists `figs/ac_ini.cir`, `figs/ac_rev.cir`, `figs/ac_revd.cir`, `figs/dc_2k.cir`, `figs/dc_1.8k.cir`.

### Arquivos antigos na raiz (versão de 01/12/2026 — NÃO usar para fabricação)
- `cps_node_revA.zip`, `cps_node-esquematico.pdf`, `cps_node_esquematico_A3.pdf` na raiz correspondem à placa inicial (104 componentes, sem `LPS22DF`, sem ajustes pós-SPICE).

---

## 6. O Que Não Foi Testado, Limitações e Riscos

- **Protótipo físico e bancada:** a placa ainda **não foi fabricada nem testada em bancada** (sem medições reais de ripple do buck/LDO, ripple/ruído do `VDDA`, fundo de escala `3,19 V`, diagrama de olho do CAN FD com atrasos reais do `MCP2562FD`, térmica do `LD1117` ou testes integrados com motor/sensor).
- **ERC do esquemático:** não foi executado (a CLI do KiCad 7 não possui comando ERC); rodar no KiCad antes de fabricar.
- **Roteamento automático:** feito por roteador próprio na Conversa 2; recomenda-se revisão manual no laço do buck (`U1`/`L1`/`C7`/`C8`), pares CAN e traçado em volta do MCU.
- **Limitações dos modelos SPICE:** modelos comportamentais sem parasitas do layout, sem perdas de chaveamento/tempo morto/saturação do indutor, sem EMI/efeitos térmicos e sem simulação dos CIs digitais (`STM32`, `LSM6DSV32X`, `LPS22DF`). No CAN FD, a linha sem perdas e o driver simétrico produzem olho otimista (na prática o limite de 5–8 Mbit/s depende do *loop delay* e TDC do `MCP2562FD`).
- **Importação no EasyEDA Pro:** ainda não testada na ferramenta; após importar o pacote KiCad, é obrigatório reconfigurar as regras de projeto, reconstruir os planos de GND e rodar o DRC.
- **Fresagem em CNC desaconselhada:** folga de `0,127 mm`, passo `0,5 mm` do `LQFP-100`, encapsulamentos LGA sem terminais e vias não metalizadas tornam a CNC propensa a curtos e falhas.
- **Divergência nos relatórios existentes:** `hardware_cps_node/cps_node_revA_DRC.txt` registra **5 avisos `silk_overlap`** (`CPS NODE rev A` e `C3`) e 0 erros de cobre/pads desconectados, enquanto `hardware_cps_node/LEIAME.md` ainda menciona "2 avisos de serigrafia" (herdados da 1ª versão) e cita a pasta `spice_completo/` como se estivesse solta, embora ela esteja dentro de `cps_node_revA_spice.zip` e `cps_node_revA.zip`. Os renders 3D (`_render_*.png`) também são anteriores à adição do `R31`.
- **Suposições de interface pendentes de confirmação:** `BMS_UV` *open-drain* ativo em nível baixo; encoder de saída `SPI4` a `3,3 V`; $I_{sat} \ge 1{,}8\text{ A}$ em `L1`; $C_L = 8\text{ pF}$ em `Y1`.
