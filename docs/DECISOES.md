# Decisões Técnicas do Projeto — CPS Joint Node

Registro consolidado das decisões extraídas das duas conversas do projeto e dos arquivos atuais do workspace.

---

## 1. Decisões Aceitas / Fechadas

| Tema | Decisão | Justificativa | Quem decidiu | Fonte |
|---|---|---|---|---|
| Enquadramento do artigo | Reenquadrar o artigo como **Sistemas Ciberfísicos (CPS)** (*human-in-the-loop*, 4 camadas e contrato temporal explícito) | O rascunho original parecia um artigo puramente de eletrônica embarcada; o enquadramento em CPS atende à disciplina e explicita por que atrasos de computação viram forças na junta humana | Autor (recomendado pelo assistente) | Conversa 1 |
| Formato, idioma e autoria | Formato **IEEE conference (`IEEEtran`)**, em **inglês**, autores: Henrique Barros Simões, Leonardo Monteiro Mazzariol e Arturo Forner-Cordero | Padrão da disciplina/publicação; note-se que no `.tex` atual Henrique aparece como 1º autor (divergência com o resumo inicial em que Mazzariol aparecia em 1º) | Autor | Conversa 1 / `Cyber-physical_system_v2.tex` |
| Seção de Resultados | Manter apenas o **protocolo de validação** (e subseção reservada para resultados preliminares), sem inventar medições | Não havia dados de bancada disponíveis | Autor | Conversa 1 |
| Topologia da rede backbone | Substituir "anel determinístico CAN FD" por **barramento CAN FD duplo independente** (canais A e B com transceptores/cabos separados, contador de sequência e heartbeat) | CAN é barramento multimestre por arbitragem, não anel como EtherCAT; dois canais toleram falha de cabo, conector ou transceptor (embora não cubram quadros semanticamente errados nem falta de autenticação) | Autor (recomendado pelo assistente) | Conversa 1 / `Cyber-physical_system_v2.tex` |
| Escalonamento *rate-monotonic* | Prioridades por período (Liu & Layland, $U \le 0{,}757$ para $n=4$): **troca com driver (1 kHz)** tem prioridade maior que a **malha de impedância (200 Hz)** | A tarefa de troca tem menor período (1 ms) e tempo curto de execução (cópia de quadro); corrige a inversão de prioridades do rascunho | Assistente (aprovado na estrutura v2) | Conversa 1 / `Cyber-physical_system_v2.tex` |
| Remoção de afirmações sem respaldo | Excluir *"free of backlash"*, *"immune to jitter"* e *"zero packet loss"* | Planetária 9:1 possui folga; CAN FD e firmware têm latência/jitter finitos e não garantem perda zero | Assistente (aprovado pelo autor na v2) | Conversa 1 |
| Definição de $\tau_{cmd}$ e padronização `CAN FD` | Explicitar $\tau_{cmd}$ na saída 9:1 ($i^* = \tau_{cmd}/(N k_t)$) atualizado a **200 Hz** (Fig. 1 corrigida) e substituir toda ocorrência de `FDCAN` por `CAN FD` no artigo | `CAN FD` é o protocolo (Bosch / ISO 11898-1:2015); `FDCAN` é apenas o nome do periférico da ST. Evita que a Fig. 1 sugira atualização de impedância a 1 kHz | Assistente (incorporado em `Cyber-physical_system_v2.tex`) | Conversa 1 / `Cyber-physical_system_v2.tex` |
| Lei de `SAFE-STOP` | **SAFE-STOP dependente da carga** (eq. 4): se carregado ($\sigma = 1$), segura $\theta_h$ com rigidez $K_s$ e amortecimento $B_s$ até $T_{hold}$; se descarregado ($\sigma = 0$), apenas amortece ($-B_s \dot{\theta}$); em desacordo entre fase e $|\tau_s| \ge \tau_{st}$, assume carregado | Amortecimento puro durante o apoio faria o joelho ceder com o peso do usuário | Assistente proposto → **Aceita pelo autor** (*"pode mudar"*) | Conversa 1 |
| Resultados preliminares (placeholders) | Manter subseção *Preliminary Results* (Seção VIII-A) com placeholders para Fig. 6 (jitter M1) e Fig. 7 (transparência M4), além de definir M4 | Deixar espaço estruturado caso os dados de bancada entrem antes da entrega | Autor (*"ok. coloque um placeholder"*) | Conversa 1 |
| Modelo formal da máquina de estados | Modelar a máquina de estados como rede de **autômatos temporizados no UPPAAL** com 4 propriedades TCTL (eqs. 5–8), totalmente autocontido | Torna verificáveis os requisitos de tempo real ($T_{hb} + T_c$, ausência de *deadlock*, etc.) sem acoplar o artigo a outros trabalhos | Autor (*"pode melhorar, então? Nada de conectar com artigo de redes de petri. deixe esse ensimesmado."*) | Conversa 1 |
| Cortes e reintegração de CPS em saúde | Remover Healthy Operator 4.0, gêmeo digital e frases genéricas; **manter CPS em saúde (`Khater2024`)** conectado a tempo real e segurança de dados/paciente | Eliminar enchimento preservando o enquadramento médico do exoesqueleto de reabilitação | Autor (*"tire o encher de linguiça, então."* → *"o CPS em saúde é importante!"*) | Conversa 1 |
| Arquitetura da placa rev A | PCB **82 × 62 mm, 2 camadas**, componentes só na face superior, **sem Molex** (`XT30` para 12–48 V, `JST GH 1,25 mm` com trava para sinais/CAN, `STDC14` para debug) | Atender restrição de camadas, evitar Molex e acomodar `STM32H723VET6`, `LSM6DSV32X`, 3× `MCP2562FD`, `LM5164` e `LD1117` | Autor (especificação) + Assistente (implementação) | Conversa 2 / `hardware_cps_node/LEIAME.md` |
| Formato do esquemático | Folha única **A3** como esquemático principal (com versão alternativa **A2**) | A folha A1 inicial deixava o texto pequeno; A3 coube em colunas com boa legibilidade | Autor (*"Uma A2 já vai ficar melhor. Depois tente A3"*) | Conversa 2 |
| Barômetro MEMS | Inclusão do **`LPS22DF`** (`U8`) no `I2C1` (`PB6`/`PB7`), endereço `0x5D` (`SA0 = 1`), `INT_DRDY → PB9`, reduzindo a folga mínima da placa para **0,127 mm** | Atender pedido de sensor de pressão aproveitando barramento livre e respeitando o *land pattern* da ST | Autor (*"inclua um sensor de pressão na placa"*) + Assistente (escolha do CI/pinagem) | Conversa 2 / `hardware_cps_node/LEIAME.md` |
| Ajustes pós-SPICE na placa | **Aplicados em 03/12/2026:** `R24`, `R26` 2 kΩ → **1,8 kΩ**; `C21` 1 µF → **4,7 µF**; inclusão de **`R31` = 0,47 Ω (0402)** em série; **`R6` mantido em 180 kΩ** | Eliminar saturação do ADC (`5,05 V → 3,19 V < VREF`) e amortecer ressonância de `+18,6 dB` no `VDDA` (cai para `+1,9 dB` nominal / `+3,1 dB` com *derating*); `R6 = 150 kΩ` só é necessário em 12 V | Autor (*"Sim, pode aplicar as mudanças."*) | Conversa 2 / `hardware_cps_node/LEIAME.md` |
| Fluxo para EasyEDA Pro | **Não gerar `.epro` manualmente**; exportar pacote KiCad completo (`hardware_cps_node/easyeda/`) para importação oficial no EasyEDA Pro | Formato `.epro` não tem especificação pública estável e geração manual arrisca erros silenciosos | Assistente (após pergunta do autor) | Conversa 2 |

