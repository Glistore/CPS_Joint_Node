# Modelo Formal UPPAAL — CPS Joint Node

Implementação executável da rede de autômatos temporizados descrita na **Seção V-C** (Fig. 4 e Eqs. 5–8) de [Cyber-physical_system_v2.tex](file:///c:/Users/henri/OneDrive/%C3%81rea%20de%20Trabalho/Projects%20AGY/Sist.%20Ciberf%C3%ADsicos/Cyber-physical_system_v2.tex#L312-L331).

---

## 1. Arquivos desta Pasta

- `cps_joint_node.xml` — Modelo UPPAAL 5.0 (6 autômatos + consultas embarcadas para abrir direto na GUI).
- `cps_joint_node.q` — Arquivo de consultas TCTL para execução via linha de comando (`verifyta.exe`).
- `run_verify.ps1` — Script PowerShell para ativar a chave acadêmica (se necessário) e executar a verificação salvando `verify_output.txt`.

---

## 2. Instalação e Licença Acadêmica do UPPAAL 5.0

- **Local da instalação:** `%LOCALAPPDATA%\Programs\uppaal-5.0.0` (`C:\Users\henri\AppData\Local\Programs\uppaal-5.0.0`).
- **Interface gráfica (GUI):** requer Java 17+ (`uppaal.exe` / `uppaal.jar`).
- **Verificador CLI (`verifyta.exe`):** binário nativo (não precisa de Java), exige apenas chave de licença acadêmica gratuita.

### Como obter e ativar a licença acadêmica gratuita
1. Acesse https://uppaal.veriaal.dk/academic.html e preencha o cadastro acadêmico (ex.: com `hbsimoes@usp.br`).
2. Copie a chave recebida por e-mail e rode na raiz do projeto:
   ```powershell
   .\uppaal\run_verify.ps1 -Key "SUA_CHAVE_AQUI"
   ```
   *(Isso registra um lease offline de 336 horas / 14 dias e já executa todas as consultas.)*
3. Nas execuções seguintes, basta rodar:
   ```powershell
   .\uppaal\run_verify.ps1
   ```

---

## 3. Parâmetros e Estrutura do Modelo

**Escala temporal:** `1 unidade = 1 µs`.

| Parâmetro | Valor atual | Significado | Observação |
|---|---:|---|---|
| `T_C` | `5000` (5 ms) | Período da malha de controle (`200 Hz`) | Fixo conforme Seção III-A |
| `T_H` | `10000` (10 ms) | Período de *heartbeat* dos canais A e B | `100 Hz` |
| `T_HB` | `30000` (30 ms) | *Timeout* de perda de canal | Provisório (a definir na linha 310 do `.tex`) |
| `C_EXEC` | `0` µs | Limite de atraso de execução por transição | Idealizado; atualizar após medir $C_i$ na `NUCLEO-H723ZG` |

### Autômatos do sistema (`6` instâncias)
1. **`Node`**: implementa `Init`, `Standby`, `Active`, `Degraded`, `SafeStop` (via local *committed* `EnterSafeStop` para sincronizar `safestop_entered!` em tempo zero) e `Fault`.
2. **`ChA` (`Channel(0)`)** e **`ChB` (`Channel(1)`)**: enviam `hb[0]!` e `hb[1]!` a cada `T_H` e podem falhar (`up → down`) a qualquer instante, emitindo `ch_failed!`.
3. **`Monitor`**: possui relógios `xA` e `xB`; atualiza `toA` e `toB` quando cada relógio atinge `T_HB`.
4. **`Control`**: dispara `ctrl_tick!` em *broadcast* a cada `T_C`.
5. **`Obs`**: zera o relógio `z` quando o segundo canal falha a partir de `ACTIVE` ou `DEGRADED`, e encerra `waiting` no instante em que `Node` entra em `SAFE-STOP`.

---

## 4. Nota sobre a Propriedade Eq. (8)

O arquivo `.q` testa duas versões da Eq. (8):
- **Literal do artigo:** `(Node.Active and ChA.down) --> Node.Degraded`.
  - `[INFERÊNCIA]`: se `ChB` também falhar dentro do mesmo ciclo de `T_C` (ou antes do *timeout* de `ChA`), a transição `Active → SafeStop` prevalece sobre `Active → Degraded`, gerando contraexemplo para a forma literal.
- **Versão robusta a falha simultânea:** `(Node.Active and ChA.down) --> (Node.Degraded or Node.SafeStop)`.

Ao rodar o `verifyta.exe`, o resultado exato de ambas ficará registrado em `uppaal/verify_output.txt`.
