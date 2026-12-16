# Histórico do Projeto — CPS Joint Node

Linha do tempo reconstruída a partir das duas conversas originais do projeto e dos arquivos presentes no workspace local (`c:/Users/henri/OneDrive/Área de Trabalho/Projects AGY/Sist. Ciberfísicos`).

- **Conversa 1 — Artigo sobre sistemas ciberfísicos:** https://claude.ai/share/d56cc912-9845-4373-82cc-e21bfa2f090a
- **Conversa 2 — Placa de dois lados sem molex:** https://claude.ai/share/9d234064-f0e2-4007-9bd3-c0095efa621d

> Nota: quando há divergência entre o relato das conversas e o estado atual dos arquivos, prevalece o arquivo mais recente e a diferença fica registrada aqui.

---

## Parte 1 — Conversa 1: Evolução do Artigo IEEE

### 1. Diagnóstico do rascunho inicial
- O rascunho original já descrevia um nó por junta com STM32 + Zephyr, malha de 200 Hz, comunicação CAN FD a 1 kHz com drivers CubeMars AK/AKE, sensores locais (IMU, encoder, torque), "barramento em anel" e Power Board com BMS e *hot-swap*.
- Problemas identificados na revisão inicial:
  1. Ausência de enquadramento como Sistemas Ciberfísicos (CPS): apenas 4 referências, nenhuma sobre CPS (faltavam Lee 2008, Schirner et al. 2013 e separação entre camada física, de rede e de computação).
  2. "Anel determinístico" sobre CAN FD tecnicamente frágil (o texto descrevia comportamento típico de EtherCAT ou anel redundante, não de CAN multimestre).
  3. Inversão aparente de prioridades: a thread de controle (200 Hz) tinha prioridade maior que a comunicação com o driver (1 kHz), além de 200 Hz ser baixa em comparação com a faixa típica de 500 Hz–1 kHz para impedância.
  4. Afirmações sem respaldo técnico: *"free of backlash"* (há folga na redução planetária 9:1), *"immune to jitter"* e *"zero packet loss"*.
  5. Seção de Resultados vazia.

### 2. Definição da estrutura e primeira versão completa (`v2`)
- Decisões de estrutura definidas com o autor:
  - Reenquadrar o texto como artigo de CPS (*human-in-the-loop*, camadas e contrato temporal).
  - Seção de resultados contendo apenas o protocolo de validação (sem dados de bancada disponíveis).
  - Substituir o "anel determinístico" por barramento CAN FD duplo independente.
  - Idioma inglês em formato IEEE (`IEEEtran`), com autoria de Henrique, Leonardo Mazzariol e Arturo Forner-Cordero.
- Resultado gerado: `Cyber-physical_system_v2.tex` (6 páginas, 3 figuras em TikZ, 25 referências verificadas no `scite.ai` sem retratações).
- Principais acréscimos estruturais dessa versão:
  - Máquina de estados (`INIT`, `STANDBY`, `ACTIVE`, `DEGRADED`, `SAFE-STOP`, `FAULT`), inicialmente com amortecimento puro no `SAFE-STOP`.
  - Escalonamento *rate-monotonic* (condição de Liu & Layland), colocando a troca com o driver a 1 kHz acima da malha de controle a 200 Hz.
  - Equação de capacitância para *hot-swap*, concluindo que a troca de bateria não se sustenta durante a marcha e deve ocorrer em `STANDBY` ou com o usuário sentado.
  - Remoção de *"free of backlash"* e *"zero packet loss"*; explicitação dos limites da redundância de canal (não protege contra quadros semanticamente errados de um nó defeituoso).
  - Separação das referências para `refs.bib`.

