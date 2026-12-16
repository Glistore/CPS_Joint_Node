# Briefing da Apresentação — *CPS Joint Node*

Arquivo dos slides: [`CPS_Joint_Node_Presentation.pdf`](CPS_Joint_Node_Presentation.pdf) (12 slides em 16:9, código-fonte em [`CPS_Joint_Node_Presentation.tex`](CPS_Joint_Node_Presentation.tex)).  
Duração sugerida: **10 a 12 minutos** (~50–60 s por slide) + perguntas.

---

## Roteiro Slide a Slide

1. **Slide 1 — Capa** *(15 s)*  
   Apresente o título, os autores (Henrique Barros Simões como 1º autor, Leonardo Mazzariol, Prof. Arturo Forner-Cordero — USP/CTECVIDA/FAPESP) e a proposta: arquitetura de nó embarcado distribuído para controle de juntas de exoesqueleto de membros inferiores.

2. **Slide 2 — Motivação: CPS *Human-in-the-Loop*** *(45 s)*  
   Destaque que o usuário está dentro da malha física fechada. Em arquiteturas centralizadas (tudo no ROS/supervisor), latências e *jitter* de alto nível vão direto para o atuador. No CPS, **quando** o cálculo termina faz parte da corretude.

3. **Slide 3 — Arquitetura em 4 Camadas e Contrato Temporal** *(60 s)*  
   Explique a figura das 4 camadas e a Eq. (1): o supervisor ROS 2 é *best-effort* ($\theta_d, K, B, \tau_{ff}$); o nó STM32H723 + Zephyr garante $T_c = 5\text{ ms}$ (200 Hz) e envia $\tau_{cmd}$ ao driver QDD (9:1) a 1 kHz ($T_d = 1\text{ ms}$). Enfatize que atraso do supervisor não altera $T_c$.

4. **Slide 4 — Topologia Distribuída, Backbone A/B e *Hot-Swap*** *(60 s)*  
   Mostre a estrela de alimentação separada do barramento duplo A/B em CAN FD. Diga explicitamente o que o backbone cobre (cabo, conector, transceptor) e o que **não** cobre (bug semântico comum aos dois canais, ausência de autenticação). Explique a Eq. (9): os capacitores da placa do nó seguram só 27 ms a 2 W, então o *hot-swap* fica na placa de potência e só deve ocorrer em `STANDBY` ou com o usuário sentado.

5. **Slide 5 — Hardware Rev A ($82 \times 62\text{ mm}$)** *(45 s)*  
   Mostre a foto real da PCB revisada (108 componentes, 2 camadas, face única): `STM32H723VET6`, 3× `MCP2562FD`, `LM5164` + `LD1117`, `LSM6DSV32X`, `LPS22DF`, entrada UV direta do BMS (sem passar pelo CAN FD).

6. **Slide 6 — Verificação SPICE Pré-Fabricação** *(60 s)*  
   Este é um ponto forte da visão CPS: antes de fabricar a placa, a simulação em `ngspice` revelou duas falhas que afetariam diretamente a camada cibernética — ceifamento do torque $\tau_s$ em 3,31 V (`R24/R26`: 2 kΩ → 1,8 kΩ) e ressonância de +18,6 dB em `VDDA` (`C21`: 1 µF → 4,7 µF + `R31 = 0,47 Ω`). Além disso, definiu o requisito de amostragem ADC $\ge 25\;\mu\text{s}$ para o firmware.

7. **Slide 7 — Software Tempo Real e *Rate-Monotonic*** *(60 s)*  
   Mostre a Tabela I com **dados reais medidos** via `DWT->CYCCNT` a 550 MHz: `T1` (1 kHz), `T2` (500 Hz), `T3` (200 Hz), `T4` (100 Hz). Destaque $U_{\mathrm{wcet}} = 36,1\% \le 75,7\%$ (Liu & Layland) mesmo com rajadas de $8 \times 64\text{ B}$ no backbone CAN FD e zero *deadline misses*.

8. **Slide 8 — Máquina de Estados e `SAFE-STOP` Dependente da Carga** *(60 s)*  
   Explique a Fig. 4 e a Eq. (4): perda de 1 canal vai para `DEGRADED` sem parar o controle; perda dupla vai para `SAFE-STOP`. Justifique a classificação de carga $\sigma \in \{0,1\}$ com desempate conservador em $\sigma=1$ (evitar soltar o joelho em fase de apoio), sustentação limitada por $T_{hold}$ e criticidade do encoder de saída.

