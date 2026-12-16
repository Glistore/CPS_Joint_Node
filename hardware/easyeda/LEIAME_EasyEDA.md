# Nó CPS rev A: importação no EasyEDA Pro

Este pacote traz a mesma placa da rev A, com o barômetro e as alterações R24/R26 = 1,8 k, C21 = 4,7 µF e R31 = 0,47 Ω. O projeto está no formato do KiCad 7.

## Conteúdo
- `cps_node.kicad_pro`, `cps_node.kicad_sch` (A3) e `cps_node.kicad_pcb`: o projeto.
- `cps_node.kicad_sym` e `cps_node.pretty/`: todos os símbolos (27) e footprints (32) usados. Assim o pacote não depende das bibliotecas do KiCad instaladas.
- `sym-lib-table` e `fp-lib-table`: apontam para essas bibliotecas locais.

## Como importar (EasyEDA Pro, desktop ou web)
1. Na tela inicial: **Importar → KiCad**. Ou, com o editor aberto: **Arquivo → Importar → KiCad**.
2. Selecione o arquivo `cps_node_revA_easyeda_projeto.zip` inteiro, sem descompactar.
3. Escolha importar como projeto novo.
4. Se a importação do projeto completo falhar, importe só a placa com `cps_node_revA_easyeda_pcb.zip`.

## Depois de importar, confira
- **Regras de projeto:** o EasyEDA não importa as regras do KiCad. Reconfigure:
  - folga padrão de 0,15 mm;
  - folga mínima de 0,127 mm, só no LPS22DF (U8, pads do land pattern da ST);
  - redes VIN e VIN_RAW com folga de 0,4 mm e trilha de 0,8 mm;
  - via de 0,6/0,3 mm;
  - trilha mínima de 0,15 mm.
- **Planos de GND:** refaça o preenchimento das áreas de cobre das duas camadas (Reconstruir área de cobre) e rode o DRC.
- **PWR_FLAG:** o EasyEDA converte esses símbolos em símbolos comuns. Eles servem só para o ERC do KiCad e podem ser apagados.
- **Montagem na JLCPCB:** os footprints são da biblioteca do KiCad e não estão associados a códigos LCSC. Associe os códigos antes de pedir a montagem. A BOM com os fabricantes está em `cps_node_revA_BOM.csv`.
- **Modelos 3D:** não vão junto. O EasyEDA usa os modelos da biblioteca dele.

## Observações
- A documentação do EasyEDA Pro cita oficialmente arquivos do KiCad 5.1/5.9. O conversor de formatos do EasyEDA Pro aceita `.kicad_pro`, `.kicad_sch` e `.kicad_pcb`.
- A importação no EasyEDA não foi testada aqui. Se algo vier quebrado, os Gerbers prontos estão em `cps_node_revA_gerbers.zip`, e a fabricação não depende do EasyEDA.
- O EasyEDA Standard (versão antiga) não é recomendado: ele não lê bem o formato do KiCad posterior à 5.1.3.
