# Laboratorios Cadence

Estes laboratorios reproduzem as coletas feitas com Genus e Xcelium para o
`audio_fx_peripheral`. Todos usam o RTL da pasta `rtl/`.

## Ambiente

- Cadence Genus e Xcelium disponiveis no terminal;
- biblioteca GPDK045 em `/pdk/gpdk045`, ou indicada pela variavel `TECH_DIR`;
- comando `load_ci` executado quando exigido pelo laboratorio remoto.

Os arquivos gerados ficam em `asic/genus/backend/synthesis` e
`asic/xcelium/results`. Esses diretorios nao fazem parte do controle de versao.

## Ordem de execucao

| Laboratorio | Execucao | Saidas principais |
|---|---|---|
| 01 - Elaboracao | `bash labs/cadence/lab_01_elaboration/run.sh` | `check_design` e `check_library` |
| 02 - Sintese | `bash labs/cadence/lab_02_synthesis/run.sh` | area, timing, QoR, gates e potencia |
| 03 - Pos-sintese | `bash labs/cadence/lab_03_post_synthesis/run.sh` | simulacao funcional da netlist mapeada |
| 04 - DFT | `bash labs/cadence/lab_04_dft/run.sh` | regras DFT, cadeia de scan, area e timing |
| 05 - Pos-DFT | `bash labs/cadence/lab_05_post_dft/run.sh` | simulacao funcional da netlist DFT com `SE=0` |

Para executar a sequencia completa:

```bash
bash labs/cadence/run_all.sh
```

As simulacoes dos Labs 03 e 05 sao funcionais e nao anotam SDF. O teste de
deslocamento da cadeia com `SE=1` nao faz parte do fluxo validado.

## Relatorios de sintese

Depois do Lab 02, os arquivos ficam em
`asic/genus/backend/synthesis/reports/`:

- `audio_fx_peripheral_area.rpt`: area hierarquica e total;
- `audio_fx_peripheral_timing.rpt`: caminhos e slack;
- `audio_fx_peripheral_qor.rpt`: resumo de timing, instancias e area;
- `audio_fx_peripheral_gates.rpt`: celulas mapeadas;
- `audio_fx_peripheral_power.rpt`: estimativa de potencia sem arquivo de atividade;
- `audio_fx_peripheral_design_rules.rpt`: regras de projeto;
- `audio_fx_peripheral_timing_lint.rpt`: verificacao das constraints.

## Relatorios de DFT

Depois do Lab 04, os arquivos ficam em
`asic/genus/backend/synthesis/reports_dft/`:

- `audio_fx_peripheral_scan_chains.rpt`: quantidade e comprimento das cadeias;
- `audio_fx_peripheral_check_dft_rules_before.rpt`: regras antes da conversao;
- `audio_fx_peripheral_check_dft_rules_after.rpt`: regras depois da conversao;
- `audio_fx_peripheral_area_dft.rpt`: area depois da insercao de scan;
- `audio_fx_peripheral_timing_dft.rpt`: timing depois da insercao de scan;
- `audio_fx_peripheral_qor_dft.rpt`: resumo da netlist com DFT;
- `audio_fx_peripheral_gates_dft.rpt`: celulas da netlist com DFT.

A comparacao de area antes e depois do DFT deve usar os Labs 02 e 04, que
empregam o mesmo RTL, biblioteca e periodo de clock.