### 3. Rodada de revisão crítica e formalização (7 páginas, 24 referências)
Após a pergunta *"tem alguma coisa que vc faria diferente?"*, foram propostas 6 mudanças, com os seguintes desdobramentos:
- **SAFE-STOP dependente da carga (aceita):** a lei de `SAFE-STOP` passou a ser por partes: mantém a posição ($\theta_h$) com rigidez $K_s$ e amortecimento $B_s$ quando o joelho está carregado ($\sigma = 1$), e aplica apenas amortecimento quando descarregado ($\sigma = 0$), assumindo o caso carregado quando fase de marcha e $|\tau_s| \ge \tau_{st}$ discordam, com tempo máximo térmico $T_{hold}$.
- **Aumento da malha para 1 kHz (rejeitada):** o autor manteve a malha de controle em 200 Hz (*"não mude o 2"*).
- **Resultados preliminares com placeholders (aceita):** criação da subseção *Preliminary Results* (então Seção VII-A, atualmente VIII-A) com caixas reservadas para histograma de jitter (M1, Fig. 6) e transparência de torque (M4, Fig. 7), além da inclusão da métrica M4.
- **Modelo formal em autômatos temporizados no UPPAAL (aceita com restrição):** adição da subseção *Formal Model and Verification* com rede de autômatos temporizados e 4 propriedades TCTL (eqs. 5–8), mantendo o artigo completamente independente (sem menção a redes de Petri aninhadas). O arquivo `.xml` do UPPAAL ainda não foi gerado.
- **Redesenho do hot-swap com ideal-diode OR / LTC4357 (rejeitada):** mantido o esquema capacitivo original (*"hot swap deve ficar"*).
- **Corte de preenchimento (aceita com ressalva):** removidos Healthy Operator 4.0, trechos de gêmeo digital, frase genérica sobre revisões de hardware e revisão de CPS em saúde. Em seguida, a pedido do autor (*"o CPS em saúde é importante!"*), `Khater2024` foi reintegrado com argumento técnico ligando tempo real e segurança de dados à segurança do paciente (Seções II-A e Discussão).

### 4. Pacote Overleaf e testes pela extensão do Chrome (01/12/2026)
- Criado `SistCiberfisicos_overleaf.zip` (contendo `main.tex`, `refs.bib` e `IEEEtran.cls`).
- O assistente conectou-se ao projeto no Overleaf pela extensão do Chrome e inseriu, a pedido do usuário para teste, a frase `"Editei com o Claude."` no arquivo local e no Overleaf, e posteriormente `"O Henrique vai conseguir."` apenas no Overleaf, recompilando lá.

### 5. Integração pós-SPICE e revisão no estilo Mazzariol 1.0 (04/12/2026)
- Com a disponibilização da pasta `hardware_cps_node/`, o artigo foi atualizado para **9 páginas** e **25 referências** (adição de `ngspice`), incorporando:
  - **Seção IV-D (`Node Board`):** especificação da placa (82 × 62 mm, 2 camadas, `STM32H723VET6`, `LM5164`, `LD1117`, filtro `VDDA`, 3× `MCP2562FD`, divisor de torque, entrada `BMS_UV`) e inclusão da Fig. 3 comparando placa inicial (104 componentes) × revisada (108 componentes).
  - **Seção VII (`Circuit-Level Verification of the Node Board`):** método, limitações (modelos comportamentais, sem parasitas de layout), Tabela II (5 blocos simulados), Tabela III (mudanças `R24`/`R26`, `C21`, `R31` e `LPS22DF`) e Fig. 5 (curvas de entrada do torque e transferência do filtro `VDDA`, geradas a partir dos netlists copiados para `figs/`).
  - **Amarração CPS:** explicação de como o corte no ADC e a ressonância de `+18,6 dB` no `VDDA` afetam $\tau_s$ (métrica M3 e lei de `SAFE-STOP`), impacto do tempo mínimo de amostragem de 25 µs em $C_i$ (Tabela I) e confirmação dos 27 ms de sustentação a 2 W reforçando a necessidade do buffer na placa de potência.
  - **Observação de compromisso no filtro `VDDA`:** registro no texto de que `R31` (0,47 Ω) reduz a atenuação acima de ~400 kHz (`-54 dB` → `-38 dB` a 3 MHz), mantendo quase inalterada a atenuação em 300 kHz (`-10,3 dB` → `-11,7 dB`).
  - **Revisão no estilo Mazzariol 1.0:** ajuste do resumo e correção de afirmação sobre o efeito do ADC saturado (não inverte o limiar de carga $\tau_{st}$, mas enviesa M3 em alto torque).