9. **Slide 9 — Verificação Formal em UPPAAL 5.0.0** *(60 s)*  
   Mostre os resultados reais do `verifyta.exe` (318 estados armazenados). **Valorize o achado da Eq. (8):** a propriedade literal falhou em 18 estados porque uma falha simultânea de ChB leva direto a `SAFE-STOP`; a fórmula refinada `(Active && ChA.down) --> (Degraded || SafeStop)` foi satisfeita. Reitere que o modelo verifica lógica e tempos, não a dinâmica da junta.

10. **Slide 10 — Bancada `2 × NUCLEO-H723ZG` e Gráfico Real `jitter_m1.png`** *(60 s)*  
    Explique o arranjo experimental com as duas `NUCLEO-H723ZG` (DUT em Zephyr + logger por captura de hardware `TIM2` @ 200 MHz, 5 ns/tick, 10.000 ciclos por modo). Mostre o gráfico real:
    - $\max|J_k| = 65{,}63\;\mu\text{s}$ (*idle*) e $62{,}16\;\mu\text{s}$ (*loaded*), bem abaixo de $250\;\mu\text{s}$;
    - A sobreposição das curvas prova isolamento *Rate-Monotonic* frente às rajadas de `T4`;
    - Explique com transparência os dois picos em $-55/+25\;\mu\text{s}$ (preempção de `T2` a 500 Hz a cada 10 ms + pequeno desvio de clock entre as duas placas).
    - Cite `M2` (0 perdas em 30.837 quadros), `SPI1` (0 erros em 15.418) e `M5`/`M6` (500 ms em $\sigma=1$, 5 ms em $\sigma=0$).

11. **Slide 11 — Cobertura vs. Pendências** *(30 s)*  
    Deixe absolutamente claro o que já foi validado em circuito/modelo/bancada de MCU e o que depende da fabricação da PCB Rev A, do atuador CubeMars AKE (`M3`, `M4`) e da placa de potência (`M7`).

12. **Slide 12 — Conclusões e Próximos Passos** *(30 s)*  
    Sintetize os 3 pontos (separação temporal, acoplamento físico-cibernético exposto pelo SPICE, evidência formal + bancada) e o roteiro até testes bilaterais com ROS 2.

---

## Perguntas Prováveis da Banca (e Respostas Diretas)

- **Por que não rodar o controle de impedância a 1 kHz em vez de 200 Hz?**  
  A separação entre envio ao driver (1 kHz) e fechamento da malha de impedância (200 Hz) mantém folga ampla de escalonabilidade ($U_{\mathrm{wcet}} = 36{,}1\%$) para incluir filtro de orientação, sensores SPI/ADC e carga de barramento sem comprometer prazos; se a banda em `M3` exigir depois, a arquitetura já troca dados com o driver a 1 kHz.

- **Por que a distribuição de *jitter* tem dois picos ($\approx -55\;\mu\text{s}$ e $+25\;\mu\text{s}$)?**  
  Como `T2` roda a 500 Hz (2 ms, $C_2 \approx 47\;\mu\text{s}$) e `T3` roda a 200 Hz (5 ms), a cada 10 ms as duas tarefas são liberadas juntas e `T2` preempciona `T3` antes do pulso GPIO; nos instantes ímpares (5 ms, 15 ms), `T3` não sofre preempção de `T2`. Isso gera alternância determinística de $\approx 80\;\mu\text{s}$ entre intervalos sucessivos, somada a um desvio de $\approx -14\;\mu\text{s}$ entre os cristais das duas placas.

- **Por que o teste em bancada usou *loopback* CAN FD em vez de barramento real?**  
  Sem transceptores externos e sem o atuador CubeMars nesta etapa, o *loopback* interno dos três controladores `FDCAN1/2/3` exercita o controlador M\_CAN real, suas filas de interrupção e o escalonador do Zephyr em 1/100 kHz, isolando a medição de tempo de execução e *jitter* de software; a integridade física da camada elétrica em até 5–8 Mbit/s permanece como passo pendente na PCB Rev A com o motor real.

- **Por que usar UPPAAL em vez de Redes de Petri ou só testar na placa?**  
  Testes na placa não exploram todas as intercalações de falhas simultâneas entre Canal A, Canal B e o instante do ciclo de controle. Autômatos temporizados no UPPAAL permitem verificação exaustiva em tempo contínuo (relogios reais), revelando inclusive o contraexemplo da falha simultânea na Eq. (8).
