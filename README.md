# CPS Joint Node — Repositório Unificado do Projeto

Pasta consolidada com o artigo IEEE, documentação técnica, hardware (rev A pós-SPICE), modelo formal UPPAAL, firmware de bancada para as duas `NUCLEO-H723ZG` e espaço reservado para slides.

- **Título do artigo:** *A Cyber-Physical Joint Node Architecture for Distributed Control of Lower-Limb Exoskeletons*
- **Autores:** Henrique Barros Simões (`hbsimoes@usp.br`), Leonardo Monteiro Mazzariol (`lmmazzariol@usp.br`), Arturo Forner-Cordero (`aforner@usp.br`) — USP / CTECVIDA (FAPESP `2024/01120-4` e `2025/20632-9`).

---

## Estrutura da Pasta

```text
CPS_Joint_Node/
├── paper/                         # Manuscrito IEEEtran, refs.bib e figs/
│   ├── Cyber-physical_system_v2.tex
│   ├── Cyber-physical_system_v2.pdf
│   ├── refs.bib
│   └── figs/                      # Figuras da placa, gráficos SPICE, netlists .cir e futuras medições
├── docs/                          # Histórico, decisões, pendências e hardware
│   ├── HISTORICO.md
│   ├── DECISOES.md
│   ├── PENDENCIAS.md
│   └── HARDWARE.md
├── hardware/                      # Hardware oficial rev A (pós-barômetro e pós-SPICE, 108 comp.)
│   ├── LEIAME.md
│   ├── kicad/
│   ├── easyeda/
│   └── cps_node_revA_*
├── hardware_archive/              # Snapshots antigos de 01/12/2026 (não usar para fabricação)
├── uppaal/                        # Modelo formal (Eqs. 5-8), consultas e relatório verifyta
│   ├── cps_joint_node.xml
│   ├── cps_joint_node.q
│   ├── run_verify.ps1
│   ├── verify_output.txt
│   └── README.md
├── firmware/                      # Bancada com 2x NUCLEO-H723ZG + coleta/gráfico em Python
│   ├── nucleo1_joint_node/        # Zephyr RTOS (nó DUT, 4 threads RM, DWT, SPI/ADC/FDCAN)
│   ├── nucleo2_jitter_logger/     # STM32Cube HAL (TIM2 Input Capture 200 MHz, CSV serial)
│   ├── scripts/                   # collect_jitter.py e plot_fig6_jitter.py
│   ├── data/                      # CSVs coletados na bancada
│   └── README.md                  # Ligação dos 3 jumpers e roteiro de testes
├── slides/                        # Apresentação do projeto
├── README.md                      # Este arquivo
└── GEMINI.md                      # Regras operacionais para agentes de IA
```

---

## Como Compilar o Artigo (`paper/`)

```powershell
cd paper
pdflatex -interaction=nonstopmode Cyber-physical_system_v2.tex
bibtex Cyber-physical_system_v2
pdflatex -interaction=nonstopmode Cyber-physical_system_v2.tex
pdflatex -interaction=nonstopmode Cyber-physical_system_v2.tex
```

---

## Como Rodar o UPPAAL (`uppaal/`) e os Firmwares (`firmware/`)

- **Verificação formal:** execute `powershell -ExecutionPolicy Bypass -File .\uppaal\run_verify.ps1` (detalhes em [uppaal/README.md](file:///c:/Users/henri/OneDrive/%C3%81rea%20de%20Trabalho/ctecvida/CPS_Joint_Node/uppaal/README.md)).
- **Bancada com 2× `NUCLEO-H723ZG`:** siga o guia de ligação dos 3 jumpers e gravação em [firmware/README.md](file:///c:/Users/henri/OneDrive/%C3%81rea%20de%20Trabalho/ctecvida/CPS_Joint_Node/firmware/README.md).
