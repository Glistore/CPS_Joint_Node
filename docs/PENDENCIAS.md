# Pendências do Projeto — CPS Joint Node

Itens em aberto levantados nas conversas originais e na inspeção dos arquivos atuais (`Cyber-physical_system_v2.tex`, `refs.bib` e `hardware_cps_node/`).

---

## Prioridade Alta

### 1. Definir estratégia para os resultados de bancada (Seção VIII-A / Figs. 6–7)
- **O que falta:** decidir entre (a) coletar medições reais com a placa de desenvolvimento `NUCLEO-H723ZG` + transceptores `MCP2562FD` avulsos (e motor/sensor de torque, se disponíveis), (b) fabricar comercialmente a PCB rev A antes das medições, ou (c) remover a subseção VIII-A (*Preliminary Results*) deixando o artigo apenas com o protocolo de validação.
- **Dependências:** prazo da disciplina, disponibilidade da `NUCLEO-H723ZG`, analisador lógico, adaptador USB–CAN FD (`PCAN-USB FD` ou segunda Nucleo) e bancada com motor CubeMars AKE + sensor de torque.
- **Arquivos:** [Cyber-physical_system_v2.tex](file:///c:/Users/henri/OneDrive/%C3%81rea%20de%20Trabalho/Projects%20AGY/Sist.%20Ciberf%C3%ADsicos/Cyber-physical_system_v2.tex#L460-L480).

### 2. Confirmar protocolo CAN dos drivers CubeMars
- **O que falta:** verificar na documentação/bancada dos motores CubeMars série AK e da *Driver Board V3.0* se eles operam nativamente em **CAN FD** ou apenas em **CAN 2.0 clássico (1 Mbit/s)**.
- **Impacto:** o artigo afirma que o link local com o driver opera em CAN FD a 1 kHz; caso o driver use CAN 2.0 clássico, o texto, as figuras (Figs. 1 e 2) e a configuração do `FDCAN1` no firmware precisam refletir isso.
- **Dependências:** datasheet/manual dos atuadores CubeMars disponíveis no laboratório.

### 3. Preencher marcadores `\tbd{...}` no artigo LaTeX
Lista completa dos marcadores pendentes encontrados em [Cyber-physical_system_v2.tex](file:///c:/Users/henri/OneDrive/%C3%81rea%20de%20Trabalho/Projects%20AGY/Sist.%20Ciberf%C3%ADsicos/Cyber-physical_system_v2.tex):
- **Linha 206 (Seção IV-C):** taxas de amostragem do IMU (`LSM6DSV32X`) e do sensor de torque ($\ge 200\text{ Hz}$; pelo SPICE, o ADC exige tempo de amostragem $\ge 25\;\mu\text{s}$ a 16 bits ou $\ge 8\;\mu\text{s}$ a 12 bits).
- **Linhas 254–257 (Tabela I — `tab:tasks`):** piores tempos de execução $C_i$ ($\mu\text{s}$) das 4 tarefas, além de $T_2$ (`<= 5` ms) e $T_4$ (período da tarefa de backbone). *Depende de:* medições no STM32H723 (ex.: via contador DWT na `NUCLEO-H723ZG`).
- **Linha 282 (Seção V-B):** valores numéricos de $\tau_{st}$, $K_s$, $B_s$ e $T_{hold}$ da lei de `SAFE-STOP`. *Depende de:* sintonia e limites térmicos do motor CubeMars.
- **Linha 310 (Seção V-B):** valor de *timeout* de *heartbeat* $T_{hb}$ (a justificar por análise de duração crítica de falha).
- **Linha 329 (Seção V-C):** resultados da verificação no UPPAAL das propriedades (5)–(8). *Depende de:* criação do modelo `.xml` no UPPAAL com $C_i$ e $T_{hb}$.
- **Linha 355 (Seção VI-C):** valores de $V_0$, $V_{min}$ e $t_{sw}$ da placa de potência para o *hot-swap*. *Depende de:* especificação/medição da placa de potência e BMS.
- **Linhas 432, 434 e 449–452 (Seção VIII / Tabela IV — `tab:kpi`):** número de ciclos $N$ (M1/M2), frequências de referência (M3) e critérios de aceitação de M1, M3 e M4.
- **Linhas 464–478 (Seção VIII-A / Figs. 6 e 7):** valores medidos de $\max|J_k|$, carga do barramento (`y %`), torque residual (RMS/pico), diferença RMS $\hat{\tau}_m - \tau_s$, interpretação textual e arquivos de gráficos reais substituindo os `\fbox`. *Depende de:* item 1.

### 4. Sincronizar ou congelar a versão do Overleaf
- **O que falta:** a cópia do Overleaf ficou dessincronizada em relação à pasta local (possui as duas frases de teste `"Editei com o Claude."` e `"O Henrique vai conseguir."` antes da Introdução e está desatualizada quanto à rodada final da Conversa 1); o arquivo `SistCiberfisicos_overleaf.zip` na raiz é um *snapshot* antigo de 01/12/2026 (pré-SPICE).
- **Ação:** enviar o `Cyber-physical_system_v2.tex`, `refs.bib` e `figs/*.png` locais para o Overleaf (ou exportar novo `.zip`) assim que as decisões acima forem tomadas.

---

## Prioridade Média

### 5. Construir e verificar o modelo formal no UPPAAL
- **O que falta:** gerar o arquivo `.xml` com os autômatos descritos na Seção V-C e executar as consultas TCTL (5)–(8).
- **Dependências:** valores de $C_i$ (Tabela I) e $T_{hb}$; definição do ponto de inconsistência textual na Seção V-C (ver item 7).

### 6. Auditar referências bibliográficas com ressalvas
- **`Behrmann2004`:** o assistente relatou na Conversa 1 não ter conseguido confirmar as páginas `200--236` via `scite.ai`.
- **`Rupal2017`:** título completado de memória pelo assistente durante a Conversa 1 (embora possua DOI em `refs.bib`, vale conferência direta).
- **`Lee2008`, `Schirner2013`, `Williams2025`:** apenas os resumos estavam acessíveis ao assistente na verificação inicial.
- **`ngspice`:** citação adicionada de memória (URL e ano `2024`).

### 7. Corrigir pequenas inconsistências editoriais no `.tex` (mediante aprovação de diff)
- **Contagem de autômatos na Seção V-C (`Cyber-physical_system_v2.tex`, L315–322):** o texto afirma *"comprises four automata:"*, mas a lista seguinte enumera 5 instâncias em 4 tópicos (*Node*, *ChannelA* e *ChannelB*, *Monitor*, *Control*) e a linha 322 introduz o observador como *"A fifth, observer automaton"*.
- **Avisos menores de diagramação:** 4 ocorrências de `Underfull \hbox` apontadas pelo `pdflatex` (nota de rodapé L47, item *Segment orientation* L204–205 e referência à Tabela III em L402–403) e equalização manual das duas colunas na página 9 antes da versão final (*camera-ready*).

### 8. Checklist pré-fabricação da placa rev A (`hardware_cps_node/`)
Antes de enviar `hardware_cps_node/cps_node_revA_gerbers.zip` para fabricante comercial (JLCPCB/PCBWay):
1. **Não fresar em CNC** (folga de 0,127 mm no `LPS22DF`, LQFP-100 0,5 mm, LGA/HLGA sem terminais, vias não metalizadas).
2. Rodar **ERC** no esquemático dentro do KiCad 7/8/9 (a CLI do KiCad 7 não executou ERC).
3. Revisar manualmente o roteamento automático em 3 pontos: laço de chaveamento do buck (`U1`/`L1`/`C7`/`C8`), pares diferenciais CAN e região ao redor do MCU.
4. Confirmar na BOM/especificação dos componentes:
   - Indutor `L1` (`SRN8040TA-330M`): $I_{sat} \ge 1{,}8\text{ A}$.
   - Cristal `Y1` (`25 MHz`): capacitância de carga $C_L = 8\text{ pF}$ (compatível com `C24`/`C25` de `10 pF`).
   - `LM5164`: confirmar modo de emulação de diodo em carga leve no datasheet.
   - Tensão do barramento: se operar em **12 V** nominais, trocar `R6` de `180 kΩ` para `150 kΩ`; para **24–48 V**, manter `180 kΩ`.
5. Validar na integração com a placa de potência e sensores externos:
   - Sinal `BMS_UV` ativo em nível baixo com coletor/dreno aberto (*open-drain*).
   - Encoder de saída em `SPI4` operando em **3,3 V**.
   - Se o módulo de torque entregar **0–3,3 V** em vez de 0–5 V, deixar `R24`/`R26` não montados (DNP).
   - Se o chicote do torque correr junto da alimentação 24/48 V, proteger contra curto (pois `R23` 0603 ultrapassa 0,1 W acima de ~14 V).
   - Garantir **grampeamento de regeneração** (chopper/BMS) e **buffer capacitivo de *hot-swap*** na placa de potência (a placa do nó sustenta apenas 27 ms a 2 W e limita a energia da TVS `SMBJ58A` a surtos curtos).

---

## Prioridade Baixa

### 9. Limpeza de arquivos antigos/duplicados na raiz
- Avaliar remoção (após confirmação do autor) de `cps_node_revA.zip`, `cps_node-esquematico.pdf`, `cps_node_esquematico_A3.pdf` (todos da versão inicial de 01/12/2026), `SistCiberfisicos_overleaf.zip` (01/12/2026), `SistCiberfisicos.zip` (snapshot compactado da pasta) e da subpasta vazia `SistCiberfisicos/`.

### 10. Importação e validação no EasyEDA Pro
- Testar a importação de `hardware_cps_node/easyeda/cps_node_revA_easyeda_projeto.zip` no EasyEDA Pro (não testada ainda).
- Reconfigurar manualmente as regras de projeto (folga 0,15 mm; 0,127 mm no `U8`; 0,4 mm / 0,8 mm em `VIN`/`VIN_RAW`; via 0,6/0,3 mm), reconstruir os planos de GND, rodar DRC, associar códigos LCSC (se houver montagem JLCPCB) e exportar `.epro`.

### 11. Atualizações opcionais de documentação e figuras
- Corrigir `hardware_cps_node/LEIAME.md` (mediante aprovação de diff) para refletir os **5 avisos de serigrafia** do arquivo `cps_node_revA_DRC.txt` (em vez de "2 avisos") e esclarecer que `spice_completo/` está dentro de `cps_node_revA_spice.zip` / `cps_node_revA.zip` e não solto no diretório.
- Decidir se vale gerar novos renders 3D incluindo o resistor `R31` (0402) — os renders atuais (`cps_node_revA_render_topo.png` e `_iso.png`) foram feitos antes do `R31`.
- Decidir se vale incluir a tabela estimativa de taxas por camada no artigo (verificando Colgate & Schenkel, 1997 no `scite.ai`).