- Cópia dos 5 netlists de comparação (`ac_ini.cir`, `ac_rev.cir`, `ac_revd.cir`, `dc_2k.cir`, `dc_1.8k.cir`) para `figs/`.

### 6. Esclarecimentos de bancada, ajustes de figuras e rodada final
- Explicação detalhada sobre como medir Figs. 6 e 7, recomendação de **não fresar a placa em CNC** (folga de 0,127 mm, LQFP-100 passo 0,5 mm, LGA sem terminais, vias não metalizadas) e alternativa usando placa de desenvolvimento `NUCLEO-H723ZG` + transceptores `MCP2562FD` avulsos.
- Ajustes visuais nas figuras TikZ/LaTeX aplicados no Overleaf e na pasta local:
  - Fig. 2: espaçamento horizontal entre nós e quebra de linha em `Driver + QDD`.
  - Fig. 3: convertida em `figure*` ocupando a largura total da página.
  - Fig. 4: rótulos reduzidos e paralelos (`sloped`), com `"self-test"` mantido na horizontal à direita da seta.
- Rodada final (sem gravação direta na pasta nem no Overleaf durante aquela sessão, mas presente no `Cyber-physical_system_v2.tex` atual — `[INFERÊNCIA]` aplicada pelo usuário ou em sincronização posterior):
  - Definição explícita de $\tau_{cmd}$ (torque na saída da redução 9:1) e $i^* = \tau_{cmd}/(N k_t)$ após eq. (1); correção do rótulo da Fig. 1 para `200 Hz`.
  - Tabela estimativa de taxas por camada (física, atuação, nó, sensores, supervisório, backbone), não incorporada ao `.tex`.
  - Padronização terminológica: `FDCAN` substituído por `CAN FD` em todo o texto e na Fig. 2.
  - Correção de conexões/cruzamentos das linhas na Fig. 2 (taps até os barramentos A/B com pontos de junção e lacunas nos cruzamentos).
  - Matriz completa de testes executáveis na `NUCLEO-H723ZG` vs testes que exigem a placa revisada ou motor/sensor.

---

## Parte 2 — Conversa 2: Projeto da Placa e Simulação SPICE

### 1. Primeira versão da placa rev A (01/12/2026)
- Projeto gerado em KiCad 7 a partir das especificações do artigo: **82 × 62 mm**, 2 camadas, componentes apenas na face superior, sem conectores Molex (`XT30`, `JST GH 1,25 mm`, `STDC14`).
- Núcleo: `STM32H723VET6`, `LSM6DSV32X` (SPI1), 3× `MCP2562FD` (link local + backbones A e B), `LM5164` (5 V), `LD1117` (3,3 V), DIP de 4 vias (`PE0–PE3`), encoder SPI4, 2 entradas de torque 0–5 V, entrada `BMS_UV` (`PA2`), I2C auxiliar (`J10`).
- Roteamento feito por roteador próprio escrito pelo assistente (por falta de permissão para executar o `Freerouting`).
- Conectividade validada por comparação contra netlist (384 nós, 0 divergências); DRC sem erros de cobre e com 2 avisos de serigrafia; **104 componentes** (snapshot preservado em `cps_node_revA.zip` na raiz).

### 2. Reorganização do esquemático (01/12/2026)
- O esquemático inicial em folha A1 deixou o texto pequeno; após tentativa em A2 e A3, foi reorganizado em colunas (*skyline*) em folha única **A3** (principal) e **A2** (alternativa). Conectividade religada sem alterações na PCB (nota: na conversa consta "108 de 108 footprints ligados" nesse ponto, embora a BOM sem barômetro tivesse 104 componentes — ver inconsistência em `PENDENCIAS.md` / `HARDWARE.md`).

### 3. Inclusão do barômetro `LPS22DF` e renders 3D (01/12/2026)
- Adicionado o barômetro MEMS `LPS22DF` (`U8`) no barramento `I2C1` (`PB6`/`PB7`), interrupção `INT_DRDY → PB9`, `SA0` ligado a `+3V3` (endereço `0x5D`) por restrição de espaço do *land pattern*.
- Folga mínima da placa reduzida para **0,127 mm** para atender ao *land pattern* da ST (demais classes mantidas em 0,15 mm).
- Gerados renders 3D no Blender (vistas isométrica e superior) com biblioteca 3D do KiCad e blocos dimensionais substitutos para `XT30`, `L1`, `SW1` e `LPS22DF`.
- Resultado: **107 componentes**, 0 erros de cobre, 3 avisos de serigrafia.