---

## 2. Sugestões Apenas Propostas (Aguardando Decisão do Autor)

- **Não fresar a placa em CNC; fabricar comercialmente (JLCPCB/PCBWay):** placa tem folga mínima de `0,127 mm` (`LPS22DF`), MCU `LQFP-100` passo `0,5 mm`, sensores `LGA`/`HLGA` sem terminais (exigem refluxo) e vias não metalizadas em CNC. *(Conversa 1)*
- **Executar testes temporais (e até M3/M4) na placa de desenvolvimento `NUCLEO-H723ZG`:** usar a Nucleo + 2–3 breakouts `MCP2562FD` + adaptador `PCAN-USB FD` para gerar dados reais da Tabela I, M1 (Fig. 6), M2, M5 e tempo de M6 sem esperar fabricação da placa. *(Conversa 1)*
- **Remover a Seção VIII-A (*Preliminary Results*) se não houver tempo para medições:** deixa o artigo coerente apenas com o protocolo de validação. *(Conversa 1)*
- **Gerar arquivo `.xml` do modelo UPPAAL e rodá-lo no verificador:** hoje existe apenas a descrição formal no texto; falta o modelo executável para preencher as equações (5)–(8). *(Conversa 1)*
- **Adicionar subseção com a tabela de estimativa de taxas por camada:** tabela quantitativa elaborada na rodada final (ex.: impedância 200–400 Hz, passividade de Colgate & Schenkel 1997 a verificar no `scite.ai`). *(Conversa 1)*
- **Importar o pacote KiCad no EasyEDA Pro web e exportar o `.epro`:** assistente ofereceu executar via navegador com a conta do usuário logada. *(Conversa 2)*
- **Remover arquivos obsoletos da raiz:** `cps_node_revA.zip`, `cps_node-esquematico.pdf`, `cps_node_esquematico_A3.pdf` (e eventualmente `SistCiberfisicos_overleaf.zip`), pois são anteriores ao barômetro e ao SPICE. *(Conversa 2)*
- **Refinamentos opcionais de hardware:** compactar ~15 mm da placa movendo `XT30` e buck para a borda; refazer renders 3D incluindo o `R31`; reforçar `R23` (ou usar PTC) se o chicote de torque correr junto de cabos de 24/48 V; recolocar *Healthy Operator 4.0* se o autor julgar relevante. *(Conversas 1 e 2)*

