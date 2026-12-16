# Regras e Contexto do Projeto para Agentes (`GEMINI.md`)

Este arquivo define as diretrizes operacionais obrigatórias para qualquer agente de IA que atue no repositório do projeto **CPS Joint Node** (`Sist. Ciberfísicos`).

---

## 1. Fonte da Verdade e Integridade de Arquivos

1. **Pasta local como referência:** o diretório local é a fonte da verdade do projeto, salvo indicação explícita do usuário. A cópia do Overleaf diverge (contém frases de teste antigas e está defasada em relação ao `.tex` local).
2. **Arquivos recentes prevalecem sobre o histórico:** quando houver divergência entre os arquivos atuais do workspace e o relato das conversas antigas, prevalece o arquivo mais recente; registre a divergência de forma explícita.
3. **Hardware oficial:** os arquivos atualizados da placa (rev A pós-barômetro e pós-SPICE, 108 componentes) estão exclusivamente em `hardware_cps_node/`. Não use `cps_node_revA.zip`, `cps_node-esquematico.pdf` ou `cps_node_esquematico_A3.pdf` da raiz como referência atual — eles são da versão inicial de 01/12/2026.
4. **Regra de modificação:** nunca sobrescreva, edite ou apague arquivos existentes sem autorização expressa do usuário (ou sem apresentar o *diff* proposto e aguardar aprovação, quando aplicável).

---

## 2. Decisões Fechadas (NÃO Reabrir)

Consulte [docs/DECISOES.md](file:///c:/Users/henri/OneDrive/%C3%81rea%20de%20Trabalho/Projects%20AGY/Sist.%20Ciberf%C3%ADsicos/docs/DECISOES.md) para detalhes. As decisões abaixo foram rejeitadas ou encerradas pelo autor e **não devem ser propostas novamente**:

- **Malha de controle em 200 Hz:** não propor elevar a malha de impedância de 200 Hz para 1 kHz. A separação entre troca local (1 kHz) e controle (200 Hz) é decisão fechada.
- **Hot-swap capacitivo:** não propor redesenhar a placa de potência com duas baterias em paralelo e *ideal-diode OR* (ex.: `LTC4357`). O *hot-swap* capacitivo atual permanece (restrito a `STANDBY` ou usuário sentado).
- **Sem redes de Petri:** não conectar este artigo ao trabalho do autor sobre redes de Petri aninhadas. A formalização da máquina de estados permanece em autômatos temporizados (UPPAAL), mantendo o artigo autocontido.
- **CPS em saúde mantido:** preservar a contextualização como CPS médico/reabilitação (`Khater2024`) nas Seções II-A e IX.
- **Terminologia CAN FD:** usar sempre `CAN FD` no texto e nas figuras do artigo (não usar `FDCAN`, que é apenas o nome do periférico da ST).
- **Hardware rev A:** `R24`/`R26 = 1,8 kΩ`, `C21 = 4,7 µF`, `R31 = 0,47 Ω` e `LPS22DF` (`0x5D`) estão fechados na rev A; `R6` permanece em `180 kΩ` (alteração para `150 kΩ` só se aplica a operação em 12 V). Não gerar `.epro` manualmente; usar importação oficial no EasyEDA Pro.

---

## 3. Diretrizes de Estilo do Artigo IEEE

- **Idioma e classe:** inglês técnico sóbrio, direto e sem enchimento, usando `\documentclass[conference]{IEEEtran}` e `\bibliographystyle{IEEEtran}` em `refs.bib`.
- **Rigor técnico sem superlativos:** nunca usar afirmações não demonstradas como *"free of backlash"*, *"zero packet loss"* ou *"immune to jitter"*. Sempre explicitar limites físicos e de cobertura de falhas (ex.: redundância A/B não cobre erro semântico nem falta de autenticação; UPPAAL verifica lógica/tempos, não a dinâmica da junta; SPICE usa modelos comportamentais sem parasitas).
- **Convenção IEEE de equações:** referenciar equações no corpo do texto com `(\ref{...})` (e `Equation (\ref{...})` apenas no início de frase). Manter numeração somente em equações referenciadas.
- **Marcadores de pendência:** usar `\tbd{...}` para valores ainda não medidos ou definidos. **Nunca inventar ou estimar dados de bancada**, tempos de execução $C_i$ ou resultados do UPPAAL.
- **Referências bibliográficas:** validar novas citações (ex.: via DOI / `scite.ai`) antes de inserir em `refs.bib`, sinalizando claramente se alguma fonte não pôde ser lida integralmente.

---

## 4. Comunicação e Rigor em Português

- **Idioma de interação:** comunicar-se com o usuário em português técnico padrão, direto e objetivo (o texto do artigo permanece em inglês).
- **Proibição lexical:** **nunca** usar *"crashar"*, *"crashou"* ou qualquer derivado em português. Usar sempre *"travou"* ou *"o programa 'crashed'"*.
- **Separação entre fato e dedução:** toda afirmação documental deve originar-se diretamente dos arquivos do workspace ou das conversas registradas. Qualquer dedução deve ser explicitamente marcada como `[INFERÊNCIA]`.
