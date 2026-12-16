# Nó CPS de junta — rev A

Placa de 82 × 62 mm, 2 camadas, FR-4 1,6 mm, cobre de 1 oz. Furos M3 nos cantos. Componentes só na face de cima.

## Blocos
| Bloco | Peças | Observação |
|---|---|---|
| Entrada | XT30PW-M, B1100 (proteção contra inversão), SMBJ58A, 47 µF/100 V | Aceita de 12 a 48 V nominais. O UVLO liga em ~9 V. |
| 5 V | LM5164 (6–100 V, 1 A, síncrono), 33 µH, ~300 kHz | Injeção de ripple tipo 3 (R6/C5/C6). O PGOOD vai para PE10. |
| 3,3 V | LD1117S33 (SOT-223) | VDDA/VREF+ filtrados por ferrite (FL1) + C21 4,7 µF com R31 0,47 Ω em série (amortecimento) + 2 × 100 nF. |
| MCU | STM32H723VET6, cristal de 25 MHz (HSE) | VCAP 2 × 2,2 µF (alimentação por LDO interno). |
| IMU | LSM6DSV32X no SPI1 | INT1 → PC4, INT2 → PC5. |
| CAN FD | 3 × MCP2562FD | FDCAN1 = driver local (J2); FDCAN2 = backbone A (J3/J4 entrada/saída); FDCAN3 = backbone B (J5/J6). |
| Encoder de saída | SPI4 com resistores série de 33 Ω (J7) | 3,3 V. |
| Torque | J8: 5 V, 3,3 V, AIN1, AIN2 | Divisor 1k/1,8k (0–5,05 V → 0–3,19 V) e clamp BAT54S. Para sinal de 0–3,3 V, não montar R24/R26. Tempo de amostragem do ADC: ≥ 25 µs a 16 bits, ≥ 8 µs a 12 bits. |
| BMS | J9, entrada de subtensão (PA2) | Pull-up de 10 k: espera saída open-drain ativa em nível baixo. |
| AUX | J10: I2C1 (PB6/PB7) e PB8 | |
| Barômetro | LPS22DF (U8) no I2C1, endereço 0x5D (SA0 = 1), INT_DRDY → PB9 | Perto da borda superior esquerda. Se a placa for para um gabinete, prever um furo de ventilação acima do sensor. |
| Debug | J11 STDC14 (ST-LINK V3 / J-Link) | SWD, SWO e VCP na USART1 (PA9/PA10). |
| ID do nó | DIP de 4 vias em PE0–PE3 | Habilitar os pull-ups internos. |

Conectores: JST GH 1,25 mm com trava (CAN = 3 vias: CANH, CANL, GND) e XT30 na alimentação. Nenhum conector Molex.
Terminação de 120 Ω: o JP1 (link local) vem fechado; o JP2 e o JP3 (backbones) vêm abertos e só são fechados nos nós das pontas.
Os pinos STBY dos transceptores têm pull-up: os transceptores ficam em standby até o firmware liberar.

## Pinagem do MCU
PD0/PD1 FDCAN1, PD3 STBY_L · PB12/PB13 FDCAN2, PD10 STBY_A · PD12/PD13 FDCAN3, PD11 STBY_B ·
PA4–PA7 SPI1 (IMU) · PE11–PE14 SPI4 (encoder) · PC0/PC1 AIN1/AIN2 · PA3 VSENSE (VIN/20,6) · PA2 BMS_UV ·
PE7/PE8 LEDs de status/falha · PE10 PGOOD_5V · PA9/PA10 USART1 · PA13/PA14/PB3 SWD/SWO · PB6/PB7 I2C1 · PB8 AUX · PB9 BARO_INT.

## Arquivos
- `kicad/`: projeto KiCad (`cps_node.kicad_pro`, `.kicad_sch` em A3, `.kicad_pcb`); `cps_node_A2_alternativo.kicad_sch` é o mesmo esquemático em A2.
- `cps_node_revA_gerbers.zip`: Gerbers + furação (Excellon) para o fabricante.
- `cps_node_revA_BOM.csv`, `cps_node_revA_posicao.csv`: lista de materiais e posição para montagem.
- `cps_node_revA_esquematico_A3.pdf` / `_A2.pdf`, `cps_node_revA_DRC.txt`.
- `cps_node_revA_cobre_topo.png` / `_fundo.png`: cobre das duas faces; `cps_node_revA_render_*.png`: render 3D.
- `spice_completo/`: simulações SPICE (mesmo conteúdo de `cps_node_revA_spice.zip`).

## Esquemático
Folha única A3 (principal) e uma versão A2 alternativa (PDF e .kicad_sch).

## Alterações após as simulações SPICE (03/12/2026)
- R24 e R26: 2 k → 1,8 k. Antes, uma entrada de 5,05 V virava 3,31 V no pino, acima da VREF+, e saturava o ADC.
- C21: 1 µF → 4,7 µF (X5R 0603), com o novo R31 de 0,47 Ω (0402) em série até o GND. A ressonância do filtro do VDDA caiu de +18,6 dB a 145 kHz para +1,9 dB.
- O R31 fica logo abaixo do canto inferior esquerdo do MCU.
- Para abrir espaço, as redes VSENSE, AIN1 e BMS_UV foram rerroteadas. O resto do roteamento não mudou.
- Total: 108 componentes.

## Render 3D
`cps_node_revA_render_*.png`: feito antes da inclusão do R31 (0402, ao lado do MCU), mas o resto é idêntico. Foi feito no Blender com os modelos da biblioteca do KiCad. XT30, indutor L1, botão SW1 e LPS22DF não têm modelo na biblioteca do KiCad 7 e aparecem como blocos com as dimensões reais.

## Estado e o que revisar antes de fabricar
- Folga mínima da placa: 0,127 mm, exigida pelo land pattern da ST para o LPS22DF. As classes de rede continuam com 0,15 mm.
- A conectividade do esquemático foi conferida contra a netlist. O DRC do KiCad está sem erros de cobre e sem itens desconectados; sobram 2 avisos de serigrafia.
- O roteamento foi feito automaticamente. Vale uma passada manual em três pontos: o laço do buck (U1/L1/C7/C8), os pares CAN (sem impedância controlada, o que é aceitável para trechos curtos) e a estética em volta do MCU.
- O esquemático é "por rótulos" (sem fios desenhados). Está correto, mas é feio de ler.
- O arquivo é do KiCad 7 e abre no 8 e no 9.
- Conferir o Isat do indutor (≥ 1,8 A) e o CL do cristal (os capacitores de 10 pF assumem CL de 8 pF).
- O ERC não foi rodado aqui (a CLI do KiCad 7 não tem ERC). Rode-o no KiCad antes de fechar.