---

## 3. Sugestões REJEITADAS pelo Autor (NÃO Reabrir)

1. **Aumentar a malha de controle de 200 Hz para 1 kHz**
   - *O que foi sugerido:* fundir a thread de controle (200 Hz) com a thread do driver (1 kHz) para eliminar o segurador de ordem zero de 5 ms e ampliar a rigidez estável renderizável.
   - *Decisão do autor:* **Rejeitada** (*"não mude o 2"*). A malha permanece em **200 Hz** (com discussão explícita na Seção IX sobre o compromisso de taxa).

2. **Redesenhar a placa de potência / hot-swap com diodos ideais e duas baterias em paralelo**
   - *O que foi sugerido:* substituir a sustentação capacitiva do *hot-swap* por duas baterias em paralelo com controlador *ideal-diode OR* (ex.: `LTC4357`).
   - *Decisão do autor:* **Rejeitada** (*"hot swap deve ficar"*). O *hot-swap* capacitivo permanece na arquitetura, limitado a `STANDBY` ou usuário sentado.

3. **Relacionar o artigo ao trabalho de redes de Petri aninhadas**
   - *O que foi sugerido:* reaproveitar a formulação de redes de Petri temporizadas/aninhadas de outro artigo do autor para modelar os estados do nó.
   - *Decisão do autor:* **Rejeitada** (*"Nada de conectar com artigo de redes de petri. deixe esse ensimesmado."*). A formalização no artigo usa **autômatos temporizados (UPPAAL)** e não menciona redes de Petri.