### 4. Simulação SPICE em 5 blocos no `ngspice 42` (03/12/2026)
- Simulados 5 blocos com modelos comportamentais baseados em datasheets (sem parasitas de layout e sem dispositivos digitais):
  1. **Buck `LM5164`:** regulou 5,03–5,06 V para 12–48 V; `R6 = 180 kΩ` passa a 12 V com pouca folga de ripple no `FB` (16,2 mV vs ~20 mV típico), recomendando trocar `R6` para 150 kΩ apenas se operar em 12 V.
  2. **Entrada e proteção:** *inrush* de 120 A / 50 µs ($I^2 t = 0{,}19\text{ A}^2\text{s}$) seguro para `B1100`; surto de 80 V por 2 ms absorve 0,50 J na `SMBJ58A` (próximo do limite → grampeamento de regeneração deve estar na placa de potência); sustentação de **27 ms a 2 W** (13,5 ms a 4 W).
  3. **LDO 3,3 V e filtro `VDDA`:** 3,291 V estável (dissipação de até 0,53 W a 300 mA), mas **ressonância de `+18,6 dB` a 145 kHz** no filtro `FL1` + `C21` (1 µF).
  4. **Entrada analógica de torque + ADC:** **saturação** acima de `VREF+ ≈ 3,29 V` com divisor 1k/2k (`5,05 V → 3,31 V`); erro de até **25 LSB** (16 bits) por compartilhamento de carga com `C_ADC = 4 pF` se tempo de amostragem for curto; `R23` (0603) excede 0,1 W se o cabo encostar em tensão > ~14 V.
  5. **Barramento CAN FD:** olho aberto até 8 Mbit/s em 2,8 m / 7 nós com as duas terminações fechadas; perda severa de margem sem terminação.

### 5. Aplicação das correções pós-SPICE e padronização (03–04/12/2026)
- Mudanças aplicadas na placa (03/12/2026):
  - `R24`, `R26`: 2 kΩ → **1,8 kΩ** (`5,05 V → 3,19 V`).
  - `C21`: 1 µF → **4,7 µF** (X5R 0603) + novo **`R31` de 0,47 Ω** (0402) em série com o GND (ressonância cai para `+1,9 dB` a 56,9 kHz, ou `+3,1 dB` com *derating* DC para ~3,0 µF).
  - Rerroteamento local de `VSENSE`, `AIN1` e `BMS_UV`; total de **108 componentes**; DRC com 0 erros de cobre e **5 avisos de serigrafia** (`silk_overlap`).
- Em 04/12/2026, o pacote completo foi gravado e padronizado em `hardware_cps_node/` para não colidir com os arquivos antigos de 01/12 na raiz.

### 6. Pacote de importação para EasyEDA Pro (04/12/2026)
- Gerado `hardware_cps_node/easyeda/` com projeto completo autocontido (27 símbolos, 32 footprints), zip alternativo só da PCB e `LEIAME_EasyEDA.md`.
- Recomendação explícita contra gerar `.epro` manualmente por engenharia reversa; o fluxo recomendado é importar o pacote KiCad no EasyEDA Pro, reconfigurar regras e planos de GND, rodar DRC e exportar `.epro`.

---

## Parte 3 — Estado Atual do Workspace (11/12/2026)

- O artigo local `Cyber-physical_system_v2.tex` já incorpora os e-mails de todos os autores (com Henrique em 1º autor), todas as revisões da Conversa 1 (inclusive a rodada final em inglês com remoção de `FDCAN`, definição de $\tau_{cmd}$ e correção da Fig. 2) e está sem as frases de teste do Overleaf.
- O hardware atualizado pós-SPICE está consolidado em `hardware_cps_node/`, enquanto arquivos antigos de 01/12/2026 permanecem na raiz sem serem apagados.
